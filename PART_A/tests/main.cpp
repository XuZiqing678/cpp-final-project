#ifdef TEAM_ORDER_TEST
#include "RestaurantBoard.h"
#endif
#include "MapAccess.h"
#include "CounterStation.h"
#include "TrashStation.h"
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

// 用外部地图和判单替身检查 A 的交接边界。
void checkMap() {
  KitchenSession g;
  MapBinding m;
  m.world.bounds={0,0,1280,720};
  m.world.walls.push_back({1100,0,40,300});
  m.first={1000,100};
  m.second={980,150};
  CookingSlot shared;
  int calls=0;
  bool accept=false;
  m.submit=[&](const Plate &plate){++calls;return accept && !plate.isEmpty();};
  m.targets={{Action::Bread,{1000,100},{}},{Action::PlateSource,{1000,220},{}},
             {Action::Serve,{1000,340},{}},
             {Action::Heat,{1000,460},[&](Player &p){
                return p.empty()?shared.take(p,{1000,460}):shared.put(p,{1000,460});
             }}};
  check(g.bind(m));
  auto &p=g.player;
  g.step({1,0},{},0.25f);
  check(p.position.x>1000 && p.position.x<=1084);
  p.position=m.first;
  check(g.use(p) && p.ingredient()->getType()==IngredientType::Bread);
  Ingredient *bread=p.ingredient();
  check(p.discard(p.position));
  p.position={1000,220};
  check(g.use(p));
  Plate *dish=p.plate();
  check(dish->addIngredient(*bread));
  check(!g.use(p) && calls==0);
  p.position={1000,340};
  g.pauseInput(true);
  check(!g.use(p) && calls==0);
  g.pauseInput(false);
  check(!g.use(p) && calls==1 && p.plate()==dish && !dish->isEmpty());
  accept=true;
  check(g.use(p) && calls==2 && dish->isEmpty() && p.empty());
  check(!g.use(p) && calls==2);
  p.position={1000,460};
  check(p.supply(g.items,IngredientType::Meat,p.position));
  ChoppingStation board;
  check(p.chop(board,p.position) && g.use(p));
  g.step({},{},3);
  check(shared.item && !shared.item->isCooked());
  shared.update(3);
  check(shared.item->isCooked() && g.use(p));
}


// 测试只替换地图绘制，工位和菜谱使用 B 分支的真实实现。
struct LogicMap {
  // 提供与 B 相同的数据形状，验证交互点与台面中心可以不同。
  struct Entry { int id; Vec interactionPosition; };
  struct Box {Vec origin; struct {float width,height;} size;};
  bool night=false;
  Box getWalkableBounds() const {return {{0,64},{1280,656}};}
  std::vector<Box> getObstacles() const {return {{{448,40},{64,48}}};}
  Vec getPlayerSpawn(bool other) const {return {(night?416.f:200.f)+(other?60.f:0.f),200};}
  Vec getIngredientSupplyPosition(IngredientType type) const {
    float y=type==IngredientType::Meat?448.f:type==IngredientType::Lettuce?512.f:384.f;
    return {night?1120.f:96.f,y-(night?84.f:70.f)};
  }
  Vec getPlateSupplyPosition() const {return night?Vec{256,128}:Vec{288,64};}
  Vec getDeliveryPosition() const {return night?Vec{1088,128}:Vec{608,64};}
  Vec getTrashPosition() const {return night?Vec{144,128}:Vec{1116,64};}
  Vec getChoppingPosition() const {return night?Vec{352,424}:Vec{416,660};}
  Vec getCookingInteractionPosition() const {return night?Vec{864,400}:Vec{864,600};}
  std::vector<Entry> entries{{7,{480,64}}};
  CounterStation desk;
  CookingStation stove;
  ChoppingStation board;
  TrashStation bin;
  const std::vector<Entry>& getCounters() const { return entries; }
  CounterStation *getCounterById(int id) { return id==7?&desk:nullptr; }
  bool putIngredientOnCounter(int,Ingredient &i){return desk.placeIngredient(i);}
  bool putPlateOnCounter(int,Plate &p){return desk.placePlate(p);}
  bool addIngredientToCounterPlate(int,Ingredient &i){return desk.addIngredient(i);}
  Ingredient *takeIngredientFromCounter(int){return desk.takeIngredient();}
  Plate *takePlateFromCounter(int){return desk.takePlate();}
  bool putIngredientOnChoppingStation(Ingredient &i){return board.placeIngredient(i);}
  Ingredient *takeIngredientFromChoppingStation(){return board.takeIngredient();}
  bool putIngredientOnCookingStation(Ingredient &i){return stove.startCooking(i);}
  Ingredient *takeIngredientFromCookingStation(){return stove.takeIngredientPtr();}
  bool discardIngredient(Ingredient *i){return bin.discardIngredient(i);}
  std::vector<Ingredient*> discardPlate(Plate &p){return bin.discardPlate(p);}
  RecipeCheckResult inspectDish(const Plate &p,RecipeType &t){return Recipe().identifyRecipe(p,t);}
};

