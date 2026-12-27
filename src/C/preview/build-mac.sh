#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
a="${A_SRC:-../../PartA_2/PART_A/src}"
b="${B_SRC:-../B}"
if [[ ! -f "$b/Recipe.cpp" && -z "${B_SRC:-}" ]]; then b="../联调依赖/src/B"; fi
baker="${BAKER_SHEET:-$HOME/Downloads/PixelTownsfolk/sheets/Baker.png}"
out="${APP_PATH:-../限时餐厅可玩版.app}"
if [[ ! -f "$a/KitchenSession.cpp" || ! -f "$b/Recipe.cpp" ]]; then
    echo "请用 A_SRC 和 B_SRC 指定 A 和 B 源码目录。" >&2
    exit 1
fi
if ! sips -g format -g pixelWidth -g pixelHeight "$baker" | awk '
    $1 == "format:" { format = $2 }
    $1 == "pixelWidth:" { width = $2 }
    $1 == "pixelHeight:" { height = $2 }
    END { exit !(format == "png" && width == 192 && height == 128) }
'; then
    echo "BAKER_SHEET 请指定作者原包的 192×128 PNG。" >&2
    exit 1
fi
# Sign in a temporary directory before Finder adds Desktop metadata.
stage="$(mktemp -d "${TMPDIR:-/tmp}/restaurant-build.XXXXXXXX")"
trap 'rm -rf -- "${stage:?}"' EXIT
app="$stage/RestaurantPreview.app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
clang++ -std=c++11 -O2 -fobjc-arc -Wno-invalid-utf8 -I . -I "$a" -I "$b" \
    preview/MacPreview.mm GameSession.cpp OrderManager.cpp RestaurantBoard.cpp KitchenPlay.cpp \
    "$a"/{CollisionManager,CookingSlot,ItemManager,KitchenSession,Player}.cpp \
    "$b"/{Ingredient,Plate,Recipe,Workstation,ChoppingStation,CookingStation,PlatingStation}.cpp -framework Cocoa \
    -o "$app/Contents/MacOS/RestaurantPreview"
mkdir -p "$app/Contents/Resources/characters"
cp -X "$baker" "$app/Contents/Resources/characters/baker.png"
cat > "$app/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>RestaurantPreview</string>
<key>CFBundleIdentifier</key><string>local.restaurant.partc.playable</string>
<key>CFBundleName</key><string>限时餐厅可玩版</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleVersion</key><string>1</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
plutil -lint "$app/Contents/Info.plist"
codesign --force --sign - "$app"
codesign --verify --strict "$app"
ditto "$app" "$out"
codesign --verify "$out"
echo "已生成 $out"
