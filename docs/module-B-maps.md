# B 模块厨房地图交接

这份交付包包含早市和夜市的地图与工位源码，以及地图使用的运行素材。夜市包括右侧取料区、左侧切配台、右侧炉灶、中间台面、领盘点、垃圾桶和出餐口。两张地图共用食材、餐盘和工位规则。

## 场景接入

将 `src/B` 的头文件目录和源文件加入团队的 Cocos2d-x 3.17.2 游戏工程，将 `resources/B` 的内容合入游戏的 `Resources` 目录，保留文件名及 `fonts` 相对路径。

```cpp
auto* morning = KitchenMap::createMap(KitchenLayout::MorningMarket);
auto* night = KitchenMap::createMap(KitchenLayout::NightMarket);
```

每次进入或重开关卡时创建所选地图的新实例。在当前 A+B 联调版中，可以用 `PlayerLayer::createForLayout(KitchenLayout::NightMarket)` 创建已绑定玩家的图层。该图层会创建并挂载对应的 `KitchenMap`，同时统一推动炉灶计时。选关场景只需要挂载这个玩家图层。

地图通过 `getPlayerSpawn(false)` 和 `getPlayerSpawn(true)` 提供两个出生点。碰撞读取 `getWalkableBounds()` 和 `getObstacles()`，台面交互读取 `getCounters()` 中每个台面的 `interactionPosition`。C 通过 `getDeliveryPosition()` 获取出餐位置，通过 `inspectDish()` 识别菜品，再接入自己的订单结算。

## 联调验收

本地 Win32 联调版默认进早市，按 F3 切换地图并开始新一局。场景验证确认两个出生点都能到达早市 47 个交互点、夜市 15 个交互点及各自的出餐口。夜市已验证取料、切配、加热、领盘、装盘和丢弃。实际交付订单与计分由正式选关和订单场景接入。