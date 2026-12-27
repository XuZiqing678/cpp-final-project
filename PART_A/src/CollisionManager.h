#pragma once
#include "Geometry.h"
#include <vector>

namespace kitchen {
// 用外接正方形检测角色，边缘刚好相接时允许站立。
class CollisionManager {
public:
  Rect bounds{0, 0, 960, 640};
  std::vector<Rect> walls;
  bool free(Vec p, float r) const;
  Vec move(Vec p, Vec delta, float r) const;
};

} // namespace kitchen
