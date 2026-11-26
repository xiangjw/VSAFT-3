#pragma once

#include <unordered_set>
#include <vector>

/**
 * @brief What the user has picked in node mode, and the polygon being drawn.
 *
 * Plain C++: no VTK, no widgets. The view projects things to screen pixels and
 * asks `contains`; this module decides. Picked cells stay in SelectionManager
 * until the renderers are extracted (ADR 002).
 */
class SelectionController {
public:
  struct Point {
    int x, y;
  };

  // ----- picked nodes (volume grid node ids) -----
  /** Adds the node if absent, removes it if present. Returns true if it is now selected. */
  bool toggleNode(long long id);
  void addNode(long long id) { nodes_.insert(id); }
  void clearNodes() { nodes_.clear(); }
  const std::unordered_set<long long>& nodes() const { return nodes_; }

  // ----- polygon, in display pixels -----
  void addPoint(int x, int y) { polygon_.push_back({x, y}); }
  void removeLastPoint();
  void clearPolygon() { polygon_.clear(); }
  const std::vector<Point>& polygon() const { return polygon_; }
  /** True once the first point is placed, until the polygon is cleared or emptied. */
  bool drawing() const { return !polygon_.empty(); }

  /** True when (x, y) is within 10 px (exclusive) of the first point and the polygon has 3+ points. */
  bool closesPolygon(int x, int y) const;
  /** Even-odd ray cast. False for fewer than 3 points. Bottom and left edges count as inside, top and right as outside. */
  bool contains(int x, int y) const;

private:
  std::unordered_set<long long> nodes_;
  std::vector<Point> polygon_;
};
