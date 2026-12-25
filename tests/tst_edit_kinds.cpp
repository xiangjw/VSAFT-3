// Every ProjectManager edit is either undoable (pushes one undo command) or history-clearing (empties the undo
// stack, GLOSSARY: History-clearing edit). Nothing in the types enforces the split, so this table does: a row that
// lands on the wrong side fails by its name. Add a row for every new edit method (ProjectManager.h).
// Grid replacement is covered in tst_history_clearing_edit.
#include <QtTest/QtTest>
#include <QFile>
#include <QTemporaryDir>
#include <QUndoStack>
#include <functional>
#include "BoundaryConditionData.h"
#include "HardData.h"
#include "MaterialData.h"
#include "ProjectManager.h"
#include "Stress.h"
#include "StressData.h"
#include "WellData.h"
#include "WellDefinition.h"

namespace {
enum class Kind { Undoable, HistoryClearing };

struct Ids {
  int material = 0, bc = 0, well = 0, firstStress = 0, secondStress = 0;
  QString wellsCsv;
};

struct Edit {
  const char* name;
  Kind kind;
  std::function<bool(Module::ProjectManager&, const Ids&)> run;
};

Model::BoundaryCondition head(const char* name) { return Model::BoundaryCondition(name, Model::BCType::Head); }

Model::HardDataPoint hardPoint(const double porosity) {
  Model::HardDataPoint point;
  point.porosity = porosity;
  return point;
}

// One row per public edit method that changes the Project.
const std::vector<Edit>& edits() {
  static const std::vector<Edit> table = {
      {"assignMaterialToCells", Kind::Undoable,
       [](auto& pm, const Ids& id) { return pm.assignMaterialToCells({0, 1}, id.material); }},
      {"addMaterial", Kind::Undoable,
       [](auto& pm, const Ids&) { return pm.addMaterial(Model::MaterialDefinition(0, "New")) > 0; }},
      {"updateMaterial", Kind::Undoable,
       [](auto& pm, const Ids& id) { return pm.updateMaterial(id.material, Model::MaterialDefinition(id.material, "Renamed")); }},
      {"removeMaterial", Kind::Undoable, [](auto& pm, const Ids& id) { return pm.removeMaterial(id.material); }},
      {"addBC", Kind::Undoable, [](auto& pm, const Ids&) { return pm.addBC(head("new")) > 0; }},
      {"updateBC", Kind::Undoable, [](auto& pm, const Ids& id) { return pm.updateBC(id.bc, head("renamed")); }},
      {"removeBC", Kind::Undoable, [](auto& pm, const Ids& id) { return pm.removeBC(id.bc); }},
      {"assignBCToNodes", Kind::Undoable,
       [](auto& pm, const Ids& id) { return pm.assignBCToNodes(id.bc, {1}) == Module::BCEditResult::Changed; }},
      {"setUniformInitialHead", Kind::Undoable, [](auto& pm, const Ids&) { return pm.setUniformInitialHead(5.0); }},
      {"addWell", Kind::Undoable, [](auto& pm, const Ids&) { return pm.addWell(Model::WellDefinition()) > 0; }},
      {"updateWell", Kind::Undoable,
       [](auto& pm, const Ids& id) {
         Model::WellDefinition moved;
         moved.setX(9.0);
         return pm.updateWell(id.well, moved);
       }},
      {"updateStress", Kind::Undoable,
       [](auto& pm, const Ids& id) {
         Model::Stress renamed = *pm.stressData().getStress(id.secondStress);
         renamed.name = "Renamed";
         return pm.updateStress(id.secondStress, renamed);
       }},
      {"moveStress", Kind::Undoable, [](auto& pm, const Ids& id) { return pm.moveStress(id.secondStress, 0); }},
      {"addHardDataPoint", Kind::Undoable, [](auto& pm, const Ids&) { return pm.addHardDataPoint(hardPoint(0.5)) >= 0; }},
      {"updateHardDataPoint", Kind::Undoable, [](auto& pm, const Ids&) { return pm.updateHardDataPoint(0, hardPoint(0.4)); }},
      {"removeHardDataPoint", Kind::Undoable, [](auto& pm, const Ids&) { return pm.removeHardDataPoint(0); }},

      {"addStress", Kind::HistoryClearing, [](auto& pm, const Ids&) { return pm.addStress(Model::Stress()) > 0; }},
      {"duplicateStress", Kind::HistoryClearing,
       [](auto& pm, const Ids& id) { return pm.duplicateStress(id.firstStress) > 0; }},
      {"removeStress", Kind::HistoryClearing, [](auto& pm, const Ids& id) { return pm.removeStress(id.secondStress); }},
      {"removeWell", Kind::HistoryClearing, [](auto& pm, const Ids& id) { return pm.removeWell(id.well); }},
      {"importWellsFromCSV", Kind::HistoryClearing,
       [](auto& pm, const Ids& id) {
         std::string error;
         return pm.importWellsFromCSV(id.wellsCsv.toStdString(), error);
       }},
  };
  return table;
}
} // namespace

class TstEditKinds : public QObject {
  Q_OBJECT

private slots:
  void edit_data() {
    QTest::addColumn<int>("row");
    for (size_t i = 0; i < edits().size(); ++i) QTest::newRow(edits()[i].name) << int(i);
  }

  void edit() {
    QFETCH(int, row);
    const Edit& edit = edits()[size_t(row)];
    auto& pm = Module::ProjectManager::instance();

    QTemporaryDir dir;
    Ids id;
    id.wellsCsv = dir.filePath("wells.csv");
    QFile csv(id.wellsCsv);
    const QByteArray text = "Name,X,Y,Z\nA,1,2,3\n";
    QVERIFY(csv.open(QIODevice::WriteOnly) && csv.write(text) == text.size());
    csv.close();

    pm.newProject();
    QVERIFY(pm.createNewGrid(4, 1, 1, 1.0, 1.0, 1.0));
    id.material = pm.addMaterial(Model::MaterialDefinition(0, "Sand"));
    id.bc = pm.addBC(head("h"));
    id.well = pm.addWell(Model::WellDefinition());
    id.firstStress = pm.stressData().getAllStresses().front().id;
    id.secondStress = pm.addStress(Model::Stress());
    QVERIFY(pm.addHardDataPoint(hardPoint(0.3)) >= 0);
    pm.stressData().setCurrentStress(id.firstStress);
    QVERIFY(pm.setUniformInitialHead(1.0)); // history for a clearing edit to drop
    pm.markClean();
    const int before = pm.undoStack()->count();
    QVERIFY(before > 0);

    QVERIFY2(edit.run(pm, id), edit.name);
    if (edit.kind == Kind::Undoable) QCOMPARE(pm.undoStack()->count(), before + 1);
    else QCOMPARE(pm.undoStack()->count(), 0);
    QVERIFY(pm.isDirty());
  }
};

QTEST_GUILESS_MAIN(TstEditKinds)
#include "tst_edit_kinds.moc"
