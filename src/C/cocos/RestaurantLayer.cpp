#include "RestaurantLayer.h"

#include "2d/CCDrawNode.h"
#include "2d/CCLabel.h"
#include "2d/CCScene.h"
#include "2d/CCSprite.h"
#include "base/CCEventDispatcher.h"
#include "base/CCEventListenerTouch.h"
#include "base/CCEventKeyboard.h"
#include "base/CCEventListenerKeyboard.h"
#include "base/CCTouch.h"
#include "platform/CCFileUtils.h"
#include "renderer/CCTexture2D.h"

#include <algorithm>
#include <new>
#include <utility>

namespace restaurant {
namespace {
using cocos2d::Color4B;
using cocos2d::Color4F;
using cocos2d::DrawNode;
using cocos2d::Label;
using cocos2d::Node;
using cocos2d::Vec2;

#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
const char* const font = "Microsoft YaHei";
#elif CC_TARGET_PLATFORM == CC_PLATFORM_MAC || CC_TARGET_PLATFORM == CC_PLATFORM_IOS
const char* const font = "PingFang SC";
#else
const char* const font = "sans-serif";
#endif

Color4B rgba(unsigned rgb) {
    return Color4B((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, 255);
}

void panel(DrawNode* canvas, const Tile& tile) {
    const Box& b = tile.box;
    const float x = b.x, y = 720 - b.y - b.h, r = tile.radius;
    const Color4F color(rgba(tile.color));
    if (r <= 0) {
        canvas->drawSolidRect({x, y}, {x+b.w, y+b.h}, color);
        return;
    }
    if (b.w > 2*r) canvas->drawSolidRect({x+r, y}, {x+b.w-r, y+b.h}, color);
    if (b.h > 2*r) canvas->drawSolidRect({x, y+r}, {x+b.w, y+b.h-r}, color);
    for (float cx : {x+r, x+b.w-r}) {
        for (float cy : {y+r, y+b.h-r}) {
            canvas->drawSolidCircle({cx, cy}, r, 0, 24, color);
        }
    }
}

// Pausing the Director would also block the Resume button.
void freezeKitchen(Node* node, bool paused) {
    if (paused) node->pause();
    else node->resume();
    for (auto child : node->getChildren()) freezeKitchen(child, paused);
}
}  // namespace

cocos2d::Scene* RestaurantLayer::createScene(KitchenFactory factory) {
    auto scene = cocos2d::Scene::create();
    if (!scene || !factory) return nullptr;
    auto layer = new (std::nothrow) RestaurantLayer();
    if (!layer || !layer->initBoard(std::move(factory))) {
        delete layer;
        return nullptr;
    }
    layer->autorelease();
    scene->addChild(layer);
    return scene;
}

#ifdef RESTAURANT_ENABLE_PLAYABLE
namespace {
bool playKey(cocos2d::EventKeyboard::KeyCode code, PlayKey& key) {
    using Key = cocos2d::EventKeyboard::KeyCode;
    switch (code) {
        case Key::KEY_A: key = PlayKey::Left; return true;
        case Key::KEY_D: key = PlayKey::Right; return true;
        case Key::KEY_W: key = PlayKey::Up; return true;
        case Key::KEY_S: key = PlayKey::Down; return true;
        case Key::KEY_F: key = PlayKey::Use; return true;
        case Key::KEY_ESCAPE: key = PlayKey::Pause; return true;
        default: return false;
    }
}
}

cocos2d::Scene* RestaurantLayer::createPlayableScene() {
    auto scene = cocos2d::Scene::create();
    if (!scene) return nullptr;
    auto layer = new (std::nothrow) RestaurantLayer();
    if (!layer) return nullptr;
    layer->playable_.reset(new KitchenPlay);
    if (!layer->initBoard({})) {
        delete layer;
        return nullptr;
    }
    layer->autorelease();
    scene->addChild(layer);
    return scene;
}
#endif

bool RestaurantLayer::playing() const {
#ifdef RESTAURANT_ENABLE_PLAYABLE
    if (playable_) return playable_->board().session().state() == SessionState::Playing;
#endif
    return board_.session().state() == SessionState::Playing;
}

void RestaurantLayer::pauseGameplay() {
    if (playing()) press(Action::Pause);
}

void RestaurantLayer::setKitchenInputPauseHandler(std::function<void(bool)> handler) {
    kitchenInputPause_ = std::move(handler);
}

void RestaurantLayer::setKitchenLoadError(std::string message) {
    loadError_ = std::move(message);
}

bool RestaurantLayer::initBoard(KitchenFactory factory) {
    if (!Layer::init()) return false;
    factory_ = std::move(factory);
    panels_ = DrawNode::create();
    if (!panels_) return false;
    addChild(panels_, 1);
    auto* files = cocos2d::FileUtils::getInstance();
    const char* chefPath = "characters/baker.png";
#ifdef RESTAURANT_ENABLE_PLAYABLE
    if (!playable_ && !files->isFileExist(chefPath)) chefPath = "Baker/0.png";
#else
    if (!files->isFileExist(chefPath)) chefPath = "Baker/0.png";
#endif
    if (files->isFileExist(chefPath)) {
        chefImage_ = cocos2d::Sprite::create(chefPath, cocos2d::Rect(0, 0, 32, 32));
        if (chefImage_) {
            chefImage_->getTexture()->setAliasTexParameters();
            addChild(chefImage_, 2);
        }
    }

    auto input = cocos2d::EventListenerTouchOneByOne::create();
    input->setSwallowTouches(true);
    input->onTouchBegan = [this](cocos2d::Touch* touch, cocos2d::Event*) {
        const Vec2 p = convertToNodeSpace(touch->getLocation());
        const auto action = view_.hit(p.x, 720 - p.y);
        if (action == Action::None) return false;
        press(action);
        return true;
    };
    getEventDispatcher()->addEventListenerWithSceneGraphPriority(input, this);
#ifdef RESTAURANT_ENABLE_PLAYABLE
    if (playable_) {
        auto keyboard = cocos2d::EventListenerKeyboard::create();
        keyboard->onKeyPressed = [this](cocos2d::EventKeyboard::KeyCode code, cocos2d::Event*) {
            PlayKey key;
            if (playKey(code, key)) {
                playable_->key(key, true);
                if (key == PlayKey::Pause || key == PlayKey::Use) repaint();
            }
        };
        keyboard->onKeyReleased = [this](cocos2d::EventKeyboard::KeyCode code, cocos2d::Event*) {
            PlayKey key;
            if (playKey(code, key)) playable_->key(key, false);
        };
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);
    } else
#endif
    {
        using Key = cocos2d::EventKeyboard::KeyCode;
        auto keyboard = cocos2d::EventListenerKeyboard::create();
        keyboard->onKeyPressed = [this](Key key, cocos2d::Event*) {
            if (key != Key::KEY_ESCAPE || escapeHeld_) return;
            escapeHeld_ = true;
            if (playing()) press(Action::Pause);
            else if (board_.session().state() == SessionState::Paused) press(Action::Resume);
        };
        keyboard->onKeyReleased = [this](Key key, cocos2d::Event*) {
            if (key == Key::KEY_ESCAPE) escapeHeld_ = false;
        };
        getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard, this);
    }
    repaint();
    scheduleUpdate();
    return true;
}

