#include <QtTest/QtTest>
#include <set>
#include "GridLayers.h"

// Phase 3.2a: layer propagation, pinned to what VTKView did before the extraction.
// Grid 3 x 2 x 2: cell id = i + 3j + 6k (12 cells), node id = i + 4j + 12k (36 nodes).
using namespace GridLayers;

namespace {
const Dims dims{3, 2, 2};

std::set<long> cells(const std::unordered_set<long>& picked, ViewDirection view) {
  const auto result = propagateCells(picked, view, dims);
  return {result.begin(), result.end()};
}
std::set<long long> nodes(const std::unordered_set<long long>& picked, ViewDirection view) {
  const auto result = propagateNodes(picked, view, dims);
  return {result.begin(), result.end()};
}
using Cells = std::set<long>;
using Nodes = std::set<long long>;
}  // namespace

class TstGridLayers : public QObject {
  Q_OBJECT

private slots:
  void lookPutsTheCameraOnTheNamedSide() {
    const auto top = lookFor(ViewDirection::Top);
    QCOMPARE(top.offset[2], 1.0);   // above the model, looking down
    QCOMPARE(top.up[1], 1.0);
    const auto left = lookFor(ViewDirection::Left);
    QCOMPARE(left.offset[0], -1.0);  // on the -x side
    QCOMPARE(left.up[2], 1.0);
    const auto bottom = lookFor(ViewDirection::Bottom);
    QCOMPARE(bottom.offset[2], -1.0);
    QCOMPARE(bottom.up[1], -1.0);
  }
  void clampRangeKeepsBothEndsInsideTheLayers() {
    const auto zeros = clampRange(0, 0, 5);  // a saved 0-0 must not blank the view
    QCOMPARE(zeros.min, 1);
    QCOMPARE(zeros.max, 1);
    const auto wide = clampRange(-3, 99, 5);
    QCOMPARE(wide.min, 1);
    QCOMPARE(wide.max, 5);
    const auto swapped = clampRange(4, 2, 5);
    QCOMPARE(swapped.min, 2);
    QCOMPARE(swapped.max, 2);
    const auto none = clampRange(3, 3, 0);
    QCOMPARE(none.min, 1);
    QCOMPARE(none.max, 1);
    const auto fine = clampRange(2, 4, 5);
    QCOMPARE(fine.min, 2);
    QCOMPARE(fine.max, 4);
  }
  void rangeAfterEditKeepsTheUsersRange() {
    const auto same = rangeAfterEdit(2, 2, false, 4);  // spacing edit: layer 2 stays layer 2
    QCOMPARE(same.min, 2);
    QCOMPARE(same.max, 2);
    const auto full = rangeAfterEdit(1, 4, true, 8);  // full range follows a refinement
    QCOMPARE(full.min, 1);
    QCOMPARE(full.max, 8);
    const auto clamped = rangeAfterEdit(3, 4, false, 2); // partial range clamped when layers shrink
    QCOMPARE(clamped.min, 2);
    QCOMPARE(clamped.max, 2);
  }
  void undoRedoOfARefinementKeepsAPartialRange() {
    // 2 layers refined to 5, user shows 1-3 (partial). Undo clamps to 1-2; redo must not read that as "all".
    auto range = rangeAfterEdit(1, 3, false, 2);
    QCOMPARE(range.max, 2);
    range = rangeAfterEdit(range.min, range.max, false, 5);
    QCOMPARE(range.min, 1);
    QCOMPARE(range.max, 2);
  }
  void aFullRangeStaysFullThroughUndoAndRedo() {
    auto range = rangeAfterEdit(1, 5, true, 2);
    QCOMPARE(range.max, 2);
    range = rangeAfterEdit(range.min, range.max, true, 5);
    QCOMPARE(range.max, 5);
  }
  void cellLayerIsOneBasedAlongTheAxis() {
    // Cell 7 is i=1, j=0, k=1.
    QCOMPARE(cellLayer(7, Axis::X, dims), 2);
    QCOMPARE(cellLayer(7, Axis::Y, dims), 1);
    QCOMPARE(cellLayer(7, Axis::Z, dims), 2);
  }
  void nodeLayerIsOneBasedWithOneMoreNodeThanCellsAlongEachAxis() {
    // 2x3x2 cells: node strides are 3 and 4. Node 17 is i=2, j=1, k=1.
    const Dims small{2, 3, 2};
    QCOMPARE(nodeLayer(17, Axis::X, small), 3);
    QCOMPARE(nodeLayer(17, Axis::Y, small), 2);
    QCOMPARE(nodeLayer(17, Axis::Z, small), 2);
    for (const auto axis : {Axis::X, Axis::Y, Axis::Z}) QCOMPARE(nodeLayer(0, axis, {0, 0, 0}), 0);
  }
  void cellLayerHasNoLayerWithoutAGrid() {
    for (const auto axis : {Axis::X, Axis::Y, Axis::Z}) {
      QCOMPARE(cellLayer(0, axis, {0, 0, 0}), 0);
    }
  }
  void viewDirectionPicksAxisAndSense() {
    struct Row { ViewDirection view; Axis axis; int max; bool increasing; };
    const Row rows[] = {
        {ViewDirection::Top, Axis::Z, 2, false},   {ViewDirection::Bottom, Axis::Z, 2, true},
        {ViewDirection::Front, Axis::Y, 2, true},  {ViewDirection::Back, Axis::Y, 2, false},
        {ViewDirection::Left, Axis::X, 3, true},   {ViewDirection::Right, Axis::X, 3, false},
    };
    for (const auto& row : rows) {
      const auto p = forView(row.view, dims);
      QCOMPARE(p.axis, row.axis);
      QCOMPARE(p.maxCellLayers, row.max);
      QCOMPARE(p.increasing, row.increasing);
    }
  }

