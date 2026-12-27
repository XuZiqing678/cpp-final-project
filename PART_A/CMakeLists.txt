cmake_minimum_required(VERSION 3.10)
project(KitchenA LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 11)
set(B "" CACHE PATH "Directory containing B logic sources")
set(B_TARGET "" CACHE STRING "Existing team target for B")
if(NOT B_TARGET AND NOT B)
  find_path(B_INCLUDE Ingredient.h PATHS ${CMAKE_CURRENT_SOURCE_DIR}/../src/B ${CMAKE_CURRENT_SOURCE_DIR}/../B ../PART_B/src/B ../PART_B/src ../PART_B NO_DEFAULT_PATH)
  if(NOT B_INCLUDE)
    message(FATAL_ERROR "Set -DB=<directory containing Ingredient.h> or -DB_TARGET=<team target>")
  endif()
  set(B "${B_INCLUDE}")
endif()
# A 与 B 共用一个逻辑库，测试入口单独编译。
add_library(kitchen_a
    src/CollisionManager.cpp
    src/ItemManager.cpp
    src/KitchenSession.cpp
    src/Player.cpp
    src/CookingSlot.cpp
    )
target_include_directories(kitchen_a PUBLIC src)
if(B_TARGET)
  target_link_libraries(kitchen_a PUBLIC ${B_TARGET})
else()
  target_include_directories(kitchen_a PUBLIC ${B})
  target_sources(kitchen_a PRIVATE ${B}/Ingredient.cpp ${B}/Plate.cpp ${B}/Workstation.cpp ${B}/ChoppingStation.cpp ${B}/CookingStation.cpp ${B}/PlatingStation.cpp ${B}/Recipe.cpp ${B}/CounterStation.cpp ${B}/TrashStation.cpp)
endif()
if(MSVC)
 target_compile_options(kitchen_a PRIVATE /utf-8)
endif()
# 控制台测试独立运行，避免与游戏入口冲突。
option(KITCHEN_A_TESTS "Build standalone tests" ON)
if(KITCHEN_A_TESTS)
add_executable(a_tests tests/main.cpp)
target_link_libraries(a_tests kitchen_a)
enable_testing()
add_test(NAME a_tests COMMAND a_tests)
endif()
