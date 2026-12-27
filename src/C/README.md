# 限时餐厅 C 模块（选关、订单、计分与游戏流程）

C 模块负责选关、订单、计时、计分、暂停和结算。可玩场景通过 A 的角色、碰撞和物品系统操作 B 的食材、加工工位和菜谱，用 C 统一驱动时间和出餐。

- A 模块负责角色移动、墙体碰撞和手持物品管理。可玩版复用 A 的玩家与厨房交互代码，并把 Baker 的站立和行走动画接到同一个角色上。
- B 模块负责食材、餐盘、加工工位和菜谱判断。C 根据 B 返回的菜品判断结果匹配订单并计分。

## 怎么玩

在 Mac 双击「限时餐厅可玩版.app」，选早市或夜市。用 **WASD** 移动，用 **F** 操作附近的工位或交单，用 **Esc** 暂停或继续。靠近的工位会高亮，手里拿着的物品显示在厨房底部。

1. 到领盘处按 F，把餐盘拿到装盘台，再按 F 放下。
2. 到取生菜处拿生菜，在砧板切好，然后回装盘台把生菜放进盘里。取面包并加到同一个盘里，就做好了素食夹馍。
3. 空手在装盘台按 F 拿盘，走到绿色出餐口按 F。早市第一单素食夹馍得 25 分。交错时保留餐盘，原因显示在底部。
4. 肉先切再进炉灶，加热 3 秒可取，满 5 秒烧焦。暂停时炉灶、关卡和订单同时停表。重开会恢复初始场景、物品、订单和分数。

早市 90 秒、目标 80 分。夜市 100 秒、目标 140 分。夜市两张全肉单分别有 28 秒和 38 秒，先交第一张。上一单成功后的 12 秒内再交对，加 5 分。错单和超时中断奖励，暂停保留剩余窗口。

## 代码分工与验证

| 文件 | 职责 |
| --- | --- |
| OrderManager / GameSession | 菜谱判定、同菜按出现顺序匹配、有效时间、得分和连单规则。 |
| RestaurantBoard | 选关、订单、倒计时、反馈和结算。 |
| KitchenPlay | 键盘操作和四方向帧选择。复用 A 的玩家、碰撞、持物和工位交互，连接 B 的食材加工及 C 的交付。 |
| cocos/RestaurantLayer | Cocos2d-x 触摸、键盘和绘制，提供可玩场景入口及接入团队厨房的工厂入口。 |
| preview | Mac 与 Windows 独立试玩入口，共用 KitchenPlay。ServeSample.h 仅为测试组装餐盘。 |
| tests | 独立测试入口，分别构建运行。 |

