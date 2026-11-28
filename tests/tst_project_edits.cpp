#include <QtTest/QtTest>
#include <QUndoStack>
#include "ProjectManager.h"
#include "MaterialData.h"
#include "GridData.h"
#include "BoundaryConditionData.h"
#include "Stress.h"
#include "StressData.h"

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

    void removeMaterial_blocksInUse() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));
        const int id = pm.addMaterial(Model::MaterialDefinition(0, "clay"));
        QVERIFY(pm.assignMaterialToCells({0, 1}, id));
        QCOMPARE(pm.materialCellCount(id), 2);

        const int stack = pm.undoStack()->count();
        QVERIFY(!pm.removeMaterial(id));
        QVERIFY(pm.materialData().getMaterial(id) != nullptr);
        QCOMPARE(pm.undoStack()->count(), stack); // rejected: nothing pushed
    }

    void removeMaterial_unusedIsUndoable() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 1, 1.0, 1.0, 1.0));
        const int a = pm.addMaterial(Model::MaterialDefinition(0, "a"));
        const int b = pm.addMaterial(Model::MaterialDefinition(0, "b"));
        QCOMPARE(pm.materialCellCount(a), 0);

        QVERIFY(pm.removeMaterial(a));
        QVERIFY(pm.materialData().getMaterial(a) == nullptr);
        QVERIFY(pm.materialData().getMaterial(b) != nullptr);

        pm.undoStack()->undo();
        const auto* back = pm.materialData().getMaterial(a);
        QVERIFY(back != nullptr);
        QCOMPARE(back->name(), std::string("a")); // same id and content
        const auto& all = pm.materialData().getAllMaterials();
        QCOMPARE(all.size(), size_t(4)); // Not_Used, Material1, a, b: original order
        QCOMPARE(all[2].id(), a);
        QCOMPARE(all[3].id(), b);

        pm.undoStack()->redo();
        QVERIFY(pm.materialData().getMaterial(a) == nullptr);
    }

    void removeBC_isOneUndoableOperationAcrossStresses() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();

        Model::BoundaryCondition head("h", Model::BCType::Head);
        head.getFlowBC() = Model::BCDefinition(5.0);
        Model::BoundaryCondition other("o", Model::BCType::Head);
        other.getFlowBC() = Model::BCDefinition(9.0);
        const int bc = pm.bcData().addBC(head);
        const int keep = pm.bcData().addBC(other);

        const int s1 = pm.stressData().addStress(Model::Stress());
        const int s2 = pm.stressData().addStress(Model::Stress());
        auto& a1 = pm.stressData().getStress(s1)->nodeBCAssignments;
        auto& a2 = pm.stressData().getStress(s2)->nodeBCAssignments;
        a1 = {{1, bc}, {2, bc}, {3, keep}};
        a2 = {{2, bc}, {4, bc}}; // node 2 is shared: 3 distinct nodes, not 4

        QCOMPARE(pm.bcAssignedNodeCount(bc), 3);

        const int stackBefore = pm.undoStack()->count();
        QVERIFY(pm.removeBC(bc));
        QCOMPARE(pm.undoStack()->count(), stackBefore + 1);
        QVERIFY(!pm.bcData().getBC(bc));
        QCOMPARE(pm.bcAssignedNodeCount(bc), 0);
        QCOMPARE(a1, (std::map<long, int>{{3, keep}}));
        QVERIFY(a2.empty());

        pm.undoStack()->undo();
        QVERIFY(pm.bcData().getBC(bc));
        QCOMPARE(pm.bcData().getBC(bc)->getName(), std::string("h"));
        QCOMPARE(a1, (std::map<long, int>{{1, bc}, {2, bc}, {3, keep}}));
        QCOMPARE(a2, (std::map<long, int>{{2, bc}, {4, bc}}));
        QCOMPARE(pm.bcAssignedNodeCount(bc), 3);

        pm.undoStack()->redo();
        QVERIFY(!pm.bcData().getBC(bc));
        QCOMPARE(a1, (std::map<long, int>{{3, keep}}));
        QVERIFY(a2.empty());
        QVERIFY(pm.bcData().getBC(keep));
    }
};

QTEST_GUILESS_MAIN(TstProjectEdits)
#include "tst_project_edits.moc"
