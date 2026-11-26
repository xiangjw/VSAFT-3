#include "SelectionController.h"

bool SelectionController::toggleNode(const long long id) {
  if (nodes_.erase(id) > 0) return false;
  nodes_.insert(id);
  return true;
}

void SelectionController::removeLastPoint() {
  if (!polygon_.empty()) polygon_.pop_back();
}

bool SelectionController::closesPolygon(const int x, const int y) const {
  if (polygon_.size() < 3) return false;

  constexpr int snapDistance = 10;  // pixels
  const int dx = x - polygon_[0].x;
  const int dy = y - polygon_[0].y;
  return dx * dx + dy * dy < snapDistance * snapDistance;
}

bool SelectionController::contains(const int x, const int y) const {
  if (polygon_.size() < 3) return false;

  int intersections = 0;
  const int n = static_cast<int>(polygon_.size());
  for (int i = 0; i < n; ++i) {
    const int j = (i + 1) % n;
    const int x1 = polygon_[i].x, y1 = polygon_[i].y;
    const int x2 = polygon_[j].x, y2 = polygon_[j].y;
    // Integer division on purpose: this is the arithmetic the view used.
    if (((y1 <= y && y < y2) || (y2 <= y && y < y1)) && x < (x2 - x1) * (y - y1) / (y2 - y1) + x1) {
      ++intersections;
    }
  }
  return intersections % 2 == 1;
}
