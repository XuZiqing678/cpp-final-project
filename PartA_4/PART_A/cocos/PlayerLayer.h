#pragma once
#include "PlayerSystem.h"
#include "KitchenMap.h"
#include "MapAccess.h"
#include "cocos2d.h"
#include <set>
#include <cmath>
#include <vector>
#include <string>
// 把引擎键盘事件转换成玩家操作，并逐帧绘制结果。
class PlayerLayer : public cocos2d::Layer {
public:
  CREATE_FUNC(PlayerLayer);
  kitchen::KitchenSession game;
  // 每行两帧待机、四帧行走，依次朝下、左、右、上。
  static std::vector<std::string> bakerFrames() {
    std::vector<std::string> files;
    for (int n=0;n<24;++n)
      files.push_back("Baker/"+std::to_string(n)+".png");
    return files;
  }
  bool attachKitchen(KitchenMap &map, kitchen::SubmitOrder submit) {
    return attachKitchen(map,submit,bakerFrames());
  }

  // B 已在 init 中 scheduleUpdate，接入后统一由图层驱动地图。
  bool attachKitchen(KitchenMap &map, kitchen::SubmitOrder submit,
                     const std::vector<std::string> &frames, bool right=true) {
    auto *director=cocos2d::Director::getInstance();
    auto origin=director->getVisibleOrigin();
    auto size=director->getVisibleSize();
    auto binding=kitchen::MapAccess::build(map,{origin.x,origin.y,size.width,size.height},submit);
    if(!attachMap(binding,frames,right)) return false;
    map.unscheduleUpdate();
    kitchenMap=&map;
    return true;
  }

  // C 传入与选关页相同的 Baker 帧路径，首帧为站立，后续为行走。
  bool attachMap(const kitchen::MapBinding &map, const std::vector<std::string> &frames,
                 bool facesRight=true) {
    if (frames.empty() || game.integrated()) return false;
    for (const auto &file:frames)
      if (!cocos2d::FileUtils::getInstance()->isFileExist(file)) return false;
    auto *first=cocos2d::Sprite::create(frames.front());
    auto *second=cocos2d::Sprite::create(frames.front());
    if (!first || !second || !game.bind(map)) return false;
    keys.clear();
    paths=frames;
    artRight=facesRight;
    actors[0]=first;
    actors[1]=second;
    for(int i=0;i<2;++i) {
      auto *sprite=actors[i];
      sprite->setAnchorPoint({0.5f,0.25f});
      sprite->setScale(60.0f/sprite->getContentSize().height);
      addChild(sprite,2);
      previous[i]=i?game.partner.position:game.player.position;
      sprite->setPosition(previous[i].x,previous[i].y);
      sprite->setVisible(i==0 || game.duo());
      auto *tag=cocos2d::Label::createWithSystemFont(i?"P2":"P1","Arial",18);
      tag->setPosition(previous[i].x,previous[i].y+52);
      addChild(tag,3);
      tags[i]=tag;
      tag->setVisible(sprite->isVisible());
    }
    for(auto *node:demo) node->setVisible(false);
    status->setPosition(map.world.bounds.x+map.world.bounds.w/2,
                        map.world.bounds.y+map.world.bounds.h-24);
    return true;
  }

  void animate(int i, kitchen::Vec pos, float dt) {
    auto *actor=actors[i];
    bool visible=i==0 || game.duo();
    actor->setVisible(visible);
    tags[i]->setVisible(visible);
    if(!visible) return;
    // 根据碰撞后的实际位移切换步态，贴墙静止时回到待机帧。
    float dx=pos.x-previous[i].x;
    float dy=pos.y-previous[i].y;
    bool moving=dx!=0 || dy!=0;
    size_t frame=0;
    if(paths.size()==24) {
      int row=facing[i];
      if(moving)
        row=std::abs(dx)>std::abs(dy)?(dx<0?1:2):(dy<0?0:3);
      // 转向或起停时重新开始当前动作，暂停时冻结帧。
      if(!paused) {
        if(row!=facing[i] || walking[i]!=moving) elapsed[i]=0;
        else if(std::isfinite(dt) && dt>0)
          elapsed[i]=std::fmod(elapsed[i]+dt,1.0f);
        facing[i]=row;
        walking[i]=moving;
      }
      frame=facing[i]*6+(walking[i]?2+static_cast<size_t>(elapsed[i]*8)%4:
                                     static_cast<size_t>(elapsed[i]*2)%2);
    } else {
      if(dx!=0) actor->setFlippedX((dx>0)!=artRight);
      elapsed[i]=moving?elapsed[i]+dt:0;
      if(moving && paths.size()>1)
        frame=1+static_cast<size_t>(elapsed[i]*8)%(paths.size()-1);
    }
    if(frame!=last[i]) actor->setTexture(paths[frame]);
    last[i]=frame;
    actor->setPosition(pos.x,pos.y);
    tags[i]->setPosition(pos.x,pos.y+52);
    previous[i]=pos;
  }
  using K = cocos2d::EventKeyboard::KeyCode;
  using Color = cocos2d::Color4F;

  // 关卡暂停时清除持续输入，防止恢复后角色自行移动。
  void setPaused(bool value) {
    game.pauseInput(value);
    paused = value;
    keys.clear();
  }

  cocos2d::Label *label(const std::string &s, float x, float y) {
    auto *node = cocos2d::Label::createWithSystemFont(s, "Arial", 16);
    node->setPosition(x, y);
    addChild(node);
    demo.push_back(node);
    return node;
  }

