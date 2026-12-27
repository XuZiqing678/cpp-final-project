#pragma once
#include "PlayerSystem.h"
#include "cocos2d.h"
#include <set>
// 把引擎键盘事件转换成玩家操作，并逐帧绘制结果。
class PlayerLayer : public cocos2d::Layer {
public:
  CREATE_FUNC(PlayerLayer);
  kitchen::KitchenSession game;
  using K = cocos2d::EventKeyboard::KeyCode;
  using Color = cocos2d::Color4F;

  // 关卡暂停时清除持续输入，防止恢复后角色自行移动。
  void setPaused(bool value) {
    paused = value;
    keys.clear();
  }

  cocos2d::Label *label(const std::string &s, float x, float y) {
    auto *node = cocos2d::Label::createWithSystemFont(s, "Arial", 16);
    node->setPosition(x, y);
    addChild(node);
    return node;
  }

  bool init() override {
    if (!Layer::init())
      return false;
    drawing = cocos2d::DrawNode::create();
    addChild(drawing);
    status = label("", 480, 610);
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
      if (k == K::KEY_1)
        p.supply(game.items, IngredientType::Meat, {100, 100});
      if (k == K::KEY_2)
        p.supply(game.items, IngredientType::Lettuce, {100, 200});
      if (k == K::KEY_3)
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
    drawing->drawSolidCircle({p.position.x, p.position.y}, p.radius, 0, 24,
                             color);
    std::string hand = p.ingredient() ? food(*p.ingredient())
                       : p.plate()    ? "Plate"
                                      : "Empty";
    return hand + " / " + p.feedback;
  }

  void update(float dt) override {
    game.step({axis(K::KEY_D, K::KEY_A), axis(K::KEY_W, K::KEY_S)},
              {axis(K::KEY_RIGHT_ARROW, K::KEY_LEFT_ARROW),
               axis(K::KEY_UP_ARROW, K::KEY_DOWN_ARROW)},
              dt, paused);
    drawing->clear();
    for (auto r : game.world.walls)
      drawing->drawSolidRect({r.x, r.y}, {r.x + r.w, r.y + r.h}, Color::GRAY);
    for (int i = 0; i < 8; ++i) {
      auto at = kitchen::KitchenSession::point(i);
      drawing->drawSolidCircle({at.x, at.y}, 12, 0, 16, Color::WHITE);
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
  bool paused = false;
  std::set<K> keys;
  cocos2d::DrawNode *drawing = nullptr;
  cocos2d::Label *status = nullptr;
  cocos2d::Label *timer = nullptr;
  cocos2d::Label *plateInfo = nullptr;
};
