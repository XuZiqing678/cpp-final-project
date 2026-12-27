#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
source ./build-paths.sh
logic_only=false
if [[ "${1:-}" == "--logic-only" ]]; then
    logic_only=true
    shift
fi
if [[ ! -f "$b/Recipe.cpp" ]]; then
    echo "请设置 B_SRC 为 B 模块源码目录的绝对路径。" >&2
    exit 1
fi
if ! "$logic_only" && [[ ! -f "$a/KitchenSession.cpp" ]]; then
    echo "缺少 A 源码，无法运行键盘联调测试。请设置 A_SRC，或用 --logic-only 只跑 C 的规则测试。" >&2
    exit 1
fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/partc-tests.XXXXXXXX")"
trap 'rm -rf -- "${tmp:?}"' EXIT
cxx="${CXX:-c++}"
flags=(-std=c++11 -Wall -Wextra -pedantic -I . -I "$b")
if "$cxx" --version | grep -qi clang; then flags+=(-Wno-invalid-utf8); fi
for test in GameSessionTest BoardTest; do
    "$cxx" "${flags[@]}" "$@" "tests/$test.cpp" GameSession.cpp OrderManager.cpp \
        RestaurantBoard.cpp "$b"/{Ingredient,Recipe,Plate,Workstation,CookingStation}.cpp \
        -o "$tmp/$test"
    "$tmp/$test"
done
if ! "$logic_only"; then
    flags+=(-I "$a" -DRESTAURANT_ENABLE_PLAYABLE)
    "$cxx" "${flags[@]}" "$@" tests/KitchenPlayTest.cpp KitchenPlay.cpp \
        GameSession.cpp OrderManager.cpp RestaurantBoard.cpp \
        "$a"/{CollisionManager,CookingSlot,ItemManager,KitchenSession,Player}.cpp \
        "$b"/{Ingredient,Recipe,Plate,Workstation,CookingStation,ChoppingStation,PlatingStation}.cpp \
        -o "$tmp/KitchenPlayTest"
    "$tmp/KitchenPlayTest"
else
    echo "Logic-only mode: keyboard integration test skipped by request."
fi
if [[ -n "${COCOS_ROOT:-}" ]]; then
    "$cxx" "${flags[@]}" "$@" -isystem "$COCOS_ROOT" -isystem "$COCOS_ROOT/cocos" \
        -c cocos/RestaurantLayer.cpp -o "$tmp/RestaurantLayer.o"
    echo "Cocos2d-x layer compiled (object only)"
fi
