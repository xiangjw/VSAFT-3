#include <QtTest/QtTest>
#include <QApplication>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTimer>
#include <QSignalSpy>
#include <QUndoStack>
#include "StressPanel.h"
#include "WellAssignDialog.h"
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
    // The stress edit dialog must not close on OK with an empty name; it warns and stays open for correction.
    void emptyStressNameKeepsDialogOpen() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int id = pm.addStress(Model::Stress());
        QVERIFY(id >= 0);
        const QString original = QString::fromStdString(pm.stressData().getStress(id)->name);

        WellAssignDialog dialog(id);
        dialog.show();
        QLineEdit* name = nullptr;
        for (auto* edit : dialog.findChildren<QLineEdit*>()) {
            if (edit->text() == original) name = edit;
        }
        QVERIFY(name);
        name->clear();

        bool warned = false;
        QTimer::singleShot(0, [&warned] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                warned = true;
                box->accept();
            }
        });
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        QVERIFY(warned);
        QVERIFY(dialog.isVisible());
        QVERIFY(dialog.result() != QDialog::Accepted);
    }

    // OK with a well whose assignment the model refuses must stay open and say why, not close and lose the edit.
    void refusedWellAssignmentKeepsDialogOpen() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int id = pm.addStress(Model::Stress());
        QVERIFY(id >= 0);
        Model::WellDefinition well;
        well.setName("Pump");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        Model::WellStressAssignment bad;
        bad.setWellId(wellId);
        bad.setActive(true);
        bad.addPumpingRate(1.0, 1.0);
        bad.addPumpingRate(1.0, 2.0); // duplicate time: refused by the model
        pm.stressData().getStress(id)->assignWell(wellId, bad);

        WellAssignDialog dialog(id);
        dialog.show();
        bool warned = false;
        QString message;
        QTimer::singleShot(0, [&warned, &message] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                warned = true;
                message = box->text();
                box->accept();
            }
        });
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        QVERIFY(warned);
        QVERIFY2(message.contains("Pump"), qPrintable(message)); // the user sees well names, not internal ids
        QVERIFY(dialog.isVisible());
        QVERIFY(dialog.result() != QDialog::Accepted);
    }

    // A valid edit is saved by the dialog itself on OK: accepted, stored, and one undo step.
    void validEditSavesOnOk() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int id = pm.addStress(Model::Stress());
        QVERIFY(id >= 0);
        const QString original = QString::fromStdString(pm.stressData().getStress(id)->name);
        const int undoBefore = pm.undoStack()->count();

        WellAssignDialog dialog(id);
        dialog.show();
        QLineEdit* name = nullptr;
        for (auto* edit : dialog.findChildren<QLineEdit*>()) {
            if (edit->text() == original) name = edit;
        }
        QVERIFY(name);
        name->setText("Renamed");
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();

        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(QString::fromStdString(pm.stressData().getStress(id)->name), QString("Renamed"));
        QCOMPARE(pm.undoStack()->count(), undoBefore + 1);
    }

    void dialogRefusesWhenStressWasRemoved() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int id = pm.addStress(Model::Stress());
        QVERIFY(id >= 0);

        WellAssignDialog dialog(id);
        dialog.show();
        QVERIFY(pm.removeStress(id));

        bool warned = false;
        QTimer::singleShot(0, [&warned] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                warned = true;
                box->accept();
            }
        });
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        QVERIFY(warned); // the user is told why the edits cannot be saved
        QVERIFY(dialog.result() != QDialog::Accepted); // nothing to save into, so the dialog must not close as saved
    }

    // A legacy project can hold a stress whose name is only spaces. The dialog must say why it cannot save.
    void legacyBlankNameShowsNeedsNameWarning() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int id = pm.addStress(Model::Stress());
        QVERIFY(id >= 0);
        pm.stressData().getStress(id)->name = "   ";

        WellAssignDialog dialog(id);
        dialog.show();
        bool warned = false;
        QString message;
        QTimer::singleShot(0, [&warned, &message] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                warned = true;
                message = box->text();
                box->accept();
            }
        });
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        QVERIFY(warned);
        QVERIFY2(message.contains("needs a name"), qPrintable(message));
        QVERIFY(dialog.result() != QDialog::Accepted);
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
    // Replacing a series (as an import does) must tell listeners, so the chart redraws with the new points.
    void setDataEmitsTimeSeriesChanged() {
        TimeSeriesModel model;
        QSignalSpy spy(&model, &TimeSeriesModel::timeSeriesChanged);
        model.setData({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QCOMPARE(spy.count(), 1);
    }

    void cellEditRejectsNonFinite() {
        TimeSeriesModel model;
        model.setData({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QVERIFY(!model.setData(model.index(0, 0), "nan", Qt::EditRole));
        QVERIFY(!model.setData(model.index(1, 1), "inf", Qt::EditRole));
        QCOMPARE(model.getData()[0].time, 0.0);
        QCOMPARE(model.getData()[1].value, 2.0);
    }

    void timeEditRejectsDuplicateTime() {
        TimeSeriesModel model;
        model.setData({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QVERIFY(!model.setData(model.index(0, 0), "10", Qt::EditRole));
        QCOMPARE(model.getData().size(), size_t(2));
        QCOMPARE(model.getData()[0].time, 0.0);
        QCOMPARE(model.getData()[1].time, 10.0);
        // Editing a row to its own time is not a duplicate.
        QVERIFY(model.setData(model.index(0, 0), "0", Qt::EditRole));
    }

    void setDataDropsRepeatedTimes() {
        TimeSeriesModel model;
        model.setData({Model::TimeValue{10.0, 2.0}, Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 5.0}});
        QCOMPARE(model.getData().size(), size_t(2));
        QCOMPARE(model.getData()[1].time, 10.0);
        QCOMPARE(model.getData()[1].value, 2.0);
    }

    void refusedTimeEditEmitsReason() {
        TimeSeriesModel model;
        model.setData({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QSignalSpy spy(&model, &TimeSeriesModel::editRejected);
        QVERIFY(!model.setData(model.index(0, 0), "10", Qt::EditRole));
        QCOMPARE(spy.count(), 1);
    }

    // Cell edits obey the series rule at once, without a window: a negative time anywhere, a negative value
    // only where the series forbids it.
    void cellEditRefusedByTheSeriesRule() {
        const auto& series = Model::WellStressAssignment::series();
        TimeSeriesModel injection;
        injection.setSeries(&series[1]);
        injection.setData({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QSignalSpy spy(&injection, &TimeSeriesModel::editRejected);
        QVERIFY(!injection.setData(injection.index(0, 0), "-1", Qt::EditRole));
        QVERIFY(!injection.setData(injection.index(1, 1), "-2", Qt::EditRole));
        QCOMPARE(spy.count(), 2);
        QCOMPARE(injection.getData()[0].time, 0.0);
        QCOMPARE(injection.getData()[1].value, 2.0);

        TimeSeriesModel pumping;
        pumping.setSeries(&series[0]);
        pumping.setData({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QVERIFY(pumping.setData(pumping.index(1, 1), "-2", Qt::EditRole));  // pumping may inject
        QVERIFY(!pumping.setData(pumping.index(0, 0), "-1", Qt::EditRole));
    }

    void clearEmitsTimeSeriesChanged() {
        TimeSeriesModel model;
        model.setData({Model::TimeValue{0.0, 1.0}});
        QSignalSpy spy(&model, &TimeSeriesModel::timeSeriesChanged);
        model.clear();
        QCOMPARE(spy.count(), 1);
    }
};
QTEST_MAIN(TstStressPanel)
#include "tst_stress_panel.moc"
