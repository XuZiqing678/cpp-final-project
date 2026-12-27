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
  static MapBinding build(Map &map, SubmitOrder order) {
    MapBinding result;
    // B 的矩形已包含可视原点，直接转成 A 的逻辑坐标，避免二次缩放。
    auto vec=[](const decltype(map.getPlayerSpawn(false)) &v) { return Vec{v.x,v.y}; };
    const auto bounds=map.getWalkableBounds();
    result.world.bounds={bounds.origin.x,bounds.origin.y,bounds.size.width,bounds.size.height};
    result.first=vec(map.getPlayerSpawn(false));
    result.second=vec(map.getPlayerSpawn(true));
    for(const auto &r:map.getObstacles())
      result.world.walls.push_back({r.origin.x,r.origin.y,r.size.width,r.size.height});
    auto add=[&](Action action,Vec pos,std::function<bool(Player&)> run) {
      result.targets.push_back({action,pos,run});
      // 操作点与障碍物分开，炉灶前方也可以站人。
    };
    // B 的普通台面以注册位置和 id 为准，回调捕获编号而非循环引用。
    for(const auto &entry:map.getCounters()) {
      int id=entry.id;
      add(Action::Worktop,vec(entry.interactionPosition),[&map,id](Player &p){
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
    // A 按 B 提供的位置发放物品，管理器统一负责释放。
    add(Action::Lettuce,vec(map.getIngredientSupplyPosition(IngredientType::Lettuce)),{});
    add(Action::Meat,vec(map.getIngredientSupplyPosition(IngredientType::Meat)),{});
    add(Action::Bread,vec(map.getIngredientSupplyPosition(IngredientType::Bread)),{});
    add(Action::PlateSource,vec(map.getPlateSupplyPosition()),{});
    add(Action::Serve,vec(map.getDeliveryPosition()),{});
    add(Action::Bin,vec(map.getTrashPosition()),[&map](Player &p){
      if(p.empty()) return p.fail("Empty hands");
      if(p.plate()) map.discardPlate(*p.plate());
      else if(!map.discardIngredient(p.ingredient())) return p.fail("Cannot discard");
      p.heldPlate=nullptr;
      p.heldIngredient=nullptr;
      return p.done();
    });
    // 地图方法负责更新工位图标。取回时使用 B 实际返回的地址。
    for(bool hot:{false,true}) {
      add(hot?Action::Heat:Action::Chop, vec(hot?map.getCookingInteractionPosition():map.getChoppingPosition()),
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
