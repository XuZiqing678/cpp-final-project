#pragma once
#include "Player.h"

namespace kitchen {
// B 取料时只返回成功标志，这里额外记录锅内食材地址。
class CookingSlot {
public:
  CookingStation station;
  Ingredient *item = nullptr;
  bool put(Player &player, Vec at);
  bool take(Player &player, Vec at);
  void update(float dt, bool paused = false);
};

} // namespace kitchen
