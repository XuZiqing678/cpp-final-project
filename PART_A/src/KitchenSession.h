#pragma once
#include "CookingSlot.h"
namespace kitchen {
// 每局只有一套地图、物品和工位，两名玩家分别保存手持状态。
class KitchenSession {
public:
  ItemManager items;
  Player player, partner;
  CollisionManager world;
  ChoppingStation board;
  CookingSlot oven;
  PlatingStation counter;
  KitchenSession();
  bool duo() const { return two; }
  bool setDuo(bool enabled);
  void step(Vec first, Vec second, float dt, bool paused = false);
  bool use(Player &p);
  static Vec point(int index);

private:
  bool two = false;
};
} // namespace kitchen
