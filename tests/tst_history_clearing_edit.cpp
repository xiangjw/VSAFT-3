// History-clearing edits (GLOSSARY): addStress, removeStress, removeWell, well import and grid
// replacement drop the undo history and leave the Project Dirty, without ever publishing a false clean.
#include <QtTest/QtTest>
#include <QTemporaryDir>
#include "WellData.h"
#include "GridAxisEdit.h"
#include "ProjectManager.h"
#include "Stress.h"
#include "WellDefinition.h"

class TstHistoryClearingEdit : public QObject {
  Q_OBJECT
private:
  static void dirtyWithHistory(Module::ProjectManager& pm) {
    pm.newProject();
    QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));
    pm.markClean();
    QVERIFY(GridAxisEdit::setSpacing(pm, 'X', {1.0, 3.0})); // undoable and unsaved
    QVERIFY(pm.isDirty());
  }
  // Well "Old" in a stress, one undoable edit, clean state: what a failed import must not disturb.
  static int projectWithAssignedWell(Module::ProjectManager& pm) {
    dirtyWithHistory(pm);
    Model::WellDefinition well;
    well.setName("Old");
    const int wellId = pm.addWell(well);
    const int stressId = pm.addStress(Model::Stress());
    pm.stressData().getStress(stressId)->wellAssignments[wellId] = Model::WellStressAssignment();
    GridAxisEdit::setSpacing(pm, 'X', {1.0, 4.0}); // undoable edit after the structural ones
    pm.markClean();
    return stressId;
  }
  static QString writeCsv(QTemporaryDir& dir, const QByteArray& text) {
    const QString path = dir.filePath("wells.csv");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(text) != text.size()) return {};
    return path;
  }
  static void verifyImportChangesNothing(const QByteArray& csv) {
    auto& pm = Module::ProjectManager::instance();
    const int stressId = projectWithAssignedWell(pm);
    QTemporaryDir dir;
    const auto path = writeCsv(dir, csv);
    QVERIFY(!path.isEmpty());
    QSignalSpy spy(&pm.wellData(), &Model::WellData::wellsChanged);
    std::string error;
    QVERIFY(!pm.importWellsFromCSV(path.toStdString(), error));
    QVERIFY(!error.empty());
    QCOMPARE(spy.count(), 0);
    QCOMPARE(pm.wellData().wellCount(), 1);
    QCOMPARE(pm.wellData().getAllWells().front().name(), std::string("Old"));
    QCOMPARE(pm.stressData().getStress(stressId)->wellAssignments.size(), size_t(1));
    QVERIFY(pm.undoStack()->count() > 0);
    QVERIFY(!pm.isDirty());
    QCOMPARE(pm.addWell(Model::WellDefinition()), 2); // ids unchanged
    QCOMPARE(spy.count(), 1);                          // signals were not left blocked
  }

private slots:
  void removeWell_clearsHistoryAndStaysDirty() {
    auto& pm = Module::ProjectManager::instance();
    dirtyWithHistory(pm);
    const int wellId = pm.addWell(Model::WellDefinition());
    QSignalSpy spy(&pm, &Module::ProjectManager::dirtyChanged);
    QVERIFY(pm.removeWell(wellId));
    QCOMPARE(pm.undoStack()->count(), 0);
    QVERIFY(pm.isDirty());
    for (const auto& args : spy) QVERIFY(args.at(0).toBool()); // never a false clean in between
  }
  void removeWell_fromCleanProjectBecomesDirty() {
    auto& pm = Module::ProjectManager::instance();
    dirtyWithHistory(pm);
    const int wellId = pm.addWell(Model::WellDefinition());
    pm.markClean();
    QVERIFY(pm.removeWell(wellId));
    QVERIFY(pm.isDirty());
    QCOMPARE(pm.undoStack()->count(), 0);
  }
  void importWells_badRowChangesNothingAndKeepsSignals() {
    verifyImportChangesNothing("Name,X,Y,Z\nA,1,2,3\nB,x,2,3\n");
  }
  void importWells_headerOnlyFileChangesNothing() {
    verifyImportChangesNothing("Name,X,Y,Z\n");
  }
  void importWells_shortRowChangesNothing() {
    verifyImportChangesNothing("Name,X,Y,Z\nA,1,2,3\nB,4,5\n");
  }
  void importWells_trailingJunkInNumberChangesNothing() {
    verifyImportChangesNothing("Name,X,Y,Z\nA,1.5abc,2,3\n");
  }
  void importWells_fileWithoutHeaderKeepsItsFirstRow() {
    auto& pm = Module::ProjectManager::instance();
    projectWithAssignedWell(pm);
    QTemporaryDir dir;
    const auto path = writeCsv(dir, "A,1,2,3\nB,4,5,6\n");
    QVERIFY(!path.isEmpty());
    std::string error;
    QVERIFY2(pm.importWellsFromCSV(path.toStdString(), error), error.c_str());
    QCOMPARE(pm.wellData().wellCount(), 2);
    QCOMPARE(pm.wellData().getAllWells().front().name(), std::string("A"));
  }
  void importWells_headerWithBomIsRecognised() {
    auto& pm = Module::ProjectManager::instance();
    projectWithAssignedWell(pm);
    QTemporaryDir dir;
    const auto path = writeCsv(dir, "\xEF\xBB\xBFName,X,Y,Z\nA,1,2,3\n");
    QVERIFY(!path.isEmpty());
    std::string error;
    QVERIFY2(pm.importWellsFromCSV(path.toStdString(), error), error.c_str());
    QCOMPARE(pm.wellData().wellCount(), 1);
    QCOMPARE(pm.wellData().getAllWells().front().name(), std::string("A"));
  }
  void importWells_goodFileReplacesWellsAndClearsAssignmentsAndHistory() {
    auto& pm = Module::ProjectManager::instance();
    const int stressId = projectWithAssignedWell(pm);
    QTemporaryDir dir;
    const auto path = writeCsv(dir, "Name,X,Y,Z\nA,1,2,3\nB,4,5,6\n");
    QVERIFY(!path.isEmpty());
    QSignalSpy wells(&pm.wellData(), &Model::WellData::wellsChanged);
    QSignalSpy stresses(&pm.stressData(), &Model::StressData::stressesChanged); // stress table counts
    std::string error;
    QVERIFY(pm.importWellsFromCSV(path.toStdString(), error));
    QCOMPARE(pm.wellData().wellCount(), 2);
    QCOMPARE(pm.wellData().getAllWells().front().id(), 1);
    QVERIFY(pm.stressData().getStress(stressId)->wellAssignments.empty());
    QCOMPARE(pm.undoStack()->count(), 0);
    QVERIFY(pm.isDirty());
    QCOMPARE(wells.count(), 1);
    QCOMPARE(stresses.count(), 1);
  }
  void addStress_fromCleanProjectBecomesDirty() {
    auto& pm = Module::ProjectManager::instance();
    dirtyWithHistory(pm);
    pm.markClean();
    QSignalSpy spy(&pm, &Module::ProjectManager::dirtyChanged);
    QVERIFY(pm.addStress(Model::Stress()) >= 0);
    QVERIFY(pm.isDirty());
    QCOMPARE(spy.count(), 1);
    QVERIFY(spy.first().at(0).toBool());
  }
};

QTEST_GUILESS_MAIN(TstHistoryClearingEdit)
#include "tst_history_clearing_edit.moc"