void RestaurantLayer::press(Action action) {
#ifdef RESTAURANT_ENABLE_PLAYABLE
    if (playable_) {
        playable_->press(action);
        repaint();
        return;
    }
#endif
    const bool newRound = action == Action::Market || action == Action::Night ||
                          action == Action::Restart;
    if (newRound || action == Action::Menu) {
        kitchenInputPause_ = {};
        if (kitchen_) {
            kitchen_->removeFromParent();
            kitchen_ = nullptr;
        }
        loadError_.clear();
    }
    board_.press(action);
    if (newRound) {
        kitchen_ = factory_(board_.levelNumber(), *this);
        if (kitchen_) {
            kitchen_->setAnchorPoint(Vec2::ZERO);
            kitchen_->setPosition(0, 90);
            kitchen_->setScale(0.75f);
            addChild(kitchen_, 0);
            kitchen_->unscheduleUpdate();  // Replaces KitchenMap::scheduleUpdate().
        } else {
            board_.press(Action::Menu);
            if (loadError_.empty()) loadError_ = "厨房加载失败，请检查地图和资源";
        }
    } else if (kitchen_ && (action == Action::Pause || action == Action::Resume)) {
        if (kitchenInputPause_) kitchenInputPause_(!playing());
        freezeKitchen(kitchen_, !playing());
    }
    repaint();
}