void checkBranchB(){
  KitchenSession g;
  LogicMap night;
  night.night=true;
  KitchenSession second;
  auto alternate=MapAccess::build(night,[](RecipeType,const Plate &){return false;});
  check(second.bind(alternate) && second.setDuo(true));
  check(second.player.position.x==416 && second.partner.position.x==476);
  check(!second.world.free({480,80},16) && second.world.free({864,400},16));
  auto &red=second.partner;
  red.position={1070,364};
  check(second.use(red) && red.ingredient()->getType()==IngredientType::Meat);
  red.position={352,365};
  check(second.use(red));
  second.player.position=red.position;
  check(second.use(second.player) && second.player.ingredient()->isChopped());
  second.player.position={864,400};
  check(second.use(second.player) && night.stove.getIngredient());
  red.position={256,176};
  check(second.use(red) && red.plate());
  red.position={144,180};
  check(second.use(red) && red.empty());
  LogicMap map;
  int orders=0;
#ifdef TEAM_ORDER_TEST
  restaurant::RestaurantBoard realBoard;
  realBoard.press(restaurant::Action::Market);
  auto layout=MapAccess::build(map,[&](RecipeType,const Plate &dish){
    ++orders;
    return realBoard.deliver(dish).status==DeliveryStatus::Accepted;
  });
#else
  auto layout=MapAccess::build(map,[&](RecipeType type,const Plate &){
    ++orders;
    return type==RecipeType::VeganRoujiamo;
  });
#endif
  check(g.bind(layout) && g.setDuo(true));
  auto use=[&](Player &p,float x,float y){
    p.position={x,y};
    check(g.world.free(p.position,p.radius));
    return g.use(p);
  };
  Player &a=g.player,&b=g.partner;
  check(use(a,150,384));
  auto *meat=a.ingredient();
  check(use(a,416,600) && map.board.getIngredient()==meat);
  check(use(b,416,600) && b.ingredient()==meat && meat->isChopped());
  check(use(b,864,600) && map.stove.getIngredient()==meat);
  g.step({},{},3);
  check(map.stove.getCookingTime()==0);
  map.stove.updateCooking(3);
  check(use(a,864,600) && a.ingredient()==meat && meat->isCooked());
  check(use(a,1116,120));
  check(use(a,288,120) && use(a,480,120));
  check(use(b,150,320) && use(b,480,120));
  check(use(a,480,120) && !use(a,608,120) && orders==0 && a.plate());
  check(use(a,480,120));
  check(use(b,150,448) && use(b,416,600) && use(a,416,600));
  check(use(a,480,120) && use(b,480,120));
  check(use(b,608,120) && orders==1 && b.empty());
#ifdef TEAM_ORDER_TEST
  check(realBoard.session().score()==25);
  check(!use(b,608,120) && realBoard.session().score()==25);
#endif

}

int main() {
  checkBranchB();
  checkMap();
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
