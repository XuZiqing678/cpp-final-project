#include "KitchenSession.h"

namespace kitchen {
KitchenSession::KitchenSession() {
  // 独立演示布局，正式场景在创建时用 B 的数据替换。
  for (int i=0;i<8;++i)
    stations.push_back({static_cast<Action>(i),point(i),{}});
  partner.position = {200, 100};
  world.walls.push_back({400, 150, 60, 300});
}

// 前三个是食材供应点，其余依次为切配、加热、领盘、装盘和丢弃。
Vec KitchenSession::point(int index) {
  static const Vec points[] = {{100, 100}, {100, 200}, {100, 300}, {260, 300},
                               {260, 180}, {550, 180}, {550, 300}, {740, 300}};
  return points[index];
}

bool KitchenSession::bind(const MapBinding &map) {
  // 每次换关创建新会话，避免旧物品地址进入新地图。
  if (external || !items.items.empty() || !items.plates.empty() ||
      !map.world.free(map.first,player.radius) ||
      !map.world.free(map.second,partner.radius) || map.targets.empty())
    return false;
  for (const auto &target : map.targets) {
    if ((target.action==Action::Chop || target.action==Action::Heat ||
         target.action==Action::Assemble) && !target.interact)
      return false;
    if (target.action==Action::Serve && !map.submit)
      return false;
  }
  world=map.world;
  player.position=map.first;
  partner.position=map.second;
  stations=map.targets;
  submit=map.submit;
  external=true;
  return true;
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
  if (paused || stopped) return;
  {
    player.update(first, dt, world);
    if (two)
      partner.update(second, dt, world);
  }
  // 两人共用一口锅，一帧只推进一次。
  if (!external) oven.update(dt);
}

bool KitchenSession::use(Player &p) {
  if (stopped) return false;
  if (&p != &player && (!two || &p != &partner))
    return false;
  int selected = -1;
  float best = p.reach * p.reach;
  for (int i = 0; i < static_cast<int>(stations.size()); ++i) {
    Vec at = stations[i].at;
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
  const auto &target = stations[selected];
  Vec at = target.at;
  // 正式工位只操作地图提供的对象，进度条与交互读取同一份状态。
  if (external && target.interact) return target.interact(p);

  // 同一帧的两次交互按事件顺序执行，后一次读取最新工位状态。
  switch (target.action) {
  case Action::Meat:
    return p.supply(items, IngredientType::Meat, at);
  case Action::Lettuce:
    return p.supply(items, IngredientType::Lettuce, at);
  case Action::Bread:
    return p.supply(items, IngredientType::Bread, at);
  case Action::Chop:
    return p.chop(board, at);
  case Action::Heat:
    if (!p.empty() && oven.item) {
      p.feedback = "Oven busy";
      return false;
    }
    return p.empty() ? oven.take(p, at) : oven.put(p, at);
  case Action::PlateSource:
    // 先确认空手，再新建盘子，避免失败操作留下闲置盘。
    if (!p.empty()) {
      p.feedback = "Hands full";
      return false;
    }
    return p.takePlate(items.makePlate(), at);
  case Action::Assemble:
    if (p.plate())
      return p.placePlate(counter, at);
    if (p.ingredient())
      return p.addToPlate(counter, at);
    return p.takePlate(counter, at);
  case Action::Serve:
    if (!p.plate() || p.plate()->isEmpty()) {
      p.feedback = "Bring a dish";
      return false;
    }
    // C 同步判单，错单保留原盘，成功后才解除装盘关联。
    if (!submit(*p.plate())) {
      p.feedback = "Order rejected";
      return false;
    }
    return p.discard(at);
  case Action::Worktop: return false;
  case Action::Bin:
    return p.discard(at);
  }
  return false;
}
} // namespace kitchen
