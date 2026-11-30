#include <QtTest/QtTest>
#include <QLabel>
#include <QUndoStack>
#include "StressPanel.h"
#include "ProjectManager.h"
#include "BoundaryConditionData.h"
#include "StressData.h"
#include "Stress.h"

class TstStressPanel : public QObject {
    Q_OBJECT
private slots:
    void refreshPreservesCurrentStress() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        StressPanel panel;
        Model::Stress second;
        second.name = "Second";
        second.active = true;
        const int id = pm.addStress(second);
        QVERIFY(id >= 0);
        pm.stressData().setCurrentStress(id);
        panel.refreshTable();
        QCOMPARE(pm.stressData().getCurrentStressId(), id);
    }
    void summaryTracksGridReplacement() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        StressPanel panel;
        auto summary = [&panel] {
            for (auto* label : panel.findChildren<QLabel*>())
                if (label->text().contains("boundary-condition nodes assigned")) return label->text();
            return QString();
        };
        QCOMPARE(pm.assignBCToNodes(bc, {26}), Module::BCEditResult::Changed);
        QVERIFY(summary().contains("1 boundary-condition"));
        QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
        QVERIFY(summary().contains("0 boundary-condition"));
        QCOMPARE(pm.assignBCToNodes(bc, {26}), Module::BCEditResult::Changed);
        QVERIFY(summary().contains("1 boundary-condition"));
        QVERIFY(pm.createVariableGrid({1.0, 1.0}, {1.0, 1.0}, {1.0, 1.0}));
        QVERIFY(summary().contains("0 boundary-condition"));
    }
    void summaryTracksAssignmentUndoRedo() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(pm.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
        const int bc = pm.bcData().addBC(Model::BoundaryCondition("h", Model::BCType::Head));
        StressPanel panel;
        QCOMPARE(pm.assignBCToNodes(bc, {26}), Module::BCEditResult::Changed);
        panel.refreshTable(); // selection refreshes the count before undo
        auto summary = [&panel] {
            for (auto* label : panel.findChildren<QLabel*>())
                if (label->text().contains("boundary-condition nodes assigned")) return label->text();
            return QString();
        };
        QVERIFY(summary().contains("1 boundary-condition"));
        pm.undoStack()->undo();
        QVERIFY(summary().contains("0 boundary-condition"));
        pm.undoStack()->redo();
        QVERIFY(summary().contains("1 boundary-condition"));
    }
};
QTEST_MAIN(TstStressPanel)
#include "tst_stress_panel.moc"
