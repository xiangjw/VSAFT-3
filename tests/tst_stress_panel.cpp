#include <QtTest/QtTest>
#include <QApplication>
#include <QCheckBox>
#include <QPointer>
#include <QPushButton>
#include <QTableView>
#include <QTableWidget>
#include <QTabWidget>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QTimer>
#include <QSignalSpy>
#include <QUndoStack>
#include "StressPanel.h"
#include "WellPanel.h"
#include "WellAssignDialog.h"
#include "ProjectManager.h"
#include "BoundaryConditionData.h"
#include "StressData.h"
#include "Stress.h"

// The pumping series: allows negative values, so tests that need no particular rule can use it.
static const Model::WellStressAssignment::WellSeries& pumpingSeries() { return Model::WellStressAssignment::series()[0]; }

// The injection series: no negative values, so tests can check that the rule refuses them.
static const Model::WellStressAssignment::WellSeries& injectionSeries() { return Model::WellStressAssignment::series()[1]; }

class TstStressPanel : public QObject {
    Q_OBJECT
private slots:
    void refreshPreservesCurrentStress() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        StressPanel panel;
        Model::Stress second;
        second.name = "Second";
        const int id = pm.addStress(second);
        QVERIFY(id >= 0);
        pm.stressData().setCurrentStress(id);
        panel.refreshTable();
        QCOMPARE(pm.stressData().getCurrentStressId(), id);
    }

    void projectReplacementRefreshesStandaloneTable() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::Stress second;
        second.name = "Second";
        QVERIFY(pm.addStress(second) >= 0);

        StressPanel panel;
        auto* table = panel.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 2);

        pm.newProject();

        QCOMPARE(table->rowCount(), 1);
    }

    // A fresh project always has one stress: the panel selects it and shows its stored name, never a second default.
    void panelSelectsTheOnlyStressAndShowsItsName() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        Model::Stress only = *pm.stressData().getStress(pm.stressData().getAllStresses().front().id);
        only.name = "Base";
        const int id = pm.stressData().getAllStresses().front().id;
        pm.stressData().updateStress(id, only);
        StressPanel panel;
        auto* table = panel.findChild<QTableWidget*>();
        QVERIFY(table);
        QCOMPARE(table->rowCount(), 1);
        QCOMPARE(table->item(0, 1)->text(), QString("Base"));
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

    void retryAfterRefusedSaveKeepsVisibleWellSeriesEdits() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int id = pm.addStress(Model::Stress());
        QVERIFY(id >= 0);
        Model::WellDefinition well;
        well.setName("Pump");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        Model::WellStressAssignment assignment;
        assignment.setWellId(wellId);
        assignment.setActive(true);
        assignment.setPumpingRates({{0.0, 1.0}});
        pm.stressData().getStress(id)->assignWell(wellId, assignment);

        const QString original = QString::fromStdString(pm.stressData().getStress(id)->name);
        WellAssignDialog dialog(id);
        dialog.show();
        QLineEdit* name = nullptr;
        for (auto* edit : dialog.findChildren<QLineEdit*>()) {
            if (edit->text() == original) name = edit;
        }
        QVERIFY(name);
        name->clear();
        dialog.findChild<QTableWidget*>()->selectRow(0);

        QTimer::singleShot(0, [] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) box->accept();
        });
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();

        auto* model = currentSeriesModel(dialog);
        QVERIFY(model);
        QVERIFY(model->setData(model->index(0, 1), 7.0));
        name->setText("Renamed");
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();

        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(pm.stressData().getStress(id)->wellAssignments.at(wellId).pumpingRates().front().value, 7.0);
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

    void pumpingEditorKeepsValidData_data() {
        QTest::addColumn<double>("lastTime");
        QTest::newRow("toggle-active") << 0.0;
        QTest::newRow("remove-last-point") << 1.0;
        QTest::newRow("add-at-large-time") << 9007199254740992.0;
        QTest::newRow("add-at-maximum-time") << std::numeric_limits<double>::max();
    }

    void pumpingEditorKeepsValidData() {
        QFETCH(double, lastTime);
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        auto settings = pm.modelSettings();
        settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlowTransientTransport);
        QVERIFY(pm.updateModelSettings(settings));
        const int stressId = pm.stressData().getCurrentStressId();
        Model::WellDefinition well;
        well.setName("Pump");
        const int wellId = pm.addWell(well);
        QVERIFY(wellId >= 0);
        Model::WellStressAssignment assignment;
        assignment.setWellId(wellId);
        assignment.setActive(true);
        assignment.setMonitoring(true);
        assignment.setPumpingRates({{lastTime, 1.0}});
        assignment.setInjectionConcentrations({{0.0, 2.0}});
        pm.stressData().getStress(stressId)->assignWell(wellId, assignment);

        WellAssignDialog dialog(stressId);
        const auto findPumpingView = [&dialog] {
            auto* tabs = dialog.findChild<QTabWidget*>();
            return tabs && tabs->currentWidget() ? tabs->currentWidget()->findChild<QTableView*>() : nullptr;
        };
        dialog.findChild<QTableWidget*>()->selectRow(0);
        auto* view = findPumpingView();
        QVERIFY(view);
        auto* model = qobject_cast<TimeSeriesModel*>(view->model());
        QVERIFY(model);

        if (qstrcmp(QTest::currentDataTag(), "toggle-active") == 0) {
            QVERIFY(model->setData(model->index(0, 1), 3.0));
            QCheckBox* active = nullptr;
            for (auto* box : dialog.findChildren<QCheckBox*>()) {
                if (box->text() == "Active in this stress period") active = box;
            }
            QVERIFY(active);
            active->setChecked(false);
            active->setChecked(true);
            view = findPumpingView();
            QVERIFY(view);
            QCOMPARE(view->model()->index(0, 1).data().toDouble(), 3.0);
        } else {
            const bool removing = qstrcmp(QTest::currentDataTag(), "remove-last-point") == 0;
            const bool expectWarning = removing || lastTime == std::numeric_limits<double>::max();
            QString warning;
            auto closeWarning = [&warning] {
                if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                    warning = box->text();
                    box->accept();
                }
            };
            QTimer timer;
            timer.setSingleShot(true);
            connect(&timer, &QTimer::timeout, &dialog, closeWarning);
            if (expectWarning) timer.start(0);
            if (removing) view->selectRow(0);
            QVERIFY(QMetaObject::invokeMethod(&dialog, removing ? "onRemovePoint" : "onAddPoint"));
            if (expectWarning) {
                QCOMPARE(model->rowCount(), 1);
                QVERIFY(warning.contains(removing ? "injection" : "finite", Qt::CaseInsensitive));
            } else {
                QCOMPARE(model->rowCount(), 2);
                const double addedTime = model->getData().back().time;
                QVERIFY(std::isfinite(addedTime));
                QVERIFY(addedTime > lastTime);
            }
        }
        QTimer closeUnexpectedWarning;
        closeUnexpectedWarning.setSingleShot(true);
        connect(&closeUnexpectedWarning, &QTimer::timeout, &dialog, [] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) box->accept();
        });
        closeUnexpectedWarning.start(0);
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        const auto& saved = pm.stressData().getStress(stressId)->wellAssignments.at(wellId);
        QCOMPARE(saved.injectionConcentrations(), assignment.injectionConcentrations());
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
        TimeSeriesModel model(pumpingSeries());
        QSignalSpy spy(&model, &TimeSeriesModel::timeSeriesChanged);
        model.replaceRows({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QCOMPARE(spy.count(), 1);
    }

    void cellEditRejectsNonFinite() {
        TimeSeriesModel model(pumpingSeries());
        model.replaceRows({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QVERIFY(!model.setData(model.index(0, 0), "nan", Qt::EditRole));
        QVERIFY(!model.setData(model.index(1, 1), "inf", Qt::EditRole));
        QCOMPARE(model.getData()[0].time, 0.0);
        QCOMPARE(model.getData()[1].value, 2.0);
    }

    void timeEditRejectsDuplicateTime() {
        TimeSeriesModel model(pumpingSeries());
        model.replaceRows({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QVERIFY(!model.setData(model.index(0, 0), "10", Qt::EditRole));
        QCOMPARE(model.getData().size(), size_t(2));
        QCOMPARE(model.getData()[0].time, 0.0);
        QCOMPARE(model.getData()[1].time, 10.0);
        // Editing a row to its own time is not a duplicate.
        QVERIFY(model.setData(model.index(0, 0), "0", Qt::EditRole));
    }

    // Spec: WellAssignmentSession::loadSeries (Module/include/WellAssignmentSession.h) returns repaired rows; this model
    // only displays the rows supplied by the session.
    void replaceRowsDisplaysTheRowsSuppliedByTheSession() {
        TimeSeriesModel model(pumpingSeries());
        model.replaceRows({Model::TimeValue{10.0, 2.0}, Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 5.0}});
        QCOMPARE(model.getData().size(), size_t(3));
        QCOMPARE(model.getData()[1].time, 0.0);
        QCOMPARE(model.getData()[2].value, 5.0);
    }

    void refusedTimeEditEmitsReason() {
        TimeSeriesModel model(pumpingSeries());
        model.replaceRows({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QSignalSpy spy(&model, &TimeSeriesModel::editRejected);
        QVERIFY(!model.setData(model.index(0, 0), "10", Qt::EditRole));
        QCOMPARE(spy.count(), 1);
    }

    // Cell edits obey the series rule at once, without a window: a negative time anywhere, a negative value
    // only where the series forbids it.
    void cellEditRefusedByTheSeriesRule() {
        TimeSeriesModel injection(injectionSeries());
        injection.replaceRows({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QSignalSpy spy(&injection, &TimeSeriesModel::editRejected);
        QVERIFY(!injection.setData(injection.index(0, 0), "-1", Qt::EditRole));
        QVERIFY(!injection.setData(injection.index(1, 1), "-2", Qt::EditRole));
        QCOMPARE(spy.count(), 2);
        QCOMPARE(injection.getData()[0].time, 0.0);
        QCOMPARE(injection.getData()[1].value, 2.0);

        TimeSeriesModel pumping(pumpingSeries());
        pumping.replaceRows({Model::TimeValue{0.0, 1.0}, Model::TimeValue{10.0, 2.0}});
        QVERIFY(pumping.setData(pumping.index(1, 1), "-2", Qt::EditRole));  // pumping rates allow negative values
        QVERIFY(!pumping.setData(pumping.index(0, 0), "-1", Qt::EditRole));
    }

    // A valid edit of either column is accepted on a row among several others: the row being edited is not a clash
    // with itself, and a time moved onto another row's time is.
    void validCellEditsAmongSeveralRowsAreAccepted() {
        TimeSeriesModel model(injectionSeries());
        model.replaceRows({Model::TimeValue{0.0, 1.0}, Model::TimeValue{5.0, 2.0}, Model::TimeValue{10.0, 3.0}});
        QSignalSpy spy(&model, &TimeSeriesModel::editRejected);
        QVERIFY(model.setData(model.index(1, 1), "7", Qt::EditRole));
        QCOMPARE(model.getData()[1].value, 7.0);
        QVERIFY(model.setData(model.index(1, 0), "6", Qt::EditRole));
        QCOMPARE(model.getData()[1].time, 6.0);
        QCOMPARE(spy.count(), 0);
        QVERIFY(!model.setData(model.index(1, 0), "10", Qt::EditRole));
        QCOMPARE(spy.count(), 1);
    }

    // Spec: WellAssignmentSession::loadSeries (Module/include/WellAssignmentSession.h) owns bulk repair; this model
    // still enforces rules for direct point edits while displaying rows supplied by the session.
    void addPointKeepsTheSeriesRuleAndBulkRowsAreDisplayed() {
        TimeSeriesModel model(injectionSeries());
        QSignalSpy spy(&model, &TimeSeriesModel::editRejected);
        model.addPoint(0.0, -1.0);
        QCOMPARE(model.rowCount(), 0);
        model.addPoint(0.0, 1.0);
        QCOMPARE(model.rowCount(), 1);
        model.addPoint(0.0, 2.0);
        QCOMPARE(model.rowCount(), 1);
        QCOMPARE(model.getData().front().value, 1.0);
        QVERIFY(spy.last().front().toString().contains("already has this time"));
        model.replaceRows({Model::TimeValue{-1.0, 1.0}, Model::TimeValue{5.0, -2.0}, Model::TimeValue{10.0, 3.0}});
        QCOMPARE(model.rowCount(), 3);
        QCOMPARE(spy.count(), 2);
    }

    void bulkReplacementOnlyResetsTheModel() {
        TimeSeriesModel model(injectionSeries());
        int resets = 0;
        connect(&model, &QAbstractItemModel::modelReset, [&] { ++resets; });
        model.replaceRows({Model::TimeValue{0.0, 1.0}, Model::TimeValue{0.0, 2.0}, Model::TimeValue{5.0, -2.0}});
        QCOMPARE(resets, 1);
        QCOMPARE(model.rowCount(), 3);
    }

    // Shared setup: a stress with wells named "A", "B", ...; each gets the assignment `make(i)` returns.
    static int stressWithWells(int count, const std::function<Model::WellStressAssignment(int)>& make,
                               std::vector<int>* wellIds = nullptr) {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        const int stressId = pm.stressData().getCurrentStressId();
        for (int i = 0; i < count; ++i) {
            Model::WellDefinition well;
            well.setName(std::string(1, char('A' + i)));
            const int wellId = pm.addWell(well);
            auto assignment = make(i);
            assignment.setWellId(wellId);
            assignment.setActive(true);
            pm.stressData().getStress(stressId)->assignWell(wellId, assignment);
            if (wellIds) wellIds->push_back(wellId);
        }
        return stressId;
    }

    static TimeSeriesModel* currentSeriesModel(WellAssignDialog& dialog) {
        auto* tabs = dialog.findChild<QTabWidget*>();
        auto* view = tabs && tabs->currentWidget() ? tabs->currentWidget()->findChild<QTableView*>() : nullptr;
        return view ? qobject_cast<TimeSeriesModel*>(view->model()) : nullptr;
    }

    void retainedMeasurementsCanBeSaved_data() {
        QTest::addColumn<bool>("repairInEditor");
        QTest::newRow("toggle-active-after-load-repair") << false;
        QTest::newRow("confirm-editor-repair") << true;
    }

    void retainedMeasurementsCanBeSaved() {
        QFETCH(bool, repairInEditor);
        std::vector<int> wellIds;
        const int stressId = stressWithWells(1, [repairInEditor](int) {
            Model::WellStressAssignment assignment;
            assignment.setMeasuredHeads({{0.0, 42.0}});
            if (repairInEditor) assignment.setPumpingRates({{-1.0, -2.0}});
            return assignment;
        }, &wellIds);
        WellAssignDialog dialog(stressId);
        auto* wells = dialog.findChild<QTableWidget*>();
        QStringList messages;
        QTimer dismissMessages;
        connect(&dismissMessages, &QTimer::timeout, &dialog, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box->parentWidget() != &dialog) return;
            messages.append(box->windowTitle());
            if (auto* yes = box->button(QMessageBox::Yes)) yes->click();
            else box->accept();
        });
        dismissMessages.start(0);
        wells->selectRow(0);
        if (!repairInEditor) {
            QCheckBox* active = nullptr;
            for (auto* check : dialog.findChildren<QCheckBox*>()) {
                if (check->text() == "Active in this stress period") active = check;
            }
            QVERIFY(active);
            QVERIFY(active->isChecked());
            active->click();
        }
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        dismissMessages.stop();
        QCOMPARE(messages.contains("Rows Left Out"), repairInEditor);
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        const auto& saved = Module::ProjectManager::instance().stressData().getStress(stressId)->wellAssignments.at(wellIds.front());
        QCOMPARE(saved.isActive(), repairInEditor);
        QVERIFY(!saved.hasFunction());
        QCOMPARE(saved.measuredHeads().size(), size_t{1});
        QCOMPARE(saved.measuredHeads().front().value, 42.0);
    }

    // Removing the only pumping point would leave injection data without pumping: refused, point kept.
    void removePointThatBreaksTheWellIsRefused() {
        const int stressId = stressWithWells(1, [](int) {
            Model::WellStressAssignment a;
            a.setPumpingRates({{0.0, 1.0}});
            a.setInjectionConcentrations({{0.0, 2.0}});
            return a;
        });
        WellAssignDialog dialog(stressId);
        dialog.findChild<QTableWidget*>()->selectRow(0);
        auto* model = currentSeriesModel(dialog);
        QVERIFY(model);
        QCOMPARE(model->rowCount(), 1);
        bool warned = false;
        QTimer::singleShot(0, &dialog, [&warned] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                warned = true;
                box->accept();
            }
        });
        dialog.findChild<QTabWidget*>()->currentWidget()->findChild<QTableView*>()->selectRow(0);
        QVERIFY(QMetaObject::invokeMethod(&dialog, "onRemovePoint"));
        QVERIFY(warned);
        QCOMPARE(model->rowCount(), 1);
    }

    // An edit in one well survives selecting another well and coming back, and is saved on OK.
    void wellSwitchKeepsEdits() {
        std::vector<int> wellIds;
        const int stressId = stressWithWells(2, [](int) {
            Model::WellStressAssignment a;
            a.setPumpingRates({{0.0, 1.0}});
            return a;
        }, &wellIds);
        WellAssignDialog dialog(stressId);
        auto* wells = dialog.findChild<QTableWidget*>();
        wells->selectRow(0);
        auto* model = currentSeriesModel(dialog);
        QVERIFY(model);
        QVERIFY(model->setData(model->index(0, 1), 3.0));
        QPointer<QWidget> previousPage = dialog.findChild<QTabWidget*>()->currentWidget();
        QPointer<TimeSeriesModel> previousModel = model;
        wells->selectRow(1);
        QVERIFY(previousPage.isNull());
        QVERIFY(previousModel.isNull());
        wells->selectRow(0);
        model = currentSeriesModel(dialog);
        QVERIFY(model);
        QCOMPARE(model->index(0, 1).data().toDouble(), 3.0);
        dialog.findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        auto& pm = Module::ProjectManager::instance();
        QCOMPARE(pm.stressData().getStress(stressId)->wellAssignments.at(wellIds[0]).pumpingRates()[0].value, 3.0);
    }

    void invalidTabIndexKeepsTheVisibleSeriesEdit() {
        const int stressId = stressWithWells(1, [](int) {
            Model::WellStressAssignment a;
            a.setPumpingRates({{0.0, 1.0}});
            return a;
        });
        WellAssignDialog dialog(stressId);
        dialog.findChild<QTableWidget*>()->selectRow(0);
        auto* model = currentSeriesModel(dialog);
        QVERIFY(model);
        QVERIFY(model->setData(model->index(0, 1), 3.0));

        QVERIFY(QMetaObject::invokeMethod(&dialog, "onCurrentTabChanged", Qt::DirectConnection, Q_ARG(int, -1)));
        QVERIFY(QMetaObject::invokeMethod(&dialog, "onCurrentTabChanged", Qt::DirectConnection, Q_ARG(int, 0)));

        model = currentSeriesModel(dialog);
        QVERIFY(model);
        QCOMPARE(model->index(0, 1).data().toDouble(), 3.0);
    }

    // The well table's status names a well's role with the same label as the legend and hover text.
    void wellStatusUsesTheClassifierLabel() {
        const int stressId = stressWithWells(1, [](int) {
            Model::WellStressAssignment a;
            a.setPumpingRates({{0.0, 1.0}});
            a.setMonitoring(true);
            return a;
        });
        WellAssignDialog dialog(stressId);
        auto* wells = dialog.findChild<QTableWidget*>();
        QVERIFY(wells);
        QCOMPARE(wells->item(0, 1)->text(), QString("Pumping & Monitoring"));
    }

    void clearEmitsTimeSeriesChanged() {
        TimeSeriesModel model(pumpingSeries());
        model.replaceRows({Model::TimeValue{0.0, 1.0}});
        QSignalSpy spy(&model, &TimeSeriesModel::timeSeriesChanged);
        model.clear();
        QCOMPARE(spy.count(), 1);
    }

    // #283: the well table follows wellsChanged, so undoing an added well and a history-clearing removeWell both
    // refresh it without a manual refresh call.
    void wellPanelFollowsUndoAndRemoveWell() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        WellPanel panel;
        const auto tables = panel.findChildren<QTableWidget*>();
        QCOMPARE(tables.size(), 1); // the lookup below is only unambiguous while WellPanel has one table
        auto* wellTable = tables.first();
        const int wellId = pm.addWell(Model::WellDefinition());
        QCOMPARE(wellTable->rowCount(), 1);
        pm.undoStack()->undo();
        QCOMPARE(wellTable->rowCount(), 0);
        pm.undoStack()->redo();
        QCOMPARE(wellTable->rowCount(), 1);
        QVERIFY(pm.removeWell(wellId));
        QCOMPARE(wellTable->rowCount(), 0);
        QVERIFY(!pm.undoStack()->canUndo()); // removeWell is history-clearing: nothing is left to undo
    }

    // updateWell is undoable (#283): the table shows the new name, then the old one after undo, then the new again.
    void wellPanelFollowsUndoOfUpdateWell() {
        auto& pm = Module::ProjectManager::instance();
        pm.newProject();
        WellPanel panel;
        auto* wellTable = panel.findChild<QTableWidget*>();
        QVERIFY(wellTable);
        Model::WellDefinition well;
        well.setName("old");
        const int wellId = pm.addWell(well);
        well.setName("new");
        QVERIFY(pm.updateWell(wellId, well));
        QCOMPARE(wellTable->item(0, 0)->text(), QString("new"));
        pm.undoStack()->undo();
        QCOMPARE(wellTable->item(0, 0)->text(), QString("old"));
        pm.undoStack()->redo();
        QCOMPARE(wellTable->item(0, 0)->text(), QString("new"));
    }
};
QTEST_MAIN(TstStressPanel)
#include "tst_stress_panel.moc"
