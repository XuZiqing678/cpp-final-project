#pragma once
#include "ChoppingStation.h"
#include "CollisionManager.h"
#include "CookingStation.h"
#include "ItemManager.h"
#include "PlatingStation.h"

namespace kitchen {
class Player {
public:
  Vec position{100, 100};
  // 速度按每秒计，radius 用于碰撞，reach 用于交互。
  float speed = 180, radius = 16, reach = 72;
  Ingredient *ingredient() const { return heldIngredient; }
  Plate *plate() const { return heldPlate; }
  bool empty() const { return !heldIngredient && !heldPlate; }
  void update(Vec input, float dt, const CollisionManager &world);
  bool pickup(ItemManager &items);
  bool supply(ItemManager &items, IngredientType type, Vec source);
  bool takePlate(Plate *plate, Vec source);
  bool drop(ItemManager &items, Vec target, const CollisionManager &world);
  bool chop(ChoppingStation &station, Vec at);
  bool cook(CookingStation &station, Vec at);
  bool takeCooked(CookingStation &station, Ingredient *item, Vec at);
  bool placePlate(PlatingStation &station, Vec at);
  bool addToPlate(PlatingStation &station, Vec at);
  bool takePlate(PlatingStation &station, Vec at);
  bool discard(Vec bin);
  const char *feedback = "Ready";

private:
  friend class MapAccess;
  // 手持指针只借用对象。食材与餐盘最多持有一件。
  Ingredient *heldIngredient = nullptr;
  Plate *heldPlate = nullptr;
  bool near(Vec at) const;
  // 统一写入界面提示，并把失败结果返回给调用方。
  bool fail(const char *text) {
    feedback = text;
    return false;
  }
  bool done() {
    feedback = "OK";
    return true;
  }
};

} // namespace kitchen