在 C 模块目录执行以下命令。A_SRC 指向有 KitchenSession.cpp 的目录，B_SRC 指向有 Recipe.cpp 的目录。仓库基线为 [A d08012d](https://github.com/XuZiqing678/cpp-final-project/tree/d08012ddbfa4573022ef79dd33e3bc24df8f23df/PART_A) 和 [B fef0428](https://github.com/XuZiqing678/cpp-final-project/tree/fef0428bc7f2ecf56647e3791b44af98adce6ce4/src/B)。

```bash
A_SRC="/absolute/path/to/PART_A/src" B_SRC="/absolute/path/to/src/B" bash tests/run.sh
A_SRC="/absolute/path/to/PART_A/src" B_SRC="/absolute/path/to/src/B" bash tests/run.sh -O2 -DNDEBUG
A_SRC="/absolute/path/to/PART_A/src" B_SRC="/absolute/path/to/src/B" \
  BAKER_SHEET="/absolute/path/to/PixelTownsfolk/sheets/Baker.png" \
  APP_PATH="/absolute/path/to/限时餐厅可玩版.app" bash preview/build-mac.sh
```

合并后的工程可自动识别新版 A 路径。只运行 C 规则测试时，显式使用 `bash tests/run.sh --logic-only`。设置 COCOS_ROOT 后，测试脚本还会用引擎头文件编译场景层。键盘测试通过移动和操作键制作两份全肉夹馍，验证了撞墙、动画方向、暂停恢复、重开、错误保留餐盘和夜市 75 分。Mac 构建需要命令行开发工具。

### Cocos2d-x 接入

1. 设计分辨率为 1280×720，使用 SHOW_ALL。添加 C 的 GameSession.cpp、OrderManager.cpp、RestaurantBoard.cpp、KitchenPlay.cpp 和 cocos/RestaurantLayer.cpp。包含目录加入 C、A/src 与 B。添加 A 的五个逻辑源文件与 B 的食材、餐盘、菜谱和切配、烹饪、装盘工位源文件。测试和 Mac 预览分开构建。
2. 启用 RESTAURANT_ENABLE_PLAYABLE，启动 `restaurant::RestaurantLayer::createPlayableScene()`，并将作者原包中的 Baker.png 放入引擎资源目录的 `characters/baker.png`。启动代码可以在程序进入后台时调用场景层的 `pauseGameplay()`。C 用 UTF-8 编译，B 的原文件按实际编码设置。
3. 使用队友的正式厨房时，将 `cocos/TeamScene.cpp` 加入项目，加入 `PART_A/cocos` 头文件目录并编译 B 的 KitchenMap.cpp、CounterStation.cpp 和 TrashStation.cpp。引入 `cocos/TeamScene.h`，从 AppDelegate 中调用 `restaurant::createTeamScene()`。将 A 的 `Resources/Baker/` 目录与 B 的厨房图片一起放进引擎资源搜索路径。C 统一推进厨房时钟，使用 A 的操作与交单回调，并显示错误餐盘的原因。
4. 团队入口将选关编号传给 B 的 `KitchenMap::createMap(KitchenLayout)`。早市加载 `MorningMarket`，夜市加载 `NightMarket`。出生点、工位和碰撞从 B 的地图读取。重开会再创建当前关卡的地图和玩家。

### Windows 展示

Windows 独立试玩版使用 `preview/windows/build.ps1` 构建。参数 `-ASource` 和 `-BSource` 指向 A、B 的源码目录，`-BakerSheet` 指向作者下载包中的 Baker.png，`-Output` 指向运行包目录。在 Windows 上解压整个运行包，双击 `RestaurantPreview.exe`。同目录须保留 `characters/baker.png`。

正式团队入口的 CMake 工程在 `cocos/windows`。把三个分支合到一个工作目录，保留 A 的 `PART_A`、B 的 `src/B` 与 `resources/B`、C 的 `src/C`。从合并目录根部在 Windows 终端执行：

```powershell
cmake -S src/C/cocos/windows -B build-win -A Win32 -DCOCOS2DX_ROOT_PATH=C:/SDK/cocos2d-x-3.17.2
cmake --build build-win --config Release
```

CMake 从 A、B 读取运行资源，也可以用 `GAME_RESOURCES` 指定已合好的资源目录。分开检出三个分支时，可用 `A_ROOT`、`B_SRC`、`B_RESOURCES` 指定来源。Cocos2d-x 3.17.2 官方 Windows 预编译依赖使用 Win32。生成的目标为 `RestaurantTeam`。团队场景源文件通过 Cocos2d-x 3.17.2 编译检查，Windows 链接及整局实机验收仍需进行。

### Baker 与课程提交

Baker 来自 Anemon Creative 的 Pixel Townsfolk v1.0。原图 192×128，像素帧 32×32。四行是下、左、右、上，每行两帧待机和四帧行走。按照授权使用，公开源码包只提供加载代码与官方来源。作者允许游戏使用和修改，限制单独分发精灵文件。[作者发布页](https://anemoncreative.itch.io/pixel-townsfolk-free-sprites)

AI 辅助用于代码的格式完善。

### 参考来源

- A 模块的角色移动、碰撞、手持物品和工位交互。[小组 A 模块说明](https://github.com/XuZiqing678/cpp-final-project/blob/d08012ddbfa4573022ef79dd33e3bc24df8f23df/PART_A/README.md)
- B 模块分工、菜谱和对象所有权。[小组 B 模块说明](https://github.com/XuZiqing678/cpp-final-project/blob/fef0428bc7f2ecf56647e3791b44af98adce6ce4/docs/module-B.md)
- 引擎帧更新与调度。[Cocos2d-x 3.17.2 节点调度](https://github.com/cocos2d/cocos2d-x/blob/1528ea01d2749b4ef65e97f79cffa6135fe13c4d/cocos/2d/CCNode.cpp#L1533-L1560)
- 订单倒计时与得分反馈设计。[Taste from Another Place](https://github.com/mikegiannako/taste-from-another-place/blob/main/src/orders.cpp)
