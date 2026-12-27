#pragma once
#include "CookingSlot.h"
#include <functional>
namespace kitchen {
// 每局只有一套地图、物品和工位，两名玩家分别保存手持状态。
enum class Action { Meat, Lettuce, Bread, Chop, Heat, PlateSource, Assemble, Bin, Serve, Worktop };
struct Target {
  Action action;
  Vec at;
  // B 的闭包绑定具体工位，供料、领盘、出餐由 A 处理。
  std::function<bool(Player &)> interact;
};
struct MapBinding {
  CollisionManager world;
  Vec first, second;
  std::vector<Target> targets;
  std::function<bool(const Plate &)> submit;
};
class KitchenSession {
public:
  ItemManager items;
  Player player, partner;
  CollisionManager world;
  ChoppingStation board;
  CookingSlot oven;
  PlatingStation counter;
  KitchenSession();
  bool bind(const MapBinding &map);
  const std::vector<Target> &targets() const { return stations; }
  bool integrated() const { return external; }
  void pauseInput(bool value) { stopped = value; }
  bool duo() const { return two; }
  bool setDuo(bool enabled);
  void step(Vec first, Vec second, float dt, bool paused = false);
  bool use(Player &p);
  static Vec point(int index);

private:
  bool two = false, external = false, stopped = false;
  std::vector<Target> stations;
  std::function<bool(const Plate &)> submit;
};
} // namespace kitchen
