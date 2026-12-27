#include "Player.h"
#include <algorithm>
#include <cmath>

namespace kitchen {
bool Player::near(Vec p) const {
  // 按中心距离判断交互范围，边界也可操作。
  float x = p.x - position.x, y = p.y - position.y;
  return x * x + y * y <= reach * reach;
}

void Player::update(Vec in, float dt, const CollisionManager &w) {
  if (!std::isfinite(dt) || dt <= 0 || !std::isfinite(in.x) ||
      !std::isfinite(in.y))
    return;
  float len = std::sqrt(in.x * in.x + in.y * in.y);
  // 限制斜向速度，同时保留长度小于 1 的输入。
  if (len > 1) {
    in.x /= len;
    in.y /= len;
  }
  // 单帧最多按 0.25 秒计算移动，保存碰撞修正后的终点。
  position = w.move(
      position,
      {in.x * speed * std::min(dt, 0.25f), in.y * speed * std::min(dt, 0.25f)},
      radius);
}

bool Player::pickup(ItemManager &m) {
  if (!empty())
    return fail("Hands full");
  // 先选最近的落地食材，管理器确认拾取后再交给玩家。
  auto *p = m.nearest(position, reach);
  if (!p || !m.pickup(p))
    return fail("No nearby item");
  heldIngredient = p;
  return done();
}

bool Player::supply(ItemManager &m, IngredientType t, Vec at) {
  if (!near(at))
    return fail("Too far");
  if (!empty())
    return fail("Hands full");
  // 直接生成到手中，避免同一份食材同时出现在地面。
  heldIngredient = m.spawn(t, at, false);
  return done();
}

// 供应点传入现成餐盘，玩家只接收有效地址。
bool Player::takePlate(Plate *p, Vec at) {
  if (!near(at) || !empty() || !p)
    return fail("Cannot take plate");
  heldPlate = p;
  return done();
}

bool Player::drop(ItemManager &m, Vec at, const CollisionManager &w) {
  if (!near(at) || !heldIngredient || !w.free(at, 8))
    return fail("Cannot drop here");
  // 先恢复地面记录，再清空手持。
  m.drop(heldIngredient, at);
  heldIngredient = nullptr;
  return done();
}

// 切配修改原食材，成功后仍由玩家拿着。
bool Player::chop(ChoppingStation &s, Vec at) {
  if (!near(at) || !heldIngredient || !s.chopIngredient(*heldIngredient))
    return fail("Cannot chop");
  return done();
}

// 只有加热工位接受食材后才松手。
bool Player::cook(CookingStation &s, Vec at) {
  if (!near(at) || !heldIngredient || !s.startCooking(*heldIngredient))
    return fail("Cannot cook");
  heldIngredient = nullptr;
  return done();
}

// 由 CookingSlot 提供原地址，工位只返回取出是否成功。
bool Player::takeCooked(CookingStation &s, Ingredient *p, Vec at) {
  if (!near(at) || !empty() || !p || !s.takeIngredient())
    return fail("Cannot take food");
  heldIngredient = p;
  return done();
}

// 工位接收餐盘后，玩家才能空手取料。
bool Player::placePlate(PlatingStation &s, Vec at) {
  if (!near(at) || !heldPlate || !s.placePlate(*heldPlate))
    return fail("Cannot place plate");
  heldPlate = nullptr;
  return done();
}

// 装盘成功后食材由餐盘引用，失败时留在手中。
bool Player::addToPlate(PlatingStation &s, Vec at) {
  if (!near(at) || !heldIngredient || !s.addIngredient(*heldIngredient))
    return fail("Cannot plate food");
  heldIngredient = nullptr;
  return done();
}

bool Player::takePlate(PlatingStation &s, Vec at) {
  if (!near(at) || !empty())
    return fail("Cannot take plate");
  // 先确认玩家能拿盘，再让工位释放餐盘。
  auto *p = s.takePlate();
  if (!p)
    return fail("No plate");
  heldPlate = p;
  return done();
}

bool Player::discard(Vec at) {
  if (!near(at) || empty())
    return fail("Cannot discard");
  // 清盘解除食材关联，实际对象由管理器保管到关卡结束。
  if (heldPlate)
    heldPlate->clear();
  heldPlate = nullptr;
  heldIngredient = nullptr;
  return done();
}

} // namespace kitchen
