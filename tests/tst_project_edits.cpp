#include <QtTest/QtTest>
#include <QUndoStack>
#include "ProjectManager.h"
#include "MaterialData.h"
#include "GridData.h"

// Project edits through ProjectManager's undo stack. Module-linked, no GUI.
class TstProjectEdits : public QObject {
    Q_OBJECT

private:
    static int materialIdOf(Module::ProjectManager& pm, long cell) {
        const auto& all = pm.materialData().getAllCellAssignments();
        const auto it = all.find(cell);
        return it == all.end() ? 0 : it->second;
    }
    static double kx(Module::ProjectManager& pm, long cell) {
        return pm.getCellProperties(cell).getValue(Model::HydroProperty::Kx);
    }

private slots:
    void assignMaterial_undoRedoRestoreIdsAndProperties() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));

        Model::MaterialDefinition mat(0, "sand");
        mat.setProperty(Model::HydroProperty::Kx, 7.5e-4);
        mat.setProperty(Model::HydroProperty::Ky, 7.5e-4);
        mat.setProperty(Model::HydroProperty::Kz, 7.5e-4);
        const int id = pm.addMaterial(mat);
        QVERIFY(id > 0);

        const int idBefore = materialIdOf(pm, 0);
        QVERIFY(idBefore != id);
        const double before = kx(pm, 0);
        QVERIFY(before != 7.5e-4);

        QSignalSpy changed(&pm, &Module::ProjectManager::materialAssignmentsChanged);
        QVERIFY(pm.assignMaterialToCells({0, 1}, id));
        QCOMPARE(changed.count(), 1); // applied once on first push
        QCOMPARE(pm.undoStack()->count(), 1);
        QCOMPARE(materialIdOf(pm, 0), id);
        QCOMPARE(kx(pm, 0), 7.5e-4);

        pm.undoStack()->undo();
        QCOMPARE(materialIdOf(pm, 0), idBefore);
        QCOMPARE(kx(pm, 0), before);
        QCOMPARE(kx(pm, 1), before);

        pm.undoStack()->redo();
        QCOMPARE(materialIdOf(pm, 0), id);
        QCOMPARE(materialIdOf(pm, 1), id);
        QCOMPARE(kx(pm, 0), 7.5e-4);
        QCOMPARE(kx(pm, 1), 7.5e-4);
        QCOMPARE(materialIdOf(pm, 2), idBefore); // untouched cell
    }
};

QTEST_GUILESS_MAIN(TstProjectEdits)
#include "tst_project_edits.moc"
