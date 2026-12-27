# 限时餐厅

2026 年《程序设计范式》期末项目（第二题）

- [A 玩家与操作](PART_A/README.md)
- [B 厨房、早市地图和夜市地图](docs/module-B-maps.md)
- [C 选关、订单与游戏流程](src/C/README.md)

## Windows 正式版

在 Visual Studio 安装 C++ 桌面开发工具。准备完整的 Cocos2d-x 3.17.2 SDK 和 CMake。在项目根目录运行以下命令，按实际安装位置替换 SDK 路径。官方 Windows 依赖使用 Win32。

```powershell
cmake -S src/C/cocos/windows -B build-win -A Win32 -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCOCOS2DX_ROOT_PATH=C:/SDK/cocos2d-x-3.17.2
cmake --build build-win --config Release
```

运行生成的 RestaurantTeam.exe，并保留同目录的 DLL 和 Resources。菜单可选早市或夜市。使用 WASD 移动、F 操作、Esc 暂停。
