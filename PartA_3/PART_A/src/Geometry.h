#pragma once

namespace kitchen {
// 同一种二维量可表示位置、输入方向或位移。
struct Vec {
  float x = 0, y = 0;
  Vec() = default;
  Vec(float a, float b) : x(a), y(b) {}
};
// 以左下角和宽高表示与坐标轴平行的矩形。
struct Rect {
  float x, y, w, h;
};

} // namespace kitchen
