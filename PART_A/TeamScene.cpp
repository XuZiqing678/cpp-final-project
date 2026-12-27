#include "RestaurantLayer.h"
#include "PlayerLayer.h"

// C 调度 A，A 调度 B。每次选关或重开都创建新的会话。
cocos2d::Scene *createTeamScene() {
  return restaurant::RestaurantLayer::createScene(
      [](int level, restaurant::RestaurantLayer &hud) -> cocos2d::Node * {
        // 关卡编号与 C 的选关保持一致，每次重开都创建新地图。
        const auto layout = level == 2 ? KitchenLayout::NightMarket
                                       : KitchenLayout::MorningMarket;
        auto *map = KitchenMap::createMap(layout);
        auto *players = PlayerLayer::create();
        if (!map || !players) return nullptr;
        auto submit = [&hud](RecipeType, const Plate &dish) {
          return hud.deliver(dish).status == DeliveryStatus::Accepted;
        };
        if (!players->attachKitchen(*map, submit)) return nullptr;
        players->addChild(map, -1);
        hud.setKitchenInputPauseHandler(
            [players](bool paused) { players->setPaused(paused); });
        return players;
      });
}
