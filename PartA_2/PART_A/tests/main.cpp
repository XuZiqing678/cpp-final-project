#include "PlayerSystem.h"
#include "Recipe.h"
#include <iostream>
#include <stdexcept>
using namespace kitchen;
// 任一条件失败就抛出异常，停止本次集成检查。
void check(bool v) {
  if (!v)
    throw std::runtime_error("check failed");
}
// 用同一局中的两个角色验证共享物品只有一个接收者。
void checkCoop() {
  KitchenSession game;
  Player &a = game.player, &b = game.partner;
  game.step({1, 0}, {0, 1}, 0.1f);
  check(a.position.x == 118 && b.position.y == 100);
  check(!game.use(b));
  check(game.setDuo(true));
  game.step({-1, 0}, {0, 1}, 0.1f);
  check(a.position.x == 100 && b.position.y == 118);
  b.position = {150, 100};
  auto *meat = game.items.spawn(IngredientType::Meat, {120, 100});
  check(a.pickup(game.items) && !b.pickup(game.items));
  check(a.drop(game.items, {125, 100}, game.world));
  check(b.pickup(game.items) && b.ingredient() == meat);
  check(!game.setDuo(false) && game.duo());
  b.position = KitchenSession::point(3);
  check(game.use(b));
  b.position = KitchenSession::point(4);
  check(game.use(b));
  a.position = b.position;
  game.step({1, 0}, {1, 0}, 3, true);
  check(a.position.x == 260 && b.position.x == 260 && !meat->isCooked());
  game.step({}, {}, 1.5f);
  check(!meat->isCooked());
  game.step({}, {}, 1.5f);
  check(meat->isCooked() && game.use(a) && !game.use(b));
  check(a.ingredient() == meat);
  // 一人供盘，另一人装肉；同一只盘只能被取走一次。
  b.position = KitchenSession::point(5);
  check(game.use(b));
  Plate *plate = b.plate();
  a.position = b.position = KitchenSession::point(6);
  check(game.use(b) && game.use(a));
  check(game.use(b) && b.plate() == plate && !game.use(a));
  check(plate->getIngredientCount() == 1 && !game.setDuo(false));
  b.position = KitchenSession::point(7);
  check(game.use(b) && plate->isEmpty() && game.setDuo(false));
}

int main() {
  checkCoop();
  // 墙左边为 150，玩家半径为 16，中心不能越过 134。
  CollisionManager w;
  w.walls.push_back({150, 0, 10, 300});
  Player p;
  p.update({1, 0}, 0.25f, w);
  check(p.position.x <= 134);
  ItemManager m;
  Vec at = p.position;
  check(p.supply(m, IngredientType::Meat, at));
  check(!p.supply(m, IngredientType::Bread, at));
  ChoppingStation chop;
  check(p.chop(chop, at));
  // 对比暂停与正常加工，确认取回的是锅内食材。
  CookingSlot oven;
  check(oven.put(p, at));
  check(p.empty());
  oven.update(3, true);
  check(!oven.item->isCooked());
  oven.update(3);
  check(oven.item->isCooked());
  check(oven.take(p, at));
  check(p.drop(m, {100, 100}, w));
  check(p.pickup(m));
  check(p.discard(at));
  // 保留原盘地址，最后检查丢弃后盘子是否清空。
  auto *plate = m.makePlate();
  check(p.takePlate(plate, at));
  PlatingStation plating;
  check(p.placePlate(plating, at));
  check(p.supply(m, IngredientType::Bread, at));
  check(p.addToPlate(plating, at));
  check(p.supply(m, IngredientType::Lettuce, at));
  check(p.chop(chop, at));
  check(p.addToPlate(plating, at));
  check(p.takePlate(plating, at));
  Recipe recipe;
  check(recipe.checkRecipe(RecipeType::VeganRoujiamo, *p.plate()));
  check(p.discard(at));
  check(plate->isEmpty());
  std::cout << "A integration checks passed\n";
}
