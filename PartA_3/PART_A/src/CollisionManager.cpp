#include "CollisionManager.h"
#include <algorithm>
#include <cmath>

namespace kitchen {
bool CollisionManager::free(Vec p, float r) const {
  if (!std::isfinite(p.x) || !std::isfinite(p.y) || r <= 0)
    return false;
  if (p.x - r < bounds.x || p.y - r < bounds.y ||
      p.x + r > bounds.x + bounds.w || p.y + r > bounds.y + bounds.h)
    return false;
  // 只有横向和纵向投影都重叠时才算撞墙。
  for (const auto &w : walls)
    if (p.x + r > w.x && p.x - r < w.x + w.w && p.y + r > w.y &&
        p.y - r < w.y + w.h)
      return false;
  return true;
}

Vec CollisionManager::move(Vec p, Vec d, float r) const {
  if (!std::isfinite(d.x) || !std::isfinite(d.y))
    return p;
  // 按最大轴拆步，每轴每步最多移动 2 个单位，降低穿墙风险。
  int n =
      static_cast<int>(std::ceil(std::max(std::abs(d.x), std::abs(d.y)) / 2));
  n = std::max(1, n);
  for (int i = 0; i < n; ++i) {
    // 先试横移，再用更新后的横坐标试纵移，允许沿墙滑动。
    Vec q{p.x + d.x / n, p.y};
    if (free(q, r))
      p = q;
    q = {p.x, p.y + d.y / n};
    if (free(q, r))
      p = q;
  }
  return p;
}

} // namespace kitchen
