#pragma once
#include "Geometry.h"
#include "Ingredient.h"
#include "Plate.h"
#include <memory>
#include <vector>

namespace kitchen {
// 管理器拥有食材和餐盘。容器扩容时，堆上对象的地址保持稳定。
class ItemManager {
public:
  struct Item {
    std::unique_ptr<Ingredient> value;
    Vec position;
    // 仅地面食材参与绘制和拾取。
    bool onFloor;
  };
  std::vector<Item> items;
  std::vector<std::unique_ptr<Plate>> plates;
  Ingredient *spawn(IngredientType type, Vec pos, bool floor = true);
  Plate *makePlate();
  Ingredient *nearest(Vec pos, float range) const;
  bool pickup(Ingredient *item);
  void drop(Ingredient *item, Vec pos);
};

} // namespace kitchen
