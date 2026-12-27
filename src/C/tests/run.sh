#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
b="${B_SRC:-../B}"
if [[ ! -f "$b/Recipe.cpp" && -z "${B_SRC:-}" ]]; then b="../联调依赖/src/B"; fi
if [[ ! -f "$b/Recipe.cpp" ]]; then
    echo "请设置 B_SRC 为 B 模块源码目录的绝对路径。" >&2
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
a="${A_SRC:-../A}"
if [[ -f "$a/KitchenSession.cpp" ]]; then
    flags+=(-I "$a" -DRESTAURANT_ENABLE_PLAYABLE)
    "$cxx" "${flags[@]}" "$@" tests/KitchenPlayTest.cpp KitchenPlay.cpp \
        GameSession.cpp OrderManager.cpp RestaurantBoard.cpp \
        "$a"/{CollisionManager,CookingSlot,ItemManager,KitchenSession,Player}.cpp \
        "$b"/{Ingredient,Recipe,Plate,Workstation,CookingStation,ChoppingStation,PlatingStation}.cpp \
        -o "$tmp/KitchenPlayTest"
    "$tmp/KitchenPlayTest"
elif [[ -n "${A_SRC:-}" ]]; then
    echo "A_SRC 中找不到 KitchenSession.cpp。" >&2
    exit 1
fi
if [[ -n "${COCOS_ROOT:-}" ]]; then
    "$cxx" "${flags[@]}" "$@" -isystem "$COCOS_ROOT" -isystem "$COCOS_ROOT/cocos" \
        -c cocos/RestaurantLayer.cpp -o "$tmp/RestaurantLayer.o"
    echo "Cocos2d-x layer compiled (object only)"
fi
