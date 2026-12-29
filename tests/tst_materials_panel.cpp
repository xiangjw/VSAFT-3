#include <QtTest/QtTest>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QInputDialog>
#include <QSettings>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include "MaterialPropertiesDialog.h"
#include "MaterialsPanel.h"
#include "ProjectManager.h"
#include "ProjectRefreshNotifier.h"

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
    void addSelectsMaterialAndDirtiesProject() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        QVERIFY(!pm.isDirty());
        MaterialsPanel panel;
        auto* table = panel.findChild<QTableWidget*>();
        auto* add = button(panel, "Add");
        QVERIFY(table && add);
        connect(&pm.materialData(), &Model::MaterialData::materialsChanged, &panel, &MaterialsPanel::updateMaterialsList);
        panel.updateMaterialsList();
        const int originalRows = table->rowCount();

        QTimer::singleShot(0, &panel, [&panel] {
            auto* dialog = panel.findChild<QInputDialog*>();
            QVERIFY(dialog);
            dialog->setTextValue("Sand");
            dialog->accept();
        });
        add->click();

        QCOMPARE(table->rowCount(), originalRows + 1);
        QVERIFY(!table->selectedItems().isEmpty());
        QCOMPARE(table->item(table->currentRow(), 0)->text(), QString("Sand"));
        QVERIFY(pm.isDirty());
        QVERIFY(pm.undoStack()->canUndo()); // #283: adding a material is undoable
    }

    void acceptingUnchangedMaterialKeepsProjectClean() {
        auto& project = Module::ProjectManager::instance();
        project.newProject();
        Model::MaterialDefinition material(0, "Sand");
        material.setKx(1.23456789e-5);
        const int id = project.addMaterial(material);
        QVERIFY(id > 0);
        project.markClean();
        MaterialsPanel panel;
        auto* table = panel.findChild<QTableWidget*>();
        auto* edit = button(panel, "Edit");
        QVERIFY(table && edit);
        select(table, id);
        QVERIFY(edit->isEnabled());

        QTimer::singleShot(0, &panel, [&panel] {
            auto* buttons = panel.findChild<QDialogButtonBox*>();
            QVERIFY(buttons);
            buttons->button(QDialogButtonBox::Ok)->click();
        });
        edit->click();

        QCOMPARE(project.materialData().getMaterial(id)->Kx(), material.Kx());
        QVERIFY(!project.isDirty());
    }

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

    void standalonePanelRefreshesAfterProjectReplacement() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        pm.materialData().addMaterial(Model::MaterialDefinition(0, "Sand"));

        MaterialsPanel panel;
        auto* table = panel.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 2);

        pm.newProject();

        QCOMPARE(table->rowCount(), 1);
    }

    void injectedNotifierRefreshesPanel() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        ProjectRefreshNotifier notifier;
        MaterialsPanel panel(nullptr, &notifier);
        auto* table = panel.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 1);

        pm.materialData().addMaterial(Model::MaterialDefinition(0, "Sand"));
        QCOMPARE(table->rowCount(), 1);

        notifier.notifyProjectReplaced();

        QCOMPARE(table->rowCount(), 2);
    }

    // The porosity spin box allows 0 and 1, which the Material rejects: OK must name the problem.
    void dialogRejectsPorosityOutsideOpenRange_data() {
        QTest::addColumn<double>("porosity");
        QTest::addColumn<bool>("valid");
        QTest::newRow("zero") << 0.0 << false;
        QTest::newRow("one") << 1.0 << false;
        QTest::newRow("typical") << 0.3 << true;
    }
    void dialogRejectsPorosityOutsideOpenRange() {
        QFETCH(double, porosity);
        QFETCH(bool, valid);
        Model::MaterialDefinition mat(1, "M");
        mat.setKx(1e-5); mat.setKy(1e-5); mat.setKz(1e-6);
        mat.setSpecificStorage(1e-5);
        mat.setPorosity(porosity);
        MaterialPropertiesDialog dialog(mat, false);
        const QString message = dialog.validate();
        QCOMPARE(message.isEmpty(), valid);
        if (!valid)
            QVERIFY(message.contains("Porosity"));
    }

    // A rejected OK must not leave its bad value behind: restoring the field must make OK pass.
    void dialogAcceptsRestoredValueAfterRejection() {
        Model::MaterialDefinition mat(1, "M");
        mat.setKx(1e-5); mat.setKy(1e-5); mat.setKz(1e-6);
        mat.setSpecificStorage(1e-5);
        mat.setPorosity(0.3);
        MaterialPropertiesDialog dialog(mat, false);
        QDoubleSpinBox* porosity = nullptr;
        for (auto* spin : dialog.findChildren<QDoubleSpinBox*>())
            if (spin->maximum() == 1.0 && qFuzzyCompare(spin->value(), 0.3))
                porosity = spin;
        QVERIFY(porosity);
        porosity->setValue(1.0);
        QVERIFY(!dialog.validate().isEmpty());
        QCOMPARE(mat.getPropertyValue(Model::HydroProperty::Porosity), 0.3); // caller's material untouched
        porosity->setValue(0.3);
        QVERIFY(dialog.validate().isEmpty());
    }

    // Enabling a random property while loading must not override the size the user left the dialog at.
    void dialogKeepsRememberedSizeWhenARandomPropertyIsLoaded() {
        QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
        settings.setValue("DialogSizes/MaterialProperties", QSize(720, 640));
        Model::MaterialDefinition mat(1, "M");
        Model::RandomValue kx = mat.getProperty(Model::HydroProperty::Kx);
        kx.isRandom = true;
        mat.setProperty(Model::HydroProperty::Kx, kx);
        MaterialPropertiesDialog dialog(mat, false);
        settings.remove("DialogSizes");
        QCOMPARE(dialog.size(), QSize(720, 640));
    }
};

QTEST_MAIN(TstMaterialsPanel)
#include "tst_materials_panel.moc"
