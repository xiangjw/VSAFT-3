#include <QtTest/QtTest>
#include "ProjectManager.h"
#include "SelectionEdit.h"
#include "Types.h"
#include "MaterialDefinition.h"

using SelectionEdit::Outcome;

// Boundary test that treats every node as boundary, or none when the test says so.
static const auto everyNode = [](long long) { return true; };
static const auto noNode = [](long long) { return false; };

class TstSelectionEdit : public QObject {
  Q_OBJECT

  static int freshBC(Module::ProjectManager& pm) {
    return pm.addBC(Model::BoundaryCondition("h", Model::BCType::Head));
  }
  static void setup(Module::ProjectManager& pm) {
    pm.newProject();
    QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
  }

private slots:
  void assignOnBoundaryChangesNodes() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const int bc = freshBC(pm);
    const auto r = SelectionEdit::editBoundaryCondition(pm, {1, 2}, bc, false, ViewDirection::Front,
                                                        {2, 2, 2}, everyNode);
    QCOMPARE(r.outcome, Outcome::Changed);
    QCOMPARE(r.count, 2);
    QVERIFY(r.clearsPicks());
  }

  void assignWithoutBoundaryNodesKeepsPicks() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const int bc = freshBC(pm);
    const auto r = SelectionEdit::editBoundaryCondition(pm, {1}, bc, false, ViewDirection::Front,
                                                        {2, 2, 2}, noNode);
    QCOMPARE(r.outcome, Outcome::NoBoundaryNodes);
    QVERIFY(!r.clearsPicks());
  }

  void removeIgnoresBoundaryTest() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const int bc = freshBC(pm);
    QVERIFY(SelectionEdit::editBoundaryCondition(pm, {1}, bc, false, ViewDirection::Front, {2, 2, 2},
                                                 everyNode).count == 1);
    const auto r = SelectionEdit::editBoundaryCondition(pm, {1}, -1, false, ViewDirection::Front,
                                                        {2, 2, 2}, noNode);
    QCOMPARE(r.outcome, Outcome::Changed);
    QCOMPARE(r.count, 1);
  }

  void repeatedAssignIsUnchangedAndClearsPicks() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const int bc = freshBC(pm);
    SelectionEdit::editBoundaryCondition(pm, {1}, bc, false, ViewDirection::Front, {2, 2, 2}, everyNode);
    const auto r = SelectionEdit::editBoundaryCondition(pm, {1}, bc, false, ViewDirection::Front,
                                                        {2, 2, 2}, everyNode);
    QCOMPARE(r.outcome, Outcome::Unchanged);
    QCOMPARE(r.count, 0);
    QVERIFY(r.clearsPicks());
  }

  void emptyPicksReportNothingPicked() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const int bc = freshBC(pm);
    const auto r = SelectionEdit::editBoundaryCondition(pm, {}, bc, false, ViewDirection::Front,
                                                        {2, 2, 2}, everyNode);
    QCOMPARE(r.outcome, Outcome::NothingPicked);
  }

  void unknownBCIsRejectedAndKeepsPicks() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const auto r = SelectionEdit::editBoundaryCondition(pm, {1}, 999, false, ViewDirection::Front,
                                                        {2, 2, 2}, everyNode);
    QCOMPARE(r.outcome, Outcome::Rejected);
    QVERIFY(!r.clearsPicks());
  }

  static int freshMaterial(Module::ProjectManager& pm) {
    return pm.addMaterial(Model::MaterialDefinition(0, "Other"));
  }

  void materialAssignChangesCellsAndClearsPicks() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const int m = freshMaterial(pm);
    const auto r = SelectionEdit::assignMaterial(pm, {0}, m, false, ViewDirection::Front, {2, 2, 2});
    QCOMPARE(r.outcome, Outcome::Changed);
    QCOMPARE(r.count, 1);
    QVERIFY(r.clearsPicks());
    QCOMPARE(pm.materialData().getAllCellAssignments().at(0), m);
  }

  void materialAssignAllLayersPropagatesThroughTheView() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const int m = freshMaterial(pm);
    const auto r = SelectionEdit::assignMaterial(pm, {0}, m, true, ViewDirection::Front, {2, 2, 2});
    QCOMPARE(r.outcome, Outcome::Changed);
    QCOMPARE(r.count, 2);
  }

  void materialAssignWithEmptyPicksReportsNothingPicked() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const auto r = SelectionEdit::assignMaterial(pm, {}, freshMaterial(pm), false, ViewDirection::Front,
                                                 {2, 2, 2});
    QCOMPARE(r.outcome, Outcome::NothingPicked);
    QVERIFY(!r.clearsPicks());
  }

  void materialRepeatedAssignIsUnchangedAndClearsPicks() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const int m = freshMaterial(pm);
    SelectionEdit::assignMaterial(pm, {0}, m, false, ViewDirection::Front, {2, 2, 2});
    const auto r = SelectionEdit::assignMaterial(pm, {0}, m, false, ViewDirection::Front, {2, 2, 2});
    QCOMPARE(r.outcome, Outcome::Unchanged);
    QCOMPARE(r.count, 0);
    QVERIFY(r.clearsPicks());
  }

  void unknownMaterialIsRejectedAndKeepsPicks() {
    auto& pm = Module::ProjectManager::instance();
    setup(pm);
    const auto r = SelectionEdit::assignMaterial(pm, {0}, 9999, false, ViewDirection::Front, {2, 2, 2});
    QCOMPARE(r.outcome, Outcome::Rejected);
    QVERIFY(!r.clearsPicks());
  }
};

QTEST_GUILESS_MAIN(TstSelectionEdit)
#include "tst_selection_edit.moc"
