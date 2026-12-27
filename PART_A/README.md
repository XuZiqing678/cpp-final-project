# Part A · 新版 B 双地图适配

将 PART_A 与仓库 src 放在同一级。需要本次 feature/module-b 的 src/B。C 沿用原分支。
在 PART_A 内执行以下命令，使用 C++11、CMake 和 Ninja。

    cmake -S . -B build -G Ninja
    cmake --build build
    ctest --test-dir build --output-on-failure

## 正式场景

把本目录的 TeamScene.cpp 加入 Cocos2d-x 游戏目标，旧入口同名文件只编译一次。包含 PART_A/cocos、PART_A/src、src/B、src/C/cocos。编译 B 的 KitchenMap.cpp、C 的 RestaurantLayer.cpp，链接合并版 team_c。由 AppDelegate 调用 createTeamScene()。复制 resources/B 的内容和 PART_A/Resources/Baker 到 Resources，保留 fonts 子目录。

C 选关 1 创建 MorningMarket，2 创建 NightMarket。由 C 每帧驱动 PlayerLayer，再由 A 更新 B 一次。暂停由 C 的输入回调清键。两局都使用新会话。B 提供地图坐标、出生点、障碍及台面 interactionPosition，A 负责手持和生成。切勿在父节点缩放后再次手动缩放工位坐标。

## 操作与交接

默认单人，F2 双人，红方空手时 F1 返回单人。蓝方 WASD 移动、E 拾取、Q 放下、F 操作。红方方向键移动、K 拾取、L 放下、J 操作。切配和加热均需放入再空手取回。空手领取餐盘，放到普通台面后添加食材，空手取盘。交付时先由 B 识别，再由 C 判单，成功后清盘。

## 验证范围

控制台使用地图替身与真实 B 工位，覆盖两图不同位置、双人出生、碰撞和交接。合并工程另有真实 C 订单测试。图形引擎内还需确认台面边缘、HUD、Baker 和夜市路径。AI 辅助修改接口、场景接入和测试，保留本次对话用于课程记录。
