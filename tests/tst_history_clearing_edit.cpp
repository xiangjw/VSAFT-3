// History-clearing edits (GLOSSARY): addStress, removeStress, removeWell and grid replacement
// drop the undo history and leave the Project Dirty, without ever publishing a false clean.
#include <QtTest/QtTest>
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