  void cellsPropagateAwayFromViewer() {
    // Cell 7 is i=1, j=0, k=1.
    QCOMPARE(cells({7}, ViewDirection::Top), (Cells{1, 7}));     // down to the bottom
    QCOMPARE(cells({1}, ViewDirection::Bottom), (Cells{1, 7}));  // up to the top
    QCOMPARE(cells({7}, ViewDirection::Bottom), (Cells{7}));
    QCOMPARE(cells({2}, ViewDirection::Front), (Cells{2, 5}));   // i=2, j=0: through j
    QCOMPARE(cells({11}, ViewDirection::Back), (Cells{8, 11}));  // i=2, j=1, k=1
    QCOMPARE(cells({7}, ViewDirection::Left), (Cells{7, 8}));    // through i, upward
    QCOMPARE(cells({7}, ViewDirection::Right), (Cells{6, 7}));   // through i, downward
  }

  void nodesPropagateOverOneMoreLayerThanCells() {
    // Node 29 is i=1, j=1, k=2: the top node layer, so Top reaches all three.
    QCOMPARE(nodes({29}, ViewDirection::Top), (Nodes{5, 17, 29}));
    QCOMPARE(nodes({17}, ViewDirection::Bottom), (Nodes{17, 29}));
    QCOMPARE(nodes({6}, ViewDirection::Front), (Nodes{6, 10}));  // i=2, j=1
    QCOMPARE(nodes({18}, ViewDirection::Back), (Nodes{14, 18})); // i=2, j=1, k=1
    QCOMPARE(nodes({13}, ViewDirection::Left), (Nodes{13, 14, 15}));
    QCOMPARE(nodes({13}, ViewDirection::Right), (Nodes{12, 13}));
  }

  void severalPicksAreMerged() {
    QCOMPARE(nodes({5, 6}, ViewDirection::Bottom), (Nodes{5, 6, 17, 18, 29, 30}));
    QCOMPARE(cells({1, 2}, ViewDirection::Bottom), (Cells{1, 2, 7, 8}));
  }

  void nothingPickedPropagatesNothing() {
    QVERIFY(propagateCells({}, ViewDirection::Top, dims).empty());
    QVERIFY(propagateNodes({}, ViewDirection::Top, dims).empty());
  }
};

QTEST_MAIN(TstGridLayers)
#include "tst_grid_layers.moc"
