#include <QtTest/QtTest>
#include "AxisMap.h"

using Module::AxisMap;
using Module::NodeMap;
using Ints = std::vector<int>;
using Levels = std::vector<unsigned char>;
using Coords = std::vector<double>;

class TstAxisMap : public QObject {
  Q_OBJECT
private slots:
  void layerCountsTreatsLevelZeroAsOneSubdivision() {
    QCOMPARE(Module::layerCounts(Levels{0, 3, 1}), (Ints{1, 3, 1}));
  }

  void axisMapPairsNodesOnlyWhereTheyCoincide() {
    const auto split = Module::makeAxisMap({1}, {3});
    QCOMPARE(split.cell, (Ints{0, 0, 0}));
    QCOMPARE(split.node, (Ints{0, -1, -1, 1}));
    QCOMPARE(split.oldCells, 1);
    QCOMPARE(split.newCells(), 3);

    const auto mixed = Module::makeAxisMap({2, 1}, {2, 3});
    QCOMPARE(mixed.cell, (Ints{0, 1, 2, 2, 2}));
    QCOMPARE(mixed.node, (Ints{0, 1, 2, -1, -1, 3}));
  }

  void coarseningKeepsTheSurvivingEndpoints() {
    const auto merged = Module::makeAxisMap({3}, {1});
    QCOMPARE(merged.cell, (Ints{0}));
    QCOMPARE(merged.node, (Ints{0, 3}));
  }

  void reverseMapSendsNewNodesBackToTheirOldIds() {
    const auto reverse = Module::reverseNodeMap(Module::makeAxisMap({1}, {3}));
    QCOMPARE(reverse.oldCells, 3);
    QCOMPARE(reverse.newCells(), 1);
    QCOMPARE(reverse.node, (Ints{0, 3}));
  }

  void refinementNodeMapFollowsCoordinatesWhenEndpointsStay() {
    // Node 1 sits at the old interior node's coordinate, not at the subdivision fraction.
    const auto map = Module::makeRefinementNodeMap({0, 1, 2}, {0, 1, 1.5, 1.75, 2}, Levels{2}, Levels{4});
    QCOMPARE(map.node, (Ints{0, 1, -1, -1, 2}));
  }

  void refinementNodeMapFallsBackToFractionsWhenEndpointsMove() {
    const auto map = Module::makeRefinementNodeMap({0, 1, 2}, {0.5, 1, 1.5, 1.75, 2.5}, Levels{2}, Levels{4});
    QCOMPARE(map.node, (Ints{0, -1, 1, -1, 2}));
  }

  void refinementNodeMapFollowsNodesThatCoincideAfterRounding() {
    // 1e16 has a spacing of 2, so two new nodes land on the same coordinate as old node 1.
    const double base = 1e16;
    const auto map = Module::makeRefinementNodeMap({base, base + 2, base + 4, base + 6},
                                                   {base, base + 2, base + 2, base + 4, base + 6}, Levels{3},
                                                   Levels{4});
    QCOMPARE(map.node, (Ints{0, 1, 1, 2, 3}));
  }

  void refinementNodeMapDecidesPerLayer() {
    // Layer 0 keeps its endpoints and pairs by coordinate; layer 1's end moved, so it pairs by fraction.
    const auto map =
        Module::makeRefinementNodeMap({0, 1, 2, 3, 4}, {0, 1, 2, 2.25, 2.5, 2.75, 4.5}, Levels{2, 2}, Levels{2, 4});
    QCOMPARE(map.node, (Ints{0, 1, 2, -1, 3, -1, 4}));
  }

  void refinementNodeMapIgnoresCoordinatesOfWrongSize() {
    const auto map = Module::makeRefinementNodeMap({0, 1}, {0, 1}, Levels{0}, Levels{3});
    QCOMPARE(map.node, (Ints{0, -1, -1, 1}));
  }

  void mappedCellsVisitTargetsXFastest() {
    const AxisMap axes[3] = {Module::makeAxisMap({1, 1}, {2, 1}), Module::makeAxisMap({1, 1}, {1, 2}),
                             Module::makeAxisMap({1}, {1})};
    std::vector<long> targets;
    std::vector<long> sources;
    Module::forEachMappedCell(axes, [&](const long target, const long source) {
      targets.push_back(target);
      sources.push_back(source);
    });
    QCOMPARE(targets, (std::vector<long>{0, 1, 2, 3, 4, 5, 6, 7, 8}));
    QCOMPARE(sources, (std::vector<long>{0, 0, 1, 2, 2, 3, 2, 2, 3}));
  }

  void nodeMapMovesNodeIdsThroughRefinement() {
    const AxisMap axes[3] = {Module::makeAxisMap({1}, {2}), Module::makeAxisMap({1}, {1}),
                             Module::makeAxisMap({1}, {1})};
    const NodeMap map(axes);
    QCOMPARE(map(0), 0L);
    QCOMPARE(map(1), 2L);
    QCOMPARE(map(3), 5L);
    QCOMPARE(map(7), 11L);
    QCOMPARE(map(8), -1L);
    QCOMPARE(map(-1), -1L);
  }

  void nodeMapDropsNodesWithoutACounterpart() {
    const AxisMap axes[3] = {Module::reverseNodeMap(Module::makeAxisMap({1}, {2})),
                             Module::reverseNodeMap(Module::makeAxisMap({1}, {1})),
                             Module::reverseNodeMap(Module::makeAxisMap({1}, {1}))};
    const NodeMap map(axes);
    QCOMPARE(map(1), -1L);
    QCOMPARE(map(2), 1L);
  }
};

QTEST_APPLESS_MAIN(TstAxisMap)
#include "tst_axis_map.moc"
