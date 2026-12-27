#pragma once
#include "KitchenSession.h"
#include "Recipe.h"
namespace kitchen {
// C 只在成功结算一张订单后返回 true。
using SubmitOrder = std::function<bool(RecipeType, const Plate &)>;

class MapAccess {
public:
  // 模板让测试可以替换绘图层，正式实例使用 B 的 KitchenMap。
  template<class Map>
  static MapBinding build(Map &map, Rect view, SubmitOrder order) {
    MapBinding result;
    float x=view.x, y=view.y, top=y+view.h-64;
    result.world.bounds={x+64,y,view.w-128,view.h-64};
    result.first={x+192,y+192};
    result.second={x+288,y+192};
    auto add=[&](Action action,Vec pos,std::function<bool(Player&)> run) {
      result.targets.push_back({action,pos,run});
      result.world.walls.push_back({pos.x-32,pos.y-32,64,64});
    };
    // B 的普通台面以注册位置和 id 为准，回调捕获编号而非循环引用。
    for(const auto &entry:map.getCounters()) {
      int id=entry.id;
      add(Action::Worktop,{entry.position.x,entry.position.y},[&map,id](Player &p){
        auto *desk=map.getCounterById(id);
        if(!desk) return p.fail("Unknown counter");
        if(p.empty()) {
          if(desk->getPlate()) p.heldPlate=map.takePlateFromCounter(id);
          else p.heldIngredient=map.takeIngredientFromCounter(id);
          return p.empty()?p.fail("Empty counter"):p.done();
        }
        bool ok=p.plate()?map.putPlateOnCounter(id,*p.plate()):
                desk->getPlate()?map.addIngredientToCounterPlate(id,*p.ingredient()):
                                 map.putIngredientOnCounter(id,*p.ingredient());
        if(!ok) return p.fail("Counter busy");
        p.heldIngredient=nullptr;
        p.heldPlate=nullptr;
        return p.done();
      });
    }
    // 本版 B 的 supply getter 只有声明，按 createFurniture 的格心设置交互点。
    add(Action::Lettuce,{x+96,y+448},{});
    add(Action::Meat,{x+96,y+384},{});
    add(Action::Bread,{x+96,y+320},{});
    add(Action::PlateSource,{x+288,y+64},{});
    add(Action::Serve,{x+608,y+64},{});
    add(Action::Bin,{x+1116,y+64},[&map](Player &p){
      if(p.empty()) return p.fail("Empty hands");
      if(p.plate()) map.discardPlate(*p.plate());
      else if(!map.discardIngredient(p.ingredient())) return p.fail("Cannot discard");
      p.heldPlate=nullptr;
      p.heldIngredient=nullptr;
      return p.done();
    });
    // 地图方法负责更新工位图标。取回时使用 B 实际返回的地址。
    for(bool hot:{false,true}) {
      add(hot?Action::Heat:Action::Chop, {x+(hot?864.f:416.f),top+4},
          [&map,hot](Player &p){
        if(p.plate()) return p.fail("Put down plate");
        if(p.empty()) {
          p.heldIngredient=hot?map.takeIngredientFromCookingStation():
                               map.takeIngredientFromChoppingStation();
          return p.heldIngredient?p.done():p.fail("Station empty");
        }
        bool ok=hot?map.putIngredientOnCookingStation(*p.ingredient()):
                    map.putIngredientOnChoppingStation(*p.ingredient());
        if(!ok) return p.fail("Busy or invalid food");
        p.heldIngredient=nullptr;
        return p.done();
      });
    }
    if(order) result.submit=[&map,order](const Plate &dish){
      RecipeType type{};
      return map.inspectDish(dish,type)==RecipeCheckResult::Valid && order(type,dish);
    };
    return result;
  }
};
} // namespace kitchen