DeliveryResult RestaurantLayer::deliver(const Plate& plate) {
    auto result = board_.deliver(plate);
    if (result.status != DeliveryStatus::NotPlaying) repaint();
    return result;
}

void RestaurantLayer::update(float dt) {
#ifdef RESTAURANT_ENABLE_PLAYABLE
    if (playable_) {
        if (playing()) {
            playable_->advance(dt);
            sincePaint_ += dt;
            if (!playing() || sincePaint_ >= 1.f/30) repaint();
        }
        return;
    }
#endif
    if (!kitchen_ || !playing()) return;
    const float step = static_cast<float>(board_.advance(dt));
    if (step <= 0) return;
    kitchen_->update(step);
    if (!playing()) {
        if (kitchenInputPause_) kitchenInputPause_(true);
        freezeKitchen(kitchen_, true);
    }
    sincePaint_ += step;
    if (!playing() || sincePaint_ >= 0.1f) repaint();
}

void RestaurantLayer::repaint() {
    sincePaint_ = 0;
#ifdef RESTAURANT_ENABLE_PLAYABLE
    if (playable_) view_ = playable_->draw(chefImage_ != nullptr);
    else
#endif
    view_ = board_.draw(false, chefImage_ != nullptr);
    if (chefImage_) {
        const auto& box = view_.chefImage;
        chefImage_->setVisible(box.w > 0);
        if (box.w > 0) {
            chefImage_->setTextureRect({32.f * view_.chefColumn, 32.f * view_.chefRow, 32, 32});
            const auto size = chefImage_->getContentSize();
            chefImage_->setScale(std::min(box.w / size.width, box.h / size.height));
            chefImage_->setPosition(box.x + box.w / 2, 720 - box.y - box.h / 2);
        }
    }
    if (!loadError_.empty()) {
        view_.tiles.push_back({{100, 215, 1080, 28}, 0xC7452C, 0,
                              loadError_, 18, Action::None});
    }
    if (kitchen_) kitchen_->setVisible(view_.showKitchen);
    panels_->clear();
    std::size_t used = 0;
    for (const auto& tile : view_.tiles) {
        if (tile.text.empty()) {
            panel(panels_, tile);
            continue;
        }
        if (used == labels_.size()) {
            auto label = Label::createWithSystemFont(tile.text, font, tile.fontSize);
            if (!label) continue;
            addChild(label, 2);
            labels_.push_back(label);
        }
        auto label = labels_[used++];
        label->setVisible(true);
        label->setSystemFontSize(tile.fontSize);
        label->setString(tile.text);
        label->setTextColor(rgba(tile.color));
        const Box& box = tile.box;
        label->setPosition(box.x + box.w/2, 720 - box.y - box.h/2);
        const auto size = label->getContentSize();
        label->setScale(std::min({1.f, box.w/std::max(1.f, size.width),
                                      box.h/std::max(1.f, size.height)}));
    }
    while (used < labels_.size()) labels_[used++]->setVisible(false);
}

}  // namespace restaurant
