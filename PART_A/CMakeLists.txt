cmake_minimum_required(VERSION 3.10)
project(KitchenA LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 11)
set(B ../PART_B_20261213/PART_B_code)
# A 与 B 共用一个逻辑库，测试入口单独编译。
add_library(kitchen_a
    src/CollisionManager.cpp
    src/ItemManager.cpp
    src/KitchenSession.cpp
    src/Player.cpp
    src/CookingSlot.cpp
    ${B}/Ingredient.cpp ${B}/Plate.cpp ${B}/Workstation.cpp ${B}/ChoppingStation.cpp ${B}/CookingStation.cpp ${B}/PlatingStation.cpp ${B}/Recipe.cpp)
target_include_directories(kitchen_a PUBLIC src ${B})
if(MSVC)
 target_compile_options(kitchen_a PRIVATE /utf-8)
endif()
# 控制台测试独立运行，避免与游戏入口冲突。
add_executable(a_tests tests/main.cpp)
target_link_libraries(a_tests kitchen_a)
enable_testing()
add_test(NAME a_tests COMMAND a_tests)
