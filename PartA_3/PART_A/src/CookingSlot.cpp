#include "CookingSlot.h"
#include <cmath>

namespace kitchen {
bool CookingSlot::put(Player &p, Vec at) {
  // 放入成功会清空玩家手持，因此提前保存地址。
  auto *incoming = p.ingredient();
  if (item || !p.cook(station, at))
    return false;
  item = incoming;
  return true;
}

bool CookingSlot::take(Player &p, Vec at) {
  if (!p.takeCooked(station, item, at))
    return false;
  // 玩家成功取回后才释放槽位记录。
  item = nullptr;
  return true;
}

void CookingSlot::update(float dt, bool paused) {
  // 暂停或时间无效时，锅内加工进度保持原值。
  if (!paused && std::isfinite(dt) && dt > 0)
    station.updateCooking(dt);
}

} // namespace kitchen
