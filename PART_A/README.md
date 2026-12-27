# A：玩家控制与食材系统

已实现独立 C++11 逻辑，直接链接 B 原始代码；B 文件未修改。Cocos2d-x 接入示例位于 cocos/PlayerLayer.h（按 3.x API 编写，尚未在引擎内编译验证）。这不是三人项目的完整游戏。

## 单人和同屏双人

默认单人，F2 加入红色玩家，F1 回单人。红方需先空手。两人可重叠，分别与墙碰撞。交互按按下顺序结算，松开再按可再次操作。状态栏显示各自手持和最近反馈。

|动作|蓝方 P1|红方 P2|
|---|---|---|
|移动|WASD|方向键|
|拾取|E|K|
|放下食材|Q 向右 40|L 向左 40|
|使用最近工位|F|J|

靠近白点 72 单位内操作。取肉、生菜或面包后到 Chop 切配，Heat 持料放入、空手取回。肉在 3 秒熟、5 秒焦。Plate 领盘，Assemble 持盘放下、持料装盘、空手取走。Bin 清空手持。右侧装盘台需绕过中间墙。蓝方仍可用 1/2/3 取料。

协作演示：蓝方取肉切好放锅，红方领盘放到装盘台，蓝方取回熟肉装盘，红方加面包后取盘。C 可读取 game.player 或 game.partner 的 plate()，在成功结算后再丢弃。暂停时调用图层 setPaused(true)，恢复时传 false。图层按 960×640 设计，通过 scene->addChild(PlayerLayer::create()) 接入。

## 单人和同屏双人

默认单人，F2 加入红色玩家，F1 回单人。红方需先空手。两人可重叠，分别与墙碰撞。交互按按下顺序结算，松开再按可再次操作。状态栏显示各自手持和最近反馈。

|动作|蓝方 P1|红方 P2|
|---|---|---|
|移动|WASD|方向键|
|拾取|E|K|
|放下食材|Q 向右 40|L 向左 40|
|使用最近工位|F|J|

靠近白点 72 单位内操作。取肉、生菜或面包后到 Chop 切配，Heat 持料放入、空手取回。肉在 3 秒熟、5 秒焦。Plate 领盘，Assemble 持盘放下、持料装盘、空手取走。Bin 清空手持。右侧装盘台需绕过中间墙。蓝方仍可用 1/2/3 取料。

协作演示：蓝方取肉切好放锅，红方领盘放到装盘台，蓝方取回熟肉装盘，红方加面包后取盘。C 可读取 game.player 或 game.partner 的 plate()，在成功结算后再丢弃。暂停时调用图层 setPaused(true)，恢复时传 false。图层按 960×640 设计，通过 scene->addChild(PlayerLayer::create()) 接入。

## 构建与验证

实际验证环境为 Windows、w64devkit GCC 16.2、C++11、CMake 和 Ninja。控制台测试无需图片和音频。图层面向 Cocos2d-x 3.x，具体版本与团队引擎工程一致。构建目录中直接运行 a_tests.exe，多配置生成器使用 Debug/a_tests.exe。
需要 CMake 3.20+ 和 Ninja 和 C++11 编译器。保持 PART_A 与 PART_B_20261213 同级。在 PART_A 中运行：

```powershell
cmake -S . -B build -G Ninja -G Ninja
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

本机使用 g++ 以 C++11 编译 A、B 逻辑与 tests/main.cpp，集成检查通过。

## 接入 Cocos2d-x
在团队通过 cocos new 创建的 C++ 工程中，添加 src/KitchenSession.cpp、src/CollisionManager.cpp、src/ItemManager.cpp、src/Player.cpp、src/CookingSlot.cpp 和 CMakeLists.txt 列出的 B 源文件，添加两个头文件目录；不要加入 B/main.cpp。场景 include PlayerLayer.h 后 addChild(PlayerLayer::create())。示例使用 960×640 坐标，团队应统一设计分辨率。

WASD 移动，E 拾取，Q 向右放置；靠近 (100,100)、(100,200)、(100,300) 时分别按 1、2、3 无限取肉、生菜和面包。示例显示墙体、玩家、落地食材和反馈，仅演示 A 的交互。工位图形和两张地图需要与 B/C 场景集成。

## 职责及接口
- Player：位置、速度、归一化斜向移动、单手物品、交互距离及反馈。食材和餐盘互斥持有。失败不清空手持对象。
- CollisionManager：矩形障碍、边界、轴向滑动和小步碰撞，角色用包围正方形近似。异常 dt 忽略，单帧最多处理 0.25 秒移动。
- ItemManager：unique_ptr 拥有食材和餐盘；扩容不改变对象地址，兼容 B 的引用和裸指针。nearest/pickup/drop 管理落地食材。
- CookingSlot：补充 B 没有返回的食材身份，必须统一通过 put/take 操作，禁止混用外部 startCooking/takeIngredient；update(dt, paused) 负责暂停防护。

切配时食材留在手上；放入加热工位后清空手持；取回成功后恢复手持。提前取出遵循 B 现有规则。餐盘由 makePlate 创建后从餐盘供应点交给玩家，再放入 PlatingStation；食材装盘后从手中移除。

## 生命周期与 C 的协作
所有权在 ItemManager，B 借用地址。丢弃仅解除手持、清空餐盘内容，食材存储保留到关卡结束，避免悬空指针；长时间无限取料会积累内存。关卡结束必须先销毁工位/场景借用者和 Player，再销毁 ItemManager；重开建议重建整个关卡对象。不要直接清空公开 items/plates，也不要重复将同一 Plate 指针交给不同玩家或工位。餐盘供应点的占用由场景控制。

C 通过 player.plate() 获取待交付餐盘，使用 B 的 Recipe 判定；交付结算成功后调用 player.discard(出餐口坐标) 清空并解除持有，之后供应新盘。订单计分、菜单、两张地图和结算属于 C/共同集成，未在 A 中实现。暂停时停止 Player 更新并向 CookingSlot 传 paused=true；清空键盘状态可由场景重建或自行补充。

## 验证和答辩
测试覆盖墙体阻挡、满手拒绝、切配加热取回、暂停加工、放置拾取、装盘及素肉夹馍匹配。Cocos 图层仍需在引擎中验证键盘和绘制。使用 STL 容器管理集合、unique_ptr 管理所有权、类封装控制状态；B 的工位继承继续复用。不要宣称这些代码已经引擎验收。

## AI 使用与 Git
本目录代码和说明由本次 AI 对话辅助生成，请保存完整对话，按课程要求注明对应模块，并理解碰撞、所有权和交接逻辑。尚未初始化 Git 或创建 GitHub 仓库；团队建立仓库后按真实开发过程提交，不补造历史。建议先提交 B 原始参考，再提交 A 模块，实际验证及修复分别提交。

## Source layout

Geometry.h 定义坐标和矩形，PlayerSystem.h 汇总五个逻辑类。
