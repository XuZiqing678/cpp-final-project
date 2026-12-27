#include "ItemManager.h"
#include <utility>

namespace kitchen {
Ingredient *ItemManager::spawn(IngredientType t, Vec p, bool floor) {
  Item item{std::unique_ptr<Ingredient>(new Ingredient(t)), p, floor};
  // 移交所有权之前，先保存供玩家或工位借用的地址。
  auto *result = item.value.get();
  items.push_back(std::move(item));
  return result;
}

Plate *ItemManager::makePlate() {
  // 餐盘与食材一样由管理器统一释放。
  plates.emplace_back(new Plate);
  return plates.back().get();
}

Ingredient *ItemManager::nearest(Vec p, float range) const {
  Ingredient *found = nullptr;
  // 比较距离平方，省去逐项开方。等距时后遍历的食材优先。
  float best = range * range;
  for (const auto &i : items) {
    float x = i.position.x - p.x, y = i.position.y - p.y, d = x * x + y * y;
    if (i.onFloor && d <= best) {
      best = d;
      found = i.value.get();
    }
  }
  return found;
}

bool ItemManager::pickup(Ingredient *p) {
  for (auto &i : items)
    if (i.value.get() == p && i.onFloor) {
      // 拾取后保留记录，只取消地面标记。
      i.onFloor = false;
      return true;
    }
  return false;
}

void ItemManager::drop(Ingredient *p, Vec at) {
  for (auto &i : items)
    if (i.value.get() == p) {
      // 同一份食材重新落地，保留加工状态。
      i.position = at;
      i.onFloor = true;
      return;
    }
}

} // namespace kitchen
