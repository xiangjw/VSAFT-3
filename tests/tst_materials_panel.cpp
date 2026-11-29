#include <QtTest/QtTest>
#include <QPushButton>
#include <QTableWidget>
#include "MaterialsPanel.h"
#include "ProjectManager.h"

// Delete/Edit must follow the table's real selection through a rebuild (undo of a deletion, New).
class TstMaterialsPanel : public QObject {
    Q_OBJECT

    static QPushButton* button(MaterialsPanel& panel, const QString& text) {
        for (auto* b : panel.findChildren<QPushButton*>())
            if (b->text() == text) return b;
        return nullptr;
    }

    static void select(QTableWidget* table, int materialId) {
        for (int r = 0; r < table->rowCount(); ++r)
            if (table->item(r, 0)->data(Qt::UserRole).toInt() == materialId) table->selectRow(r);
    }

private slots:
    void undoOfDeletion_keepsDeleteInStepWithSelection() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int a = pm.materialData().addMaterial(Model::MaterialDefinition(0, "A"));
        const int b = pm.materialData().addMaterial(Model::MaterialDefinition(0, "B"));

        MaterialsPanel panel;
        auto* table = panel.findChild<QTableWidget*>();
        auto* del = button(panel, "Delete");
        QVERIFY(table && del);
        panel.updateMaterialsList();

        select(table, a);
        QVERIFY(pm.removeMaterial(a));
        panel.updateMaterialsList(); // what MainWindow does on materialsChanged
        select(table, b);
        pm.undoStack()->undo(); // A returns
        panel.updateMaterialsList();

        // The selection is either kept or gone, and Delete says which; never enabled without a row
        QCOMPARE(del->isEnabled(), !table->selectedItems().isEmpty());
        QVERIFY(del->isEnabled());
        QCOMPARE(table->item(table->currentRow(), 0)->data(Qt::UserRole).toInt(), b);

        // The selected material disappears under the panel (undo of its creation, say)
        QVERIFY(pm.removeMaterial(b));
        panel.updateMaterialsList();
        QVERIFY(table->selectedItems().isEmpty());
        QVERIFY(!del->isEnabled());
        QVERIFY(!button(panel, "Edit")->isEnabled());
        QMetaObject::invokeMethod(&panel, "onRemoveMaterial"); // no row: must return quietly
    }
};

QTEST_MAIN(TstMaterialsPanel)
#include "tst_materials_panel.moc"
