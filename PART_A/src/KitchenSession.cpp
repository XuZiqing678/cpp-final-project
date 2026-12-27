#include "KitchenSession.h"

namespace kitchen {
KitchenSession::KitchenSession() {
  partner.position = {200, 100};
  world.walls.push_back({400, 150, 60, 300});
}

// 前三个是食材供应点，其余依次为切配、加热、领盘、装盘和丢弃。
Vec KitchenSession::point(int index) {
  static const Vec points[] = {{100, 100}, {100, 200}, {100, 300}, {260, 300},
                               {260, 180}, {550, 180}, {550, 300}, {740, 300}};
  return points[index];
}

bool KitchenSession::setDuo(bool enabled) {
  // 离场前先交出物品，防止第二名玩家隐藏后带走食材或餐盘。
  if (!enabled && !partner.empty()) {
    partner.feedback = "Empty hands first";
    return false;
  }
  two = enabled;
  return true;
}

void KitchenSession::step(Vec first, Vec second, float dt, bool paused) {
  if (!paused) {
    player.update(first, dt, world);
    if (two)
      partner.update(second, dt, world);
  }
  // 两人共用一口锅，一帧只推进一次。
  oven.update(dt, paused);
}

bool KitchenSession::use(Player &p) {
  if (&p != &player && (!two || &p != &partner))
    return false;
  int selected = -1;
  float best = p.reach * p.reach;
  for (int i = 0; i < 8; ++i) {
    Vec at = point(i);
    float dx = at.x - p.position.x, dy = at.y - p.position.y;
    float distance = dx * dx + dy * dy;
    if (distance <= best) {
      best = distance;
      selected = i;
    }
  }
  if (selected < 0) {
    p.feedback = "Move closer";
    return false;
  }
  Vec at = point(selected);
  // 同一帧的两次交互按事件顺序执行，后一次读取最新工位状态。
  switch (selected) {
  case 0:
    return p.supply(items, IngredientType::Meat, at);
  case 1:
    return p.supply(items, IngredientType::Lettuce, at);
  case 2:
    return p.supply(items, IngredientType::Bread, at);
  case 3:
    return p.chop(board, at);
  case 4:
    if (!p.empty() && oven.item) {
      p.feedback = "Oven busy";
      return false;
    }
    return p.empty() ? oven.take(p, at) : oven.put(p, at);
  case 5:
    // 先确认空手，再新建盘子，避免失败操作留下闲置盘。
    if (!p.empty()) {
      p.feedback = "Hands full";
      return false;
    }
    return p.takePlate(items.makePlate(), at);
  case 6:
    if (p.plate())
      return p.placePlate(counter, at);
    if (p.ingredient())
      return p.addToPlate(counter, at);
    return p.takePlate(counter, at);
  default:
    return p.discard(at);
  }
}
} // namespace kitchen
