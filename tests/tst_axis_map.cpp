#include <QtTest/QtTest>
#include "AxisMap.h"
#include "NodeHistory.h"

using Module::AxisMap;
using Module::NodeMap;
using Ints = std::vector<int>;
using Levels = std::vector<unsigned char>;
using Coords = std::vector<double>;

// X splits 1 -> 2 cells, Y and Z stay: old nodes 0..7 (2 x 2 x 2); old node 1 becomes new node 2 (3 x 2 x 2).
static void splitX(AxisMap (&axes)[3]) {
  axes[0] = Module::makeAxisMap({1}, {2});
  axes[1] = Module::makeAxisMap({1}, {1});
  axes[2] = Module::makeAxisMap({1}, {1});
}

static Model::State headOf(double head) {
  Model::State state;
  state.setHead(head);
  return state;
}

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

  void nodeHistoryCarriesEntriesWithTheirNodes() {
    AxisMap axes[3];
    splitX(axes);
    Module::NodeSnapshot leaving;
    leaving.bc[7][1] = 5;
    leaving.overrides[1] = headOf(44.0);
    const auto result = Module::transferNodeHistory(leaving, {}, axes);
    QCOMPARE(result.carried.bc.at(7).size(), size_t(1));
    QCOMPARE(result.carried.bc.at(7).at(2), 5);
    QCOMPARE(result.carried.overrides.size(), size_t(1));
    QCOMPARE(result.carried.overrides.at(2).head().value(), 44.0);
    QVERIFY(result.dropped.bc.empty());
    QVERIFY(result.dropped.overrides.empty());
  }

  void nodeHistoryDropsEntriesWithoutACounterpart() {
    // Coarsening back: the old grid has 3 x 2 x 2 nodes; old node 1 has no counterpart, old node 2 becomes node 1.
    const AxisMap axes[3] = {Module::reverseNodeMap(Module::makeAxisMap({1}, {2})),
                             Module::reverseNodeMap(Module::makeAxisMap({1}, {1})),
                             Module::reverseNodeMap(Module::makeAxisMap({1}, {1}))};
    Module::NodeSnapshot leaving;
    leaving.bc[7][1] = 5;
    leaving.bc[7][2] = 6;
    leaving.overrides[1] = headOf(10.0);
    const auto result = Module::transferNodeHistory(leaving, {}, axes);
    QCOMPARE(result.carried.bc.at(7).size(), size_t(1));
    QCOMPARE(result.carried.bc.at(7).at(1), 6);
    QVERIFY(result.carried.overrides.empty());
    QCOMPARE(result.dropped.bc.at(7).size(), size_t(1));
    QCOMPARE(result.dropped.bc.at(7).at(1), 5); // keeps its old id
    QCOMPARE(result.dropped.overrides.at(1).head().value(), 10.0);
  }

  void nodeHistoryRestoresEntriesOnlyWhereTheNodeHasNoMatch() {
    AxisMap axes[3];
    splitX(axes);
    Module::NodeSnapshot leaving;
    leaving.bc[7][1] = 5; // moves to node 2
    Module::NodeSnapshot restore; // in the new numbering
    restore.bc[7][1] = 9;         // new node 1 is the midpoint: no old counterpart, comes back
    restore.bc[7][2] = 4;         // new node 2 is old node 1: `leaving` already decides it
    restore.overrides[1] = headOf(3.0);
    const auto result = Module::transferNodeHistory(leaving, restore, axes);
    QCOMPARE(result.carried.bc.at(7).size(), size_t(2));
    QCOMPARE(result.carried.bc.at(7).at(1), 9);
    QCOMPARE(result.carried.bc.at(7).at(2), 5);
    QCOMPARE(result.carried.overrides.at(1).head().value(), 3.0);
    QVERIFY(result.dropped.bc.empty());
  }

  void nodeHistoryRestoreThatMapsBackDoesNotOverrideTheLeavingEntries() {
    // Every restore entry sits on a node that has a counterpart, so none of them comes back.
    AxisMap axes[3];
    splitX(axes);
    Module::NodeSnapshot leaving;
    leaving.bc[7][1] = 5;
    leaving.overrides[1] = headOf(44.0);
    Module::NodeSnapshot restore;
    restore.bc[7][2] = 4;
    restore.overrides[2] = headOf(3.0);
    const auto result = Module::transferNodeHistory(leaving, restore, axes);
    QCOMPARE(result.carried.bc.at(7).size(), size_t(1));
    QCOMPARE(result.carried.bc.at(7).at(2), 5);
    QCOMPARE(result.carried.overrides.size(), size_t(1));
    QCOMPARE(result.carried.overrides.at(2).head().value(), 44.0);
    QVERIFY(result.dropped.bc.empty());
    QVERIFY(result.dropped.overrides.empty());
  }
};

QTEST_APPLESS_MAIN(TstAxisMap)
#include "tst_axis_map.moc"
