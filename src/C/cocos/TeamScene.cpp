#include "TeamScene.h"

#include "RestaurantLayer.h"
#ifdef near
#undef near
#endif
#include "PlayerLayer.h"
#include "KitchenMap.h"

#include <array>
#include <new>

namespace restaurant {
namespace {

class TeamKitchen : public cocos2d::Node {
public:
    static TeamKitchen* create(int level, RestaurantLayer& restaurant) {
        auto* kitchen = new (std::nothrow) TeamKitchen();
        if (!kitchen || !kitchen->initKitchen(level, restaurant)) {
            delete kitchen;
            return nullptr;
        }
        kitchen->autorelease();
        return kitchen;
    }

    void update(float dt) override {
        map_->update(dt);
        player_->update(dt);
    }

private:
    bool initKitchen(int level, RestaurantLayer& restaurant) {
        if (!Node::init()) return false;
        const std::array<const char*, 10> kitchenAssets{{
            "floor.png", "wall.png", "cupboard.png", "fridge.png", "worktop.png",
            "cuttingboard.png", "stove.png", "lettuce.png", "meat.png", "bread.png"
        }};
        auto* files = cocos2d::FileUtils::getInstance();
        for (const auto* path : kitchenAssets) {
            if (!cocos2d::Sprite::create(path)) {
                restaurant.setKitchenLoadError(std::string("厨房图片缺失或损坏 ") + path);
                return false;
            }
        }
        if (!files->isFileExist("fonts/Marker Felt.ttf")) {
            restaurant.setKitchenLoadError("缺少厨房字体 fonts/Marker Felt.ttf");
            return false;
        }
        const auto frames = PlayerLayer::bakerFrames();
        for (const auto& frame : frames) {
            if (!files->isFileExist(frame)) {
                restaurant.setKitchenLoadError("缺少 Baker 动画帧 " + frame);
                return false;
            }
        }
        const auto layout = level == 2 ? KitchenLayout::NightMarket : KitchenLayout::MorningMarket;
        map_ = KitchenMap::createMap(layout);
        player_ = PlayerLayer::create();
        if (!map_ || !player_) return false;

        const auto origin = cocos2d::Director::getInstance()->getVisibleOrigin();
        auto binding = kitchen::MapAccess::build(*map_, {});
        // C classifies failures and displays the reason for every rejected plate.
        binding.submit = [&restaurant](const Plate& dish) {
            return restaurant.deliver(dish).status == DeliveryStatus::Accepted;
        };
        if (!player_->attachMap(binding, frames)) {
            restaurant.setKitchenLoadError("无法加载玩家，请检查 Baker 动画帧和地图位置");
            return false;
        }
        map_->unscheduleUpdate();
        player_->unscheduleUpdate();
        map_->setPosition(-origin.x, -origin.y);
        player_->setPosition(-origin.x, -origin.y);
        addChild(map_, 0);
        addChild(player_, 1);
        restaurant.setKitchenInputPauseHandler([this](bool paused) { player_->setPaused(paused); });
        return true;
    }

    KitchenMap* map_ = nullptr;
    PlayerLayer* player_ = nullptr;
};
}  // namespace

cocos2d::Scene* createTeamScene() {
    return RestaurantLayer::createScene([](int level, RestaurantLayer& restaurant) {
        return TeamKitchen::create(level, restaurant);
    });
}
}  // namespace restaurant