  bool init() override {
    if (!Layer::init())
      return false;
    drawing = cocos2d::DrawNode::create();
    addChild(drawing);
    status = label("", 480, 610);
    demo.clear();
    timer = label("", 260, 215);
    plateInfo = label("", 550, 336);
    label("F1 Solo   F2 Duo     P1 WASD E/Q/F     P2 Arrows K/L/J     Pickup / "
          "Drop / Use",
          480, 570);
    const char *names[] = {"1 Meat", "2 Lettuce", "3 Bread",  "Chop",
                           "Heat",   "Plate",     "Assemble", "Bin"};
    for (int i = 0; i < 8; ++i) {
      auto at = kitchen::KitchenSession::point(i);
      label(names[i], at.x, at.y - 30);
    }
    auto *keyboard = cocos2d::EventListenerKeyboard::create();
    keyboard->onKeyPressed = [this](K k, cocos2d::Event *) {
      // 忽略自动重复按键，每次按下只执行一次交互。
      if (paused || !keys.insert(k).second)
        return;
      if (k == K::KEY_F1)
        game.setDuo(false);
      if (k == K::KEY_F2)
        game.setDuo(true);
      auto &p = game.player;
      if (k == K::KEY_E)
        p.pickup(game.items);
      if (k == K::KEY_Q)
        p.drop(game.items, {p.position.x + 40, p.position.y}, game.world);
      if (k == K::KEY_F)
        game.use(p);
      if (!game.integrated() && k == K::KEY_1)
        p.supply(game.items, IngredientType::Meat, {100, 100});
      if (!game.integrated() && k == K::KEY_2)
        p.supply(game.items, IngredientType::Lettuce, {100, 200});
      if (!game.integrated() && k == K::KEY_3)
        p.supply(game.items, IngredientType::Bread, {100, 300});
      if (!game.duo())
        return;
      auto &other = game.partner;
      if (k == K::KEY_K)
        other.pickup(game.items);
      if (k == K::KEY_L)
        other.drop(game.items, {other.position.x - 40, other.position.y},
                   game.world);
      if (k == K::KEY_J)
        game.use(other);
    };
    keyboard->onKeyReleased = [this](K k, cocos2d::Event *) { keys.erase(k); };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
    scheduleUpdate();
    return true;
  }

  float axis(K positive, K negative) const {
    return static_cast<float>(keys.count(positive)) -
           static_cast<float>(keys.count(negative));
  }

  std::string food(const Ingredient &i) const {
    std::string name = i.getType() == IngredientType::Meat    ? "Meat"
                       : i.getType() == IngredientType::Bread ? "Bread"
                                                              : "Lettuce";
    if (i.isBurnt())
      return name + " burnt";
    if (i.isCooked())
      return name + " cooked";
    return i.isChopped() ? name + " chopped" : name;
  }

  std::string drawPlayer(const kitchen::Player &p, Color color) {
    if (!game.integrated()) drawing->drawSolidCircle({p.position.x, p.position.y}, p.radius, 0, 24,
                             color);
    std::string hand = p.ingredient() ? food(*p.ingredient())
                       : p.plate()    ? "Plate"
                                      : "Empty";
    return hand + " / " + p.feedback;
  }

  void update(float dt) override {
    if (kitchenMap && !paused && dt>0 && std::isfinite(dt))
      kitchenMap->update(dt);
    game.step({axis(K::KEY_D, K::KEY_A), axis(K::KEY_W, K::KEY_S)},
              {axis(K::KEY_RIGHT_ARROW, K::KEY_LEFT_ARROW),
               axis(K::KEY_UP_ARROW, K::KEY_DOWN_ARROW)},
              dt, paused);
    drawing->clear();
    if(game.integrated()) {
      animate(0,game.player.position,dt);
      animate(1,game.partner.position,dt);
    } else {
    for (auto r : game.world.walls)
      drawing->drawSolidRect({r.x, r.y}, {r.x + r.w, r.y + r.h}, Color::GRAY);
    for (int i = 0; i < 8; ++i) {
      auto at = kitchen::KitchenSession::point(i);
      drawing->drawSolidCircle({at.x, at.y}, 12, 0, 16, Color::WHITE);
    }
    }
    for (const auto &i : game.items.items)
      if (i.onFloor)
        drawing->drawSolidCircle({i.position.x, i.position.y}, 8, 0, 16,
                                 Color::GREEN);
    std::string message = game.duo() ? "Duo  " : "Solo  ";
    message += "P1 Blue: " + drawPlayer(game.player, Color::BLUE);
    if (game.duo())
      message += "    P2 Red: " + drawPlayer(game.partner, Color::RED);
    status->setString(message);
    if(game.integrated()) return;
    timer->setString(
        game.oven.item ? food(*game.oven.item) + " " +
                             std::to_string(game.oven.station.getCookingTime())
                                 .substr(0, 4) +
                             "s"
                       : "Idle");
    plateInfo->setString(game.counter.isOccupied() ? "Plate on table"
                                                   : "No plate");
  }

private:
  std::vector<cocos2d::Label*> demo;
  cocos2d::Sprite *actors[2]={};
  cocos2d::Label *tags[2]={};
  std::vector<std::string> paths;
  kitchen::Vec previous[2];
  float elapsed[2]={};
  size_t last[2]={};
  bool artRight=true;
  KitchenMap *kitchenMap=nullptr;
  int facing[2]={};
  bool walking[2]={};
  bool paused = false;
  std::set<K> keys;
  cocos2d::DrawNode *drawing = nullptr;
  cocos2d::Label *status = nullptr;
  cocos2d::Label *timer = nullptr;
  cocos2d::Label *plateInfo = nullptr;
};
