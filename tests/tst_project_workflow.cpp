#include <QtTest/QtTest>
#include "GridAxisEdit.h"
#include "SimulationInputFiles.h"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QLineEdit>
#include <QComboBox>
#include <QDataStream>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLineEdit>
#include <QSpinBox>
#include <QDialog>
#include <QGroupBox>
#include <QIcon>
#include <QLayout>
#include <QImageReader>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScopeGuard>
#include <QAbstractButton>
#include <QSettings>
#include <QStatusBar>
#include <QTableWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QMenu>
#include <QMenuBar>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkActorCollection.h>
#include <vtkCamera.h>
#include <vtkCellData.h>
#include <vtkCommand.h>
#include <vtkDataSetMapper.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRendererCollection.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkUnstructuredGrid.h>
#include "GridData.h"
#include "GridPanel.h"
#include "BoundaryConditionData.h"
#include "ControlPanel.h"
#include "HardData.h"
#include "WellVisualizer.h"
#include "HardDataPanel.h"
#include "MainWindow.h"
#include "MaterialsPanel.h"
#include "ProjectFile.h"
#include "ProjectManager.h"
#include "ProjectViewState.h"
#include "SelectionAssign.h"
#include "SettingsPanel.h"
#include "StressPanel.h"
#include "StressData.h"
#include "WellDefinition.h"
#include "WellPanel.h"
#include "WellStressAssignment.h"
#include "TimeStepData.h"
#include "VTKView.h"
#include "ViewPanel.h"
#include "ViewStateIO.h"

namespace {
QStringList layerApplications;
void captureLayerApplications(QtMsgType type, const QMessageLogContext&, const QString& message) {
  if (type == QtDebugMsg && message.startsWith("Layer range changed to:"))
    layerApplications.append(message);
}

void configurePicking(VTKView& view) {
  auto* widget = view.findChild<QVTKOpenGLNativeWidget*>();
  widget->renderWindow()->SetSize(400, 400);
  auto* renderer = widget->renderWindow()->GetRenderers()->GetFirstRenderer();
  auto* camera = renderer->GetActiveCamera();
  camera->SetPosition(1.0, 0.5, 10.0);
  camera->SetFocalPoint(1.0, 0.5, 0.0);
  camera->SetViewUp(0.0, 1.0, 0.0);
  camera->ParallelProjectionOn();
  camera->SetParallelScale(1.5);
  renderer->ResetCameraClippingRange();
}

void clickWorld(VTKView& view, double x, double y, double z) {
  auto* widget = view.findChild<QVTKOpenGLNativeWidget*>();
  auto* renderer = widget->renderWindow()->GetRenderers()->GetFirstRenderer();
  renderer->SetWorldPoint(x, y, z, 1.0);
  renderer->WorldToDisplay();
  const auto* position = renderer->GetDisplayPoint();
  auto* interactor = widget->interactor();
  interactor->SetEventPosition(static_cast<int>(position[0]), static_cast<int>(position[1]));
  interactor->InvokeEvent(vtkCommand::LeftButtonPressEvent);
  interactor->InvokeEvent(vtkCommand::LeftButtonReleaseEvent);
}

QList<vtkIdType> visibleCellIds(VTKView& view) {
  auto* widget = view.findChild<QVTKOpenGLNativeWidget*>();
  auto* renderer = widget->renderWindow()->GetRenderers()->GetFirstRenderer();
  auto* actors = renderer->GetActors();
  actors->InitTraversal();
  while (auto* actor = actors->GetNextActor()) {
    auto* mapper = vtkDataSetMapper::SafeDownCast(actor->GetMapper());
    if (!mapper) continue;
    mapper->Update();
    auto* input = mapper->GetInput();
    auto* ids = input ? input->GetCellData()->GetArray("FullGridCellIds") : nullptr;
    if (!vtkUnstructuredGrid::SafeDownCast(input)) continue;
    QList<vtkIdType> result;
    for (vtkIdType cell = 0; cell < input->GetNumberOfCells(); ++cell)
      result.append(ids ? static_cast<vtkIdType>(ids->GetTuple1(cell)) : cell);
    return result;
  }
  return {};
}

class GridRefreshObserver {
public:
  GridRefreshObserver(QTableWidget& table, VTKView& view) {
    auto record = [this, &view] { observations.append(visibleCellIds(view)); };
    QObject::connect(table.model(), &QAbstractItemModel::rowsInserted, &context_, record);
    QObject::connect(table.model(), &QAbstractItemModel::rowsRemoved, &context_, record);
    QObject::connect(table.model(), &QAbstractItemModel::dataChanged, &context_, record);
  }

  QList<QList<vtkIdType>> observations;

private:
  QObject context_;
};
}

class TstProjectWorkflow : public QObject {
  Q_OBJECT

  QTemporaryDir settingsDirectory_;

  static bool hasLabel(const MainWindow& window, const QString& text) {
    for (const auto* label : window.findChildren<QLabel*>())
      if (label->text() == text) return true;
    return false;
  }

  static QAction* recentAction(MainWindow& window, const QString& path) {
    for (auto* action : window.findChildren<QAction*>())
      if (action->data().toString() == path) return action;
    return nullptr;
  }

private slots:
  // Regression: the window icon is app.ico, which needs the qico plugin in this test's imageformats folder.
  void applicationIconDecodes() {
    if (!QImageReader::supportedImageFormats().contains("ico"))
      QSKIP("qico image-format plugin is not staged beside the test binary");
    QVERIFY(!QIcon(":/icons/app.ico").pixmap(16, 16).isNull());
  }

  // Regression: the Settings panel's time-step values must reach time.dat, the file the solver reads.
  void settingsPanelTimeStepsReachSolverInput() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    auto settings = project.modelSettings();
    settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlow);
    project.updateModelSettings(settings);

    SettingsPanel panel;
    panel.loadSettings();
    QGroupBox* timeGroup = nullptr;
    for (auto* group : panel.findChildren<QGroupBox*>())
      if (group->title() == "Time Steps") timeGroup = group;
    QVERIFY(timeGroup);
    const auto doubles = timeGroup->findChildren<QDoubleSpinBox*>();
    const auto ints = timeGroup->findChildren<QSpinBox*>();
    QCOMPARE(doubles.size(), 4); // initial, maximum, multiplier, total
    QCOMPARE(ints.size(), 1);    // max reductions
    doubles[0]->setValue(0.5);
    doubles[1]->setValue(50.0);
    doubles[2]->setValue(1.5);
    doubles[3]->setValue(200.0);
    ints[0]->setValue(7);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::string error;
    QVERIFY2(project.exportSimulationFiles(dir.path().toStdString(), error), error.c_str());
    QFile file(dir.filePath("time.dat"));
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const auto lines = QString::fromUtf8(file.readAll()).split('\n', Qt::SkipEmptyParts);
    QVERIFY(lines.size() >= 5);
    QCOMPARE(lines[0].toDouble(), 0.5);
    QCOMPARE(lines[1].toDouble(), 50.0);
    QCOMPARE(lines[2].toDouble(), 1.5);
    QCOMPARE(lines[3].toDouble(), 200.0);
    QCOMPARE(lines[4].toInt(), 7);
  }

  // The Time Steps and Transport groups follow ModelSettings' predicates after every type change.
  void simulationTypeChangeShowsTheGroupsItsPredicatesSay() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    SettingsPanel panel;
    panel.loadSettings();
    QGroupBox* timeGroup = nullptr;
    QGroupBox* transportGroup = nullptr;
    for (auto* group : panel.findChildren<QGroupBox*>()) {
      if (group->title() == "Time Steps") timeGroup = group;
      if (group->title() == "Solute Transport Properties") transportGroup = group;
    }
    QVERIFY(timeGroup && transportGroup);
    QComboBox* combo = nullptr;
    for (auto* c : panel.findChildren<QComboBox*>())
      if (c->toolTip() == "Select simulation type") combo = c;
    QVERIFY(combo);

    // Visit every type, then walk back down, so a read that lags one change behind cannot pass.
    for (const int index : {1, 2, 3, 0, 3, 1, 0, 2}) {
      combo->setCurrentIndex(index);
      const auto& settings = project.modelSettings();
      QCOMPARE(int(settings.simulationType()), index);
      QCOMPARE(!timeGroup->isHidden(), settings.usesTimeFile());
      QCOMPARE(!transportGroup->isHidden(), settings.hasTransport());
    }
  }

  // Regression: editing an unrelated field must not rewrite time steps with the spinboxes' rounded values.
  void unrelatedSettingsEditLeavesTimeStepsUntouched() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    auto settings = project.modelSettings();
    settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlow);
    project.updateModelSettings(settings);
    QVERIFY(project.updateTimeStepSettings(0.1234567, 5.0, 1.0123, 123.456, 6)); // finer than the spinboxes show

    SettingsPanel panel;
    panel.loadSettings();
    auto* title = panel.findChild<QLineEdit*>();
    QVERIFY(title);
    title->setText("renamed");

    QCOMPARE(project.modelSettings().title(), QString("renamed"));
    QCOMPARE(project.timeStepData().initialTimeStep(), 0.1234567);
    QCOMPARE(project.timeStepData().timeStepMultiplier(), 1.0123);
    QCOMPARE(project.timeStepData().totalSimulationTime(), 123.456);
  }

  // Every non-time-step field goes panel -> ModelSettings -> panel. Widgets are found by type in creation order.
  void settingsPanelFieldsRoundTripThroughTheModel() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    SettingsPanel panel;
    panel.loadSettings();
    const auto combos = panel.findChildren<QComboBox*>();     // [simulation type, storage scheme]
    const auto radios = panel.findChildren<QRadioButton*>();  // [forward, inverse, picard, NR, constant, linear, pressure, total]
    const auto ints = panel.findChildren<QSpinBox*>();        // [max iterations, time reduction]
    const auto doubles = panel.findChildren<QDoubleSpinBox*>(); // [head tol, t initial, t max, t mult, t total, partitioning, fwd, bwd, eq, decay]
    const auto checks = panel.findChildren<QCheckBox*>();     // [trace pulse]
    QCOMPARE(combos.size(), 2);
    QCOMPARE(radios.size(), 8);
    QCOMPARE(ints.size(), 2);
    QCOMPARE(doubles.size(), 10);
    QCOMPARE(checks.size(), 1);

    auto* title = panel.findChild<QLineEdit*>();
    QVERIFY(title);
    title->setText("round trip");
    combos[1]->setCurrentIndex(1);
    radios[3]->setChecked(true);  // Newton-Raphson
    radios[5]->setChecked(true);  // Linear
    radios[7]->setChecked(true);  // Total head
    ints[0]->setValue(17);
    doubles[0]->setValue(0.0005);
    doubles[5]->setValue(0.25);
    doubles[6]->setValue(0.5);
    doubles[7]->setValue(0.75);
    doubles[8]->setValue(1.5);
    doubles[9]->setValue(0.125);
    checks[0]->setChecked(true);

    const auto& settings = project.modelSettings();
    QCOMPARE(settings.title(), QString("round trip"));
    QCOMPARE(settings.storageScheme(), 1);
    QVERIFY(!settings.isPicard());
    QVERIFY(!settings.isConstantConductivity());
    QVERIFY(!settings.isPressureHead());
    QCOMPARE(settings.maxIterations(), 17);
    QCOMPARE(settings.headTolerance(), 0.0005);
    QVERIFY(settings.tracePulse());
    QCOMPARE(settings.partitioning(), 0.25);
    QCOMPARE(settings.forwardRate(), 0.5);
    QCOMPARE(settings.backwardRate(), 0.75);
    QCOMPARE(settings.equilibrium(), 1.5);
    QCOMPARE(settings.decay(), 0.125);

    // A fresh panel shows what the model holds.
    SettingsPanel reloaded;
    reloaded.loadSettings();
    const auto reloadedDoubles = reloaded.findChildren<QDoubleSpinBox*>();
    const auto reloadedRadios = reloaded.findChildren<QRadioButton*>();
    QCOMPARE(reloaded.findChild<QLineEdit*>()->text(), QString("round trip"));
    QCOMPARE(reloadedRadios[3]->isChecked(), true);
    QCOMPARE(reloadedRadios[5]->isChecked(), true);
    QCOMPARE(reloadedRadios[7]->isChecked(), true);
    QCOMPARE(reloaded.findChildren<QSpinBox*>()[0]->value(), 17);
    QCOMPARE(reloadedDoubles[0]->value(), 0.0005);
    QCOMPARE(reloadedDoubles[9]->value(), 0.125);
    QVERIFY(reloaded.findChildren<QCheckBox*>()[0]->isChecked());
  }

  // Regression: a rejected time-step edit keeps the model's last valid values and says why; a later edit that
  // makes the typed set valid commits it and clears the message.
  void rejectedTimeStepEditIsReportedAndRecovers() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    auto settings = project.modelSettings();
    settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlow);
    project.updateModelSettings(settings);
    QVERIFY(project.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));

    SettingsPanel panel;
    panel.loadSettings();
    QGroupBox* timeGroup = nullptr;
    for (auto* group : panel.findChildren<QGroupBox*>())
      if (group->title() == "Time Steps") timeGroup = group;
    QVERIFY(timeGroup);
    const auto doubles = timeGroup->findChildren<QDoubleSpinBox*>(); // initial, maximum, multiplier, total
    const auto ints = timeGroup->findChildren<QSpinBox*>();
    auto* message = panel.findChild<QLabel*>("timeStepMessage");
    QVERIFY(message);
    QVERIFY(message->text().isEmpty());
    QCOMPARE(ints[0]->minimum(), 2); // a reduction factor of 1 is always rejected, so it is not offered

    doubles[0]->setValue(500.0); // initial step beyond the maximum and the total
    QCOMPARE(project.timeStepData().initialTimeStep(), 0.5);
    QVERIFY(!message->text().isEmpty());

    doubles[1]->setValue(600.0); // still beyond the total time: the pending initial step is kept, not dropped
    QCOMPARE(project.timeStepData().initialTimeStep(), 0.5);
    QVERIFY(!message->text().isEmpty());

    doubles[3]->setValue(1000.0); // now the typed set is valid
    QCOMPARE(project.timeStepData().initialTimeStep(), 500.0);
    QCOMPARE(project.timeStepData().maximumTimeStep(), 600.0);
    QCOMPARE(project.timeStepData().totalSimulationTime(), 1000.0);
    QVERIFY(message->text().isEmpty());
  }

  // Regression: a Project that loads with invalid time steps (hand-edited or older file) says why as soon as the
  // panel shows it, not only when Run is pressed.
  void loadedInvalidTimeStepsAreReportedOnLoad() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    auto settings = project.modelSettings();
    settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlow);
    project.updateModelSettings(settings);
    QVERIFY(project.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));

    SettingsPanel panel;
    panel.loadSettings();
    auto* message = panel.findChild<QLabel*>("timeStepMessage");
    QVERIFY(message);
    QVERIFY(message->text().isEmpty());

    project.timeStepData().setTotalSimulationTime(0.1); // as a decoded file would leave it: initial step 0.5 > total
    panel.loadSettings();
    QVERIFY(!message->text().isEmpty());

    project.timeStepData().setTotalSimulationTime(100.0);
    panel.loadSettings();
    QVERIFY(message->text().isEmpty());
  }

  void invalidSimulationInputsWarnBeforeRunAndAllowDraftSave() {
    QTemporaryDir files;
    QVERIFY(files.isValid());
    const QString path = files.filePath("draft.vsp");
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    for (auto& material : project.materialData().getAllMaterials()) {
      material.setProperty(Model::HydroProperty::Porosity, 0.30);
      material.setProperty(Model::HydroProperty::SaturatedContent, 0.45);
    }
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    settings.setValue("Files/recentFileList", QStringList{path});
    settings.sync();
    MainWindow window;
    auto* load = recentAction(window, path);
    QVERIFY(load);
    load->trigger();

    QString warning;
    const auto capture = [&](const QMessageBox::StandardButton button) {
      if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) {
        if (auto* message = qobject_cast<QMessageBox*>(dialog)) {
          warning = message->text();
          if (auto* choice = message->button(button)) {
            choice->click();
            return;
          }
        }
        dialog->reject();
      }
    };
    QTimer::singleShot(0, [&] { capture(QMessageBox::Cancel); });
    QVERIFY(QMetaObject::invokeMethod(&window, "onRunSimulation"));
    QVERIFY(warning.contains("\"Material1\" has saturated water content"));
    QVERIFY(!warning.contains("Not_Used"));
    QVERIFY(warning.contains("0 boundary"));

    QStringList labels;
    QTimer::singleShot(0, [&] {
      if (auto* message = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
        for (auto* button : message->buttons())
          labels << button->text().remove('&');
        message->reject();
      }
    });
    QVERIFY(QMetaObject::invokeMethod(&window, "onRunSimulation"));
    QVERIFY(labels.contains("Run Anyway"));
    QVERIFY(labels.contains("Cancel"));
    QVERIFY(!labels.contains("Ignore"));

    warning.clear();
    QTimer::singleShot(0, [&] { capture(QMessageBox::Save); });
    QVERIFY(QMetaObject::invokeMethod(&window, "onSaveProject"));
    QVERIFY(warning.contains("\"Material1\" has saturated water content"));
    QVERIFY(!warning.contains("Not_Used"));
    QVERIFY(warning.contains("0 boundary"));
  }

  void invalidOutputTimeStopsRunButSurvivesDraftSave() {
    QTemporaryDir files;
    QVERIFY(files.isValid());
    const auto path = files.filePath("timing-draft.vsp");
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    auto model = project.modelSettings();
    model.setSimulationType(Model::ModelSettings::SimulationType::TransientFlow);
    project.updateModelSettings(model);
    QVERIFY(project.updateTimeStepSettings(0.5, 5.0, 1.01, 100.0, 6));
    QVERIFY(project.addOutputTime(0.5));
    QVERIFY(project.setOutputControl(Model::TimeStepData::OutputMode::UserSpecified, 10.0));
    QVERIFY(Module::saveProjectFile(path, {}).ok());

    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    settings.setValue("Files/recentFileList", QStringList{path});
    settings.sync();
    MainWindow window;
    auto* load = recentAction(window, path);
    QVERIFY(load);
    load->trigger();
    QVERIFY(project.updateTimeStepSettings(1.0, 5.0, 1.01, 100.0, 6));

    QString title, message;
    const auto capture = [&](QMessageBox::StandardButton button) {
      if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) {
        title = dialog->windowTitle();
        if (auto* prompt = qobject_cast<QMessageBox*>(dialog)) {
          message = prompt->text();
          if (auto* choice = prompt->button(button)) {
            choice->click();
            return;
          }
        }
        dialog->reject();
      }
    };
    QTimer::singleShot(0, [&] { capture(QMessageBox::Ok); });
    QVERIFY(QMetaObject::invokeMethod(&window, "onRunSimulation"));
    QCOMPARE(title, QString("Cannot Run Simulation"));
    QVERIFY(message.contains("Output times"));

    message.clear();
    QTimer::singleShot(0, [&] { capture(QMessageBox::Save); });
    QVERIFY(QMetaObject::invokeMethod(&window, "onSaveProject"));
    QVERIFY(message.contains("Output times"));
    QVERIFY(message.contains("Save the Project as a draft?"));
    QVERIFY(Module::loadProjectFile(path).ok());
    QCOMPARE(project.timeStepData().initialTimeStep(), 1.0);
    QCOMPARE(project.timeStepData().outputMode(), Model::TimeStepData::OutputMode::UserSpecified);
    QCOMPARE(project.timeStepData().outputTimes(), (std::vector<double>{0.5}));
  }

  void materialFeedbackCountsEditedCellsOutsideVisibleRange() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    const int material = project.addMaterial(Model::MaterialDefinition(0, "Sand"));
    QVERIFY(material > 0);
    VTKView view(nullptr);
    view.buildGrid();
    view.setVisibleLayerRange(2, 2);
    configurePicking(view);
    view.enableCellPicking();
    clickWorld(view, 1.5, 0.5, 2.0);
    const auto result = SelectionAssign::material(&view, material, true, nullptr);
    const auto& assignments = project.materialData().getAllCellAssignments();
    for (int cell = 0; cell < 6; ++cell)
      QCOMPARE(assignments.at(cell) == material, cell == 1 || cell == 3);
    QCOMPARE(result.message, QString("Assigned material to 2 cells"));

    QVERIFY(project.undoStack()->undo());
    clickWorld(view, 1.5, 0.5, 2.0);
    view.setVisibleLayerRange(1, 1);
    clickWorld(view, 1.5, 0.5, 1.0);
    QCOMPARE(SelectionAssign::material(&view, material, true, nullptr).message, QString("Assigned material to 2 cells"));

    QVERIFY(project.undoStack()->undo());
    clickWorld(view, 1.5, 0.5, 1.0);
    QCOMPARE(SelectionAssign::material(&view, material, false, nullptr).message, QString("Assigned material to 1 cell"));
    QCOMPARE(assignments.at(1), material);
    QVERIFY(assignments.at(3) != material);
    QTimer::singleShot(0, [] {
      if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) dialog->accept();
    });
    QVERIFY(SelectionAssign::material(&view, material, false, nullptr).message.isEmpty());
  }

  void boundaryFeedbackCountsEditedNodesOutsideVisibleRange() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    const int bc = project.addBC(Model::BoundaryCondition("Head", Model::BCType::Head));
    QVERIFY(bc > 0);
    const int originalStress = project.stressData().getCurrentStressId();
    const int otherStress = project.addStress(Model::Stress());
    project.stressData().setCurrentStress(otherStress);
    QVERIFY(project.assignBCToNodes(bc, {5}) == Module::BCEditResult::Changed);
    project.stressData().setCurrentStress(originalStress);
    VTKView view(nullptr);
    view.buildGrid();
    view.setVisibleLayerRange(2, 2);
    configurePicking(view);
    view.enableNodePicking();
    clickWorld(view, 1.8, 0.8, 2.0);
    const auto assigned = SelectionAssign::boundaryCondition(&view, bc, true, &view);
    const auto& assignments = project.stressData().getCurrentStress()->nodeBCAssignments;
    QCOMPARE(assignments.size(), 3);
    for (const long node : {5, 11, 17})
      QCOMPARE(assignments.at(node), bc);
    clickWorld(view, 1.8, 0.8, 2.0);
    const auto removed = SelectionAssign::boundaryCondition(&view, -1, true, &view);
    QVERIFY(assignments.empty());
    QCOMPARE(assigned.message, QString("Assigned boundary condition to 3 nodes"));
    QCOMPARE(removed.message, QString("Removed boundary condition from 3 nodes"));
    QCOMPARE(project.stressData().getStress(otherStress)->nodeBCAssignments.size(), 1);
    QCOMPARE(project.stressData().getStress(otherStress)->nodeBCAssignments.at(5), bc);

    clickWorld(view, 1.8, 0.8, 2.0);
    view.setVisibleLayerRange(1, 1);
    clickWorld(view, 1.8, 0.8, 1.0);
    QCOMPARE(SelectionAssign::boundaryCondition(&view, bc, true, &view).message,
             QString("Assigned boundary condition to 3 nodes"));
    clickWorld(view, 1.8, 0.8, 1.0);
    QCOMPARE(SelectionAssign::boundaryCondition(&view, -1, false, &view).message,
             QString("Removed boundary condition from 1 node"));
    QCOMPARE(assignments.size(), 2);
    QVERIFY(!assignments.contains(11));
  }

  void removingBoundaryConditionsWithoutSelectionHasNoSuccessMessage() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    project.markClean();
    VTKView view(nullptr);
    view.buildGrid();
    QVERIFY(SelectionAssign::boundaryCondition(&view, -1, false, &view).message.isEmpty());
    QVERIFY(SelectionAssign::boundaryCondition(&view, -1, true, &view).message.isEmpty());
    QVERIFY(!project.isDirty());
  }

  void pickedBoundaryConditionEditsPreserveEligibilityAndSelection() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(3, 3, 3, 1.0, 1.0, 1.0));
    const int bc = project.addBC(Model::BoundaryCondition("Head", Model::BCType::Head));
    constexpr long interior = 37;
    QVERIFY(project.assignBCToNodes(bc, {interior}) == Module::BCEditResult::Changed);
    VTKView view(nullptr);
    view.buildGrid();
    view.setVisibleLayerRange(2, 2);
    configurePicking(view);
    view.enableNodePicking();
    QSignalSpy picks(&view, &VTKView::signalNodePicked);
    const auto edit = [&](int id, bool allLayers = false) {
      return SelectionAssign::boundaryCondition(&view, id, allLayers, &view).message;
    };
    const auto& assignments = project.stressData().getCurrentStress()->nodeBCAssignments;
    clickWorld(view, 1.1, 1.1, 2.0);
    QCOMPARE(picks.size(), 1);
    QCOMPARE(picks.last().at(0).toLongLong(), interior);
    QVERIFY(edit(bc).isEmpty());
    QCOMPARE(assignments.size(), 1);
    QCOMPARE(edit(-1), QString("Removed boundary condition from 1 node"));
    QVERIFY(assignments.empty());
    QVERIFY(edit(-1).isEmpty());

    clickWorld(view, 0.1, 1.1, 2.0);
    const long boundary = picks.last().at(0).toLongLong();
    QString warningTitle;
    QTimer::singleShot(0, [&] {
      if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
        warningTitle = dialog->windowTitle();
        dialog->accept();
      }
    });
    QVERIFY(edit(0).isEmpty());
    QCOMPARE(warningTitle, QString("Assign Boundary Condition"));
    QVERIFY(assignments.empty());
    QCOMPARE(edit(bc), QString("Assigned boundary condition to 1 node"));
    QCOMPARE(assignments.size(), 1);
    QCOMPARE(assignments.at(boundary), bc);
    clickWorld(view, 0.1, 1.1, 2.0);
    QVERIFY(picks.last().at(4).toBool());
    project.markClean();
    QVERIFY(edit(bc).isEmpty());
    QVERIFY(edit(-1).isEmpty());
    QCOMPARE(assignments.at(boundary), bc);
    QVERIFY(!project.isDirty());
  }

  void missingStressReportsFailureForAssignmentAndRemoval() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(3, 3, 3, 1.0, 1.0, 1.0));
    const int bc = project.addBC(Model::BoundaryCondition("Head", Model::BCType::Head));
    const int stressId = project.stressData().getCurrentStressId();
    VTKView view(nullptr);
    view.buildGrid();
    view.setVisibleLayerRange(2, 2);
    configurePicking(view);
    view.enableNodePicking();
    QSignalSpy picks(&view, &VTKView::signalNodePicked);
    clickWorld(view, 0.1, 1.1, 2.0);
    QCOMPARE(picks.size(), 1);
    const long node = picks.last().at(0).toLongLong();
    QVERIFY(project.assignBCToNodes(bc, {node}) == Module::BCEditResult::Changed);
    project.stressData().setCurrentStress(-1);
    project.markClean();
    const auto checkWarning = [&](int id, bool allLayers) {
      QString warningTitle;
      QTimer::singleShot(0, [&] {
        if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
          warningTitle = dialog->windowTitle();
          dialog->accept();
        }
      });
      QVERIFY(SelectionAssign::boundaryCondition(&view, id, allLayers, &view).message.isEmpty());
      QCOMPARE(warningTitle, QString("No Active Stress"));
      QVERIFY(!project.isDirty());
    };
    for (const int id : {bc, -1}) {
      for (const bool allLayers : {false, true}) checkWarning(id, allLayers);
    }
    project.stressData().setCurrentStress(stressId);
    QVERIFY(project.stressData().getCurrentStress());
    QCOMPARE(project.stressData().getCurrentStress()->nodeBCAssignments.at(node), bc);
    QCOMPARE(SelectionAssign::boundaryCondition(&view, -1, false, &view).message,
             QString("Removed boundary condition from 1 node"));
    project.stressData().setCurrentStress(-1);
    project.markClean();
    checkWarning(bc, false);
    checkWarning(-1, false);
  }

  void cancelledReplacementKeepsOpenProject() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    Model::HardDataPoint point;
    point.x = 7.0;
    project.hardData().addDataPoint(point);
    MainWindow window;
    QTimer::singleShot(0, [] {
      if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()))
        if (auto* cancel = dialog->button(QMessageBox::Cancel)) cancel->click();
    });
    QVERIFY(QMetaObject::invokeMethod(&window, "onNewProject", Qt::DirectConnection));
    QCOMPARE(project.gridData().nx(), 1);
    QCOMPARE(project.hardData().count(), 1);
    QVERIFY(project.isDirty());
  }

  // The View property combo lists the catalogue's properties; transport ones only when the simulation has transport.
  void viewPropertyComboFollowsTransportSetting() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    MainWindow window;
    auto* combo = [&window]() -> QComboBox* {
      for (auto* c : window.findChildren<QComboBox*>())
        if (c->accessibleName() == "View property") return c;
      return nullptr;
    }();
    QVERIFY(combo);
    const auto longitudinal = static_cast<int>(Model::HydroProperty::Longitudinal);
    const auto kx = static_cast<int>(Model::HydroProperty::Kx);
    QCOMPARE(combo->itemText(0), QStringLiteral("Material"));
    QCOMPARE(combo->itemText(combo->findData(kx)), QStringLiteral("Kx - Hydraulic Conductivity X"));
    QCOMPARE(combo->count(), 1 + 15);
    QCOMPARE(combo->findData(longitudinal), -1);

    auto settings = project.modelSettings();
    settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlowTransientTransport);
    project.updateModelSettings(settings);
    emit window.findChild<SettingsPanel*>()->signalSettingsChanged();
    QCOMPARE(combo->count(), 1 + 20);
    QVERIFY(combo->findData(longitudinal) >= 0);

    combo->setCurrentIndex(combo->findData(kx));
    settings.setSimulationType(Model::ModelSettings::SimulationType::SteadyStateFlow);
    project.updateModelSettings(settings);
    emit window.findChild<SettingsPanel*>()->signalSettingsChanged();
    QCOMPARE(combo->count(), 1 + 15);
    QCOMPARE(combo->currentData().toInt(), kx);  // the selection survives the rebuild
  }

  // The window's QAction with exactly this text (menu or toolbar), or nullptr.
  static QAction* actionByText(MainWindow& window, const QString& text) {
    for (auto* action : window.findChildren<QAction*>()) {
      if (action->text() == text) return action;
    }
    return nullptr;
  }

  // The toolbar's view-mode actions and the property combo must agree on which mode is showing.
  void leavingMaterialViewStartsOnFirstRealProperty() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    MainWindow window;
    auto* combo = [&window]() -> QComboBox* {
      for (auto* c : window.findChildren<QComboBox*>())
        if (c->accessibleName() == "View property") return c;
      return nullptr;
    }();
    QVERIFY(combo);
    auto* materialView = actionByText(window, "Material View");
    auto* propertyView = actionByText(window, "Property View");
    QVERIFY(materialView && propertyView);
    QVERIFY(materialView->isChecked());
    QCOMPARE(combo->currentIndex(), 0);  // Material is the first item

    propertyView->trigger();

    QVERIFY(propertyView->isChecked());
    QCOMPARE(combo->currentIndex(), 1);  // the first real property, not Material
    QVERIFY(combo->currentData().toInt() >= 0);
  }

  void pickingPropertyInMaterialViewSwitchesToPropertyView() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    MainWindow window;
    auto* combo = [&window]() -> QComboBox* {
      for (auto* c : window.findChildren<QComboBox*>())
        if (c->accessibleName() == "View property") return c;
      return nullptr;
    }();
    QVERIFY(combo);
    auto* materialView = actionByText(window, "Material View");
    auto* propertyView = actionByText(window, "Property View");
    QVERIFY(materialView && propertyView);
    QVERIFY(materialView->isChecked());

    combo->setCurrentIndex(combo->findData(static_cast<int>(Model::HydroProperty::Kx)));

    QVERIFY(propertyView->isChecked());
    QVERIFY(!materialView->isChecked());
  }

  // The boundary page has one verb per action: Assign BC applies the picked BC, Remove BC clears it.
  void boundaryPageSplitsAssignFromRemove() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    MainWindow window;
    auto buttonByText = [&window](const QString& text) -> QPushButton* {
      for (auto* b : window.findChildren<QPushButton*>())
        if (b->text() == text) return b;
      return nullptr;
    };
    QVERIFY(!buttonByText("Apply BC"));
    auto* assign = buttonByText("Assign BC");
    auto* remove = buttonByText("Remove BC");
    QVERIFY(assign && remove);
    QVERIFY(!assign->isEnabled());  // no BC is chosen in the combo, so there is nothing to assign
  }

  // Menu entries must do what they say: Set View turns the viewport, and unimplemented commands are not offered.
  void setViewMenuTurnsTheViewport() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    MainWindow window;
    auto* view = window.findChild<VTKView*>();
    QVERIFY(view);
    auto* bottom = actionByText(window, "&Bottom");
    QVERIFY(bottom);

    bottom->trigger();

    QCOMPARE(view->getCurrentViewDirection(), ViewDirection::Bottom);
    for (auto* combo : window.findChildren<QComboBox*>()) {
      if (combo->toolTip() == "Select camera view direction") {
        QCOMPARE(combo->currentText(), QString("Bottom"));
        QCOMPARE(window.statusBar()->currentMessage(), QString("View set to: Bottom"));
        return;
      }
    }
    QFAIL("camera view picker not found");
  }

  // Save View once took Ctrl+Shift+S (Save As) and the File menu's Save and Open icons.
  void viewSettingsActionsStayDistinctFromFileActions() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    QHash<QKeySequence, QString> owners;
    for (auto* action : window.findChildren<QAction*>()) {
      for (const auto& key : action->shortcuts()) {
        QVERIFY2(!owners.contains(key), qPrintable(QString("%1 is used by %2 and %3")
                     .arg(key.toString(), owners.value(key), action->text())));
        owners.insert(key, action->text());
      }
    }
    for (const char* text : {"Sa&ve View...", "&Load View..."}) {
      auto* action = actionByText(window, text);
      QVERIFY(action);
      QVERIFY(action->icon().isNull());
    }
  }

  void resetCameraControlsUseTheHouseIcon() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    auto* reset = actionByText(window, "Reset &Camera");
    QVERIFY(reset);
    QVERIFY(!reset->icon().isNull());
    QCOMPARE(QIcon(":/icons/house.png").pixmap(16, 16).toImage(), reset->icon().pixmap(16, 16).toImage());
    for (auto* button : window.findChildren<QPushButton*>()) {
      if (button->accessibleName() == "Reset camera to default view") {
        QVERIFY(!button->icon().isNull());
        return;
      }
    }
    QFAIL("reset camera button not found");
  }

  void unimplementedCommandsAreNotOffered() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    for (const char* text : {"Cu&t", "&Copy", "&Paste", "Cut", "Copy", "Paste", "&Wireframe", "&User Guide",
                             "&Boundary Condition", "&Well", "&Pumping/Injection", "&Monitoring", "&Observation", "&Group"}) {
      QVERIFY2(!actionByText(window, text), text);
    }
  }

  // Every entry of a menu, submenus included, as its visible text.
  static QStringList labelsWithin(QMenu* menu) {
    QStringList labels;
    for (auto* action : menu->actions()) {
      if (action->isSeparator()) continue;
      labels << action->text();
      if (auto* sub = action->menu()) labels << labelsWithin(sub);
    }
    return labels;
  }

  // Two entries in one menu with the same &-letter cannot both be reached from the keyboard.
  static void collectMnemonicClashes(QMenu* menu, QStringList& clashes) {
    QHash<QChar, QString> seen;
    for (auto* action : menu->actions()) {
      if (action->isSeparator()) continue;
      const QString text = action->text();
      const int amp = text.indexOf('&');
      if (amp >= 0 && amp + 1 < text.size() && text.at(amp + 1) != '&') {
        const QChar key = text.at(amp + 1).toLower();
        if (seen.contains(key)) clashes << QString("%1: '%2' and '%3'").arg(key).arg(seen.value(key), text);
        else seen.insert(key, text);
      }
      if (auto* sub = action->menu()) collectMnemonicClashes(sub, clashes);
    }
  }

  void menuMnemonicsAreUniquePerMenu() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    QStringList clashes;
    for (auto* action : window.menuBar()->actions()) {
      if (auto* menu = action->menu()) collectMnemonicClashes(menu, clashes);
    }
    QCOMPARE(clashes, QStringList{});
  }

  // Open, Save View and Load View start in the open project's folder, not the process working directory.
  void fileDialogsStartInTheProjectFolder() {
    QTemporaryDir files;
    QVERIFY(files.isValid());
    const QString path = files.filePath("folder.vsp");
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    MainWindow window;
    QString folder;
    QVERIFY(QMetaObject::invokeMethod(&window, "projectFolder", Qt::DirectConnection, Q_RETURN_ARG(QString, folder)));
    QCOMPARE(folder, QDir::currentPath());
    QVERIFY(QMetaObject::invokeMethod(&window, "openProjectFile", Qt::DirectConnection, Q_ARG(QString, path)));
    QVERIFY(QMetaObject::invokeMethod(&window, "projectFolder", Qt::DirectConnection, Q_RETURN_ARG(QString, folder)));
    QCOMPARE(QDir(folder), QDir(files.path()));
  }

  // Help offers the manual and the examples by name; the manual and examples are opened from the install folder.
  void helpMenuOffersManualAndExamples() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    QVERIFY(actionByText(window, "&User Manual..."));
    QVERIFY(actionByText(window, "&Examples..."));
  }

  // Run is findable without knowing its icon: a key, and a label beside the toolbar icon.
  void runSimulationHasF5AndALabelOnTheToolbar() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    auto* run = actionByText(window, "&Run Simulation");
    QVERIFY(run);
    QCOMPARE(run->shortcut(), QKeySequence(Qt::Key_F5));
    QVERIFY(run->toolTip().contains("F5"));
    QToolButton* button = nullptr;
    for (auto* toolbar : window.findChildren<QToolBar*>()) {
      if (auto* candidate = qobject_cast<QToolButton*>(toolbar->widgetForAction(run))) button = candidate;
    }
    QVERIFY(button);
    QVERIFY(button->toolButtonStyle() != Qt::ToolButtonIconOnly);
  }

  // The toolbar's About button duplicated Help > About; About lives in the Help menu only.
  void toolbarDoesNotRepeatAbout() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    for (auto* toolbar : window.findChildren<QToolBar*>()) {
      for (auto* action : toolbar->actions()) {
        QVERIFY2(action->text() != "About", "About is on the toolbar");
      }
    }
    QVERIFY(actionByText(window, "&About..."));
  }

  // Pick modes have keys, so the keyboard can switch between them.
  void pickModesHaveKeyboardShortcuts() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    for (const char* text : {"&Node Picking", "&Cell Picking", "&Polygon Selection"}) {
      auto* action = actionByText(window, text);
      QVERIFY(action);
      QVERIFY2(!action->shortcut().isEmpty(), text);
    }
  }

  // Result entries say what they open; the solver file names belong in the status tip.
  void resultMenuLabelsDoNotNameSolverFiles() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    QMenu* result = nullptr;
    for (auto* action : window.menuBar()->actions()) {
      if (action->text() == "R&esult") result = action->menu();
    }
    QVERIFY(result);
    for (const auto& label : labelsWithin(result)) {
      QVERIFY2(!label.contains(".dat"), qPrintable(label));
    }
  }

  // Hiding a transport property must leave a real property selected and the view still consistent.
  void hiddenTransportPropertyFallsBackToRealProperty() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    MainWindow window;
    auto* combo = [&window]() -> QComboBox* {
      for (auto* c : window.findChildren<QComboBox*>())
        if (c->accessibleName() == "View property") return c;
      return nullptr;
    }();
    QVERIFY(combo);
    const auto longitudinal = static_cast<int>(Model::HydroProperty::Longitudinal);
    auto settings = project.modelSettings();
    settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlowTransientTransport);
    project.updateModelSettings(settings);
    emit window.findChild<SettingsPanel*>()->signalSettingsChanged();
    auto* propertyView = actionByText(window, "Property View");
    QVERIFY(propertyView);
    combo->setCurrentIndex(combo->findData(longitudinal));
    QVERIFY(propertyView->isChecked());

    settings.setSimulationType(Model::ModelSettings::SimulationType::SteadyStateFlow);
    project.updateModelSettings(settings);
    emit window.findChild<SettingsPanel*>()->signalSettingsChanged();

    QCOMPARE(combo->findData(longitudinal), -1);
    QCOMPARE(combo->currentIndex(), 1);  // the first real property, not Material and not a hidden one
    QVERIFY(combo->currentData().toInt() != longitudinal);
    QVERIFY(propertyView->isChecked());
  }

  // A Material edit refills the assign combo in the materialsChanged lambda. It must show the same swatches
  // and "No material" label as the startup fill, not the plain name list.
  void materialEditKeepsAssignComboFill() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    MainWindow window;
    const auto assignCombo = [&window] {
      for (auto* combo : window.findChildren<QComboBox*>()) {
        if (combo->accessibleName() == "Material for selected cells") return combo;
      }
      return static_cast<QComboBox*>(nullptr);
    };
    QComboBox* combo = assignCombo();
    QVERIFY(combo);
    const int noMaterial = combo->findData(0);
    QVERIFY(noMaterial >= 0);
    QCOMPARE(combo->itemText(noMaterial), QStringLiteral("No material"));
    QVERIFY(!combo->itemIcon(noMaterial).isNull());

    auto* material = project.materialData().getMaterial(Model::MaterialData::kDefaultMaterialId);
    QVERIFY(material);
    auto renamed = *material;
    renamed.setName("Renamed material");
    QVERIFY(project.materialData().updateMaterial(Model::MaterialData::kDefaultMaterialId, renamed));

    combo = assignCombo();
    QVERIFY(combo);
    const int afterEdit = combo->findData(0);
    QVERIFY(afterEdit >= 0);
    QCOMPARE(combo->itemText(afterEdit), QStringLiteral("No material"));
    QVERIFY(!combo->itemIcon(afterEdit).isNull());
  }

  void initTestCase() {
    QVERIFY(settingsDirectory_.isValid());
    QCoreApplication::setOrganizationName("VSaftWorkflowTests");
    QCoreApplication::setApplicationName("ProjectWorkflow");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory_.path());
  }

  void menuSidebarAndSavedViewShareCellEdgeVisibility() {
    MainWindow window;
    auto* view = window.findChild<VTKView*>();
    auto* panel = window.findChild<ViewPanel*>();
    QVERIFY(view && panel);
    QAction* edges = nullptr;
    for (auto* action : window.findChildren<QAction*>()) {
      if (action->text() == QStringLiteral("Show &Edges")) {
        edges = action;
        break;
      }
    }
    QVERIFY(edges);
    QCheckBox* checkbox = nullptr;
    for (auto* candidate : window.findChildren<QCheckBox*>()) {
      if (candidate->accessibleName() == QStringLiteral("Show Cell Boundaries")) {
        checkbox = candidate;
        break;
      }
    }
    QVERIFY(checkbox);

    edges->trigger();
    QVERIFY(!panel->getShowCellBoundaries());
    QCOMPARE(ViewStateIO::capture(view, panel, nullptr).showEdges, 0);
    checkbox->click();
    QVERIFY(edges->isChecked());

    ProjectViewState savedView;
    savedView.showEdges = 0;
    ViewStateIO::apply(view, panel, nullptr, savedView);
    QVERIFY(!edges->isChecked());
    QVERIFY(!panel->getShowCellBoundaries());
  }

  void savedLayerRestoreAppliesSliceOnceAndSurvivesReopen() {
    QTemporaryDir files;
    QVERIFY(files.isValid());
    const QString path = files.filePath("layers.vsp");
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 5, 1.0, 1.0, 1.0));
    ProjectViewState saved;
    saved.minLayer = 2;
    saved.maxLayer = 3;
    QVERIFY(Module::saveProjectFile(path, saved.toBytes()).ok());
    project.newProject();
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    settings.setValue("Files/recentFileList", QStringList{path});
    settings.sync();
    MainWindow window;
    auto* view = window.findChild<VTKView*>();
    auto* panel = window.findChild<ViewPanel*>();
    QVERIFY(view && panel);
    auto* load = recentAction(window, path);
    QVERIFY(load);
    const auto verifyVisible = [&] {
      QCOMPARE(panel->getMinLayer(), 2);
      QCOMPARE(panel->getMaxLayer(), 3);
      QCOMPARE(visibleCellIds(*view), (QList<vtkIdType>{1, 2}));
    };
    layerApplications.clear();
    const auto previousHandler = qInstallMessageHandler(captureLayerApplications);
    load->trigger();
    qInstallMessageHandler(previousHandler);
    QCOMPARE(layerApplications.count("Layer range changed to: 2 - 3"), 1);
    QCOMPARE(layerApplications.constLast(), QString("Layer range changed to: 2 - 3"));
    verifyVisible();
    QVERIFY(Module::saveProjectFile(path, ViewStateIO::capture(view, panel, nullptr).toBytes()).ok());
    load = recentAction(window, path);
    QVERIFY(load);
    load->trigger();
    verifyVisible();
  }

  void visibleLayerRangeFollowsGridEditsAndViewDirection() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    MainWindow window;
    auto* view = window.findChild<VTKView*>();
    auto* panel = window.findChild<ViewPanel*>();
    QVERIFY(view && panel);
    view->buildGrid();
    panel->updateLayerRange(view->maxLayerCount());
    QVERIFY(GridAxisEdit::refine(project, 'Z', 0, 0, 3));
    const auto verify = [&](int min, int max, const QList<vtkIdType>& ids) {
      QCOMPARE(panel->getMinLayer(), min);
      QCOMPARE(panel->getMaxLayer(), max);
      QCOMPARE(visibleCellIds(*view), ids);
    };
    verify(1, 5, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
    panel->setLayerRange(2, 4);
    verify(2, 4, {2, 3, 4, 5, 6, 7});
    QVERIFY(project.undoStack()->undo());
    verify(2, 3, {2, 3, 4, 5});
    QVERIFY(project.undoStack()->redo());
    verify(2, 4, {2, 3, 4, 5, 6, 7});
    QVERIFY(project.undoStack()->undo());
    panel->setLayerRange(1, 2);
    QVERIFY(project.undoStack()->redo());
    verify(1, 2, {0, 1, 2, 3});
    auto* direction = panel->findChild<QComboBox*>();
    QVERIFY(direction);
    direction->setCurrentIndex(direction->findData(static_cast<int>(ViewDirection::Left)));
    verify(1, 2, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9});
    panel->setLayerRange(2, 2);
    verify(2, 2, {1, 3, 5, 7, 9});
  }

  void newGridKeepsViewDirectionAndShowsEveryLayerOfItsAxis() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    MainWindow window;
    auto* view = window.findChild<VTKView*>();
    auto* panel = window.findChild<ViewPanel*>();
    auto* gridPanel = window.findChild<GridPanel*>();
    QVERIFY(view && panel && gridPanel);
    view->buildGrid();
    panel->updateLayerRange(view->maxLayerCount());
    auto* direction = panel->findChild<QComboBox*>();
    QVERIFY(direction);
    const int left = direction->findData(static_cast<int>(ViewDirection::Left));
    direction->setCurrentIndex(left);

    emit gridPanel->signalCreateGrid(5, 3, 2, 1.0, 1.0, 1.0);

    QCOMPARE(direction->currentIndex(), left);
    QCOMPARE(panel->getMinLayer(), 1);
    QCOMPARE(panel->getMaxLayer(), 5);
    QCOMPARE(visibleCellIds(*view).size(), 30);
  }

  // The empty viewport's "Create Grid" button must create a grid, as its label says, from the Grid tab's form.
  void viewportCreateGridButtonCreatesTheFormGrid() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    MainWindow window;
    auto* view = window.findChild<VTKView*>();
    QVERIFY(view);
    QPushButton* viewportButton = nullptr;
    for (auto* b : view->findChildren<QPushButton*>())
      if (b->text() == "Create Grid") viewportButton = b;
    QVERIFY(viewportButton);
    QCOMPARE(project.gridData().nx(), 0);

    viewportButton->click();

    QCOMPARE(project.gridData().nx(), 10);
    QCOMPARE(project.gridData().ny(), 10);
    QCOMPARE(project.gridData().nz(), 5);
  }

  void defaultViewRestoresTopLayersAndPreservesProjectHistory() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(5, 3, 2, 1.0, 1.0, 1.0));
    project.markClean();
    MainWindow window;
    auto* view = window.findChild<VTKView*>();
    auto* panel = window.findChild<ViewPanel*>();
    QVERIFY(view && panel);
    view->buildGrid();
    panel->updateLayerRange(view->maxLayerCount());
    auto* direction = panel->findChild<QComboBox*>();
    QVERIFY(direction);
    const int left = direction->findData(static_cast<int>(ViewDirection::Left));
    const int top = direction->findData(static_cast<int>(ViewDirection::Top));
    QVERIFY(left >= 0 && top >= 0);
    direction->setCurrentIndex(left);
    panel->setLayerRange(3, 4);
    QCOMPARE(visibleCellIds(*view).size(), 12);
    direction->setCurrentIndex(top);
    const auto topCells = visibleCellIds(*view);
    QCOMPARE(topCells.size(), 30);
    view->resetCamera();
    auto* renderWindow = view->findChild<QVTKOpenGLNativeWidget*>()->renderWindow();
    auto* camera = renderWindow->GetRenderers()->GetFirstRenderer()->GetActiveCamera();
    const double fittedScale = camera->GetParallelScale();

    direction->setCurrentIndex(left);
    panel->setLayerRange(3, 4);
    camera->Zoom(2.0);
    const int historyCount = project.undoStack()->count();
    const int historyIndex = project.undoStack()->index();
    emit panel->signalDefaultView();
    QCOMPARE(direction->currentIndex(), top);
    QCOMPARE(panel->getMinLayer(), 1);
    QCOMPARE(panel->getMaxLayer(), 2);
    QCOMPARE(visibleCellIds(*view), topCells);
    QCOMPARE(camera->GetParallelScale(), fittedScale);
    QVERIFY(!project.isDirty());
    QCOMPARE(project.undoStack()->count(), historyCount);
    QCOMPARE(project.undoStack()->index(), historyIndex);
  }

  void outputControlShowsOnlyWhereTimeDatIsWritten_data() {
    using T = Model::ModelSettings::SimulationType;
    QTest::addColumn<int>("simulationType");
    QTest::addColumn<bool>("inverse");
    QTest::addColumn<bool>("shown");
    QTest::newRow("steady flow") << int(T::SteadyStateFlow) << false << false;
    QTest::newRow("transient flow") << int(T::TransientFlow) << false << true;
    QTest::newRow("steady flow, transient transport") << int(T::SteadyFlowTransientTransport) << false << true;
    QTest::newRow("transient flow, transient transport")
        << int(T::TransientFlowTransientTransport) << false << true;
    QTest::newRow("inverse transient flow") << int(T::TransientFlow) << true << false;
  }

  void outputControlShowsOnlyWhereTimeDatIsWritten() {
    QFETCH(int, simulationType);
    QFETCH(bool, inverse);
    QFETCH(bool, shown);
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    auto settings = project.modelSettings();
    settings.setSimulationType(static_cast<Model::ModelSettings::SimulationType>(simulationType));
    settings.setModelType(inverse ? Model::ModelSettings::ModelType::Inverse
                                  : Model::ModelSettings::ModelType::Forward);
    project.updateModelSettings(settings);
    QCOMPARE(settings.usesOutputControl(), shown); // the panel, eligibility and time.dat all ask this one rule
    ControlPanel panel;
    QGroupBox* output = nullptr;
    for (auto* group : panel.findChildren<QGroupBox*>())
      if (group->title() == QStringLiteral("Output Control")) output = group;
    QVERIFY(output);
    QCOMPARE(!output->isHidden(), shown);
    for (auto* box : panel.findChildren<QCheckBox*>())
      QVERIFY(box->text() != QStringLiteral("Create LOG File"));
  }

  void wellTableFollowsUndoAndRedo() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    WellPanel panel;
    auto* table = panel.findChild<QTableWidget*>();
    QVERIFY(table);
    Model::WellDefinition well;
    well.setName("W1");
    project.addWell(well);
    QCOMPARE(table->rowCount(), 1);
    project.undoStack()->undo();
    QCOMPARE(table->rowCount(), 0);
    project.undoStack()->redo();
    QCOMPARE(table->rowCount(), 1);
  }

  void outputControlWidgetsWriteToTheProject() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    auto settings = project.modelSettings();
    settings.setSimulationType(Model::ModelSettings::SimulationType::TransientFlow);
    project.updateModelSettings(settings);
    ControlPanel panel;
    QGroupBox* output = nullptr;
    for (auto* group : panel.findChildren<QGroupBox*>())
      if (group->title() == QStringLiteral("Output Control")) output = group;
    QVERIFY(output);
    auto* mode = output->findChild<QComboBox*>();
    auto* interval = output->findChild<QDoubleSpinBox*>();
    QVERIFY(mode && interval);
    QStringList items;
    for (int i = 0; i < mode->count(); ++i) items << mode->itemText(i);
    QCOMPARE(items, (QStringList{"Final Time Only", "Every Interval", "User Specified"}));
    QCOMPARE(mode->currentIndex(), 0);

    mode->setCurrentIndex(1);
    interval->setValue(12.5);
    using M = Model::TimeStepData::OutputMode;
    QCOMPARE(project.timeStepData().outputMode(), M::Interval);
    QCOMPARE(project.timeStepData().outputInterval(), 12.5);
    QVERIFY(project.isDirty());
    mode->setCurrentIndex(2);
    QCOMPARE(project.timeStepData().outputMode(), M::UserSpecified);

    ControlPanel reopened; // the panel shows what the project holds
    for (auto* group : reopened.findChildren<QGroupBox*>())
      if (group->title() == QStringLiteral("Output Control"))
        QCOMPARE(group->findChild<QComboBox*>()->currentIndex(), 2);
  }

  void timeStepsShowForSteadyFlowWithTransientTransport() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    auto settings = project.modelSettings();
    settings.setSimulationType(Model::ModelSettings::SimulationType::SteadyFlowTransientTransport);
    project.updateModelSettings(settings);
    SettingsPanel panel;
    panel.loadSettings();
    QGroupBox* timeGroup = nullptr;
    for (auto* group : panel.findChildren<QGroupBox*>())
      if (group->title() == "Time Steps") timeGroup = group;
    QVERIFY(timeGroup);
    QVERIFY(!timeGroup->isHidden()); // time.dat is written for it, so its fields must be editable
  }

  void solverPreferenceMigration_data() {
    QTest::addColumn<QString>("saved");
    QTest::addColumn<QString>("expected");
    QTest::newRow("fresh") << QString() << QString("Intel MKL");
    QTest::newRow("unknown") << QString("Unknown solver") << QString("Intel MKL");
    QTest::newRow("old-mkl") << QString("Intel Math Kernel Library") << QString("Intel MKL");
    QTest::newRow("old-linpack") << QString("LINPACK DGEFS") << QString("Legacy");
    QTest::newRow("old-dsvdcmp") << QString("Numerical Receipt dsvdcmp") << QString("Legacy");
  }

  void solverPreferenceMigration() {
    QFETCH(QString, saved);
    QFETCH(QString, expected);
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    if (saved.isNull())
      settings.remove("Solver");
    else
      settings.setValue("Solver", saved);
    const auto solverSelector = [](ControlPanel& panel) -> QComboBox* {
      for (auto* group : panel.findChildren<QGroupBox*>()) {
        if (group->title() == QStringLiteral("Linear Solver"))
          return group->findChild<QComboBox*>();
      }
      return nullptr;
    };
    ControlPanel panel;
    auto* solver = solverSelector(panel);
    QVERIFY(solver);
    QCOMPARE(solver->count(), 2);
    QCOMPARE(solver->itemText(0), QString("Intel MKL"));
    QCOMPARE(solver->itemText(1), QString("Legacy"));
    QCOMPARE(solver->currentText(), expected);

    for (const auto& choice : {QString("Legacy"), QString("Intel MKL"), QString("Legacy")}) {
      solver->setCurrentText(choice);
      ControlPanel reopened;
      auto* restored = solverSelector(reopened);
      QVERIFY(restored);
      QCOMPARE(restored->currentText(), choice);
    }

    solver->setCurrentText("Intel MKL");
    QVERIFY(panel.solverBackend() == SolverBackend::Mkl);
    solver->setCurrentText("Legacy");
    QVERIFY(panel.solverBackend() == SolverBackend::Legacy);
  }

  void runFolderOpensWhereTheUserWorks() {
    // Last run folder wins; else the saved project's folder; else Documents, never the app's own directory.
    QCOMPARE(ControlPanel::suggestedRunFolder("D:/runs/a", "C:/proj/m.vsp"), QString("D:/runs/a"));
    QCOMPARE(ControlPanel::suggestedRunFolder({}, "C:/proj/m.vsp"), QString("C:/proj"));
    const auto fallback = ControlPanel::suggestedRunFolder({}, {});
    QVERIFY(!fallback.isEmpty());
    QVERIFY(fallback != QDir::currentPath());
  }

  void runFolderNamesTheFilesARunReplaces() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(Module::filesARunReplaces(dir.path()).isEmpty());
    for (const auto* name : {"vsaft3.con", "output.dat", "notes.txt"}) {
      QFile file(dir.filePath(name));
      QVERIFY(file.open(QIODevice::WriteOnly));
    }
    QCOMPARE(Module::filesARunReplaces(dir.path()), QStringList({"vsaft3.con", "output.dat"}));
    // plot.dat is the other solver output vsaft3.con names.
    QTemporaryDir plotOnly;
    QFile plot(plotOnly.filePath("plot.dat"));
    QVERIFY(plot.open(QIODevice::WriteOnly));
    QCOMPARE(Module::filesARunReplaces(plotOnly.path()), QStringList({"plot.dat"}));
  }

  void gridReplacementUpdatesViewportBeforePanels() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    Model::HardDataPoint point;
    point.hydraulicConductivityX = 1.0;
    project.hardData().addDataPoint(point);
    MainWindow window;
    auto* view = window.findChild<VTKView*>();
    auto* table = window.findChild<HardDataPanel*>()->findChild<QTableWidget*>();
    QVERIFY(view);
    QVERIFY(table);
    view->updateGrid();
    QCOMPARE(visibleCellIds(*view).size(), 1);
    QCOMPARE(table->rowCount(), 1);
    auto* gridPanel = window.findChild<GridPanel*>();
    QVERIFY(gridPanel);
    QVERIFY(QMetaObject::invokeMethod(gridPanel, "onEditXSpacing", Qt::DirectConnection));
    auto* spacingTable = gridPanel->findChild<QTableWidget*>();
    QVERIFY(spacingTable);
    GridRefreshObserver gridRefresh(*spacingTable, *view);
    QList<QList<vtkIdType>> viewportAtPanelRefresh;
    const auto connection = connect(table->model(), &QAbstractItemModel::rowsRemoved, &window,
                                    [&] { viewportAtPanelRefresh.append(visibleCellIds(*view)); });
    const auto disconnectRefresh = qScopeGuard([&] { disconnect(connection); });

    QVERIFY(project.createNewGrid(3, 1, 1, 1.0, 1.0, 1.0));

    QVERIFY(!gridRefresh.observations.isEmpty());
    for (const auto& cells : gridRefresh.observations) QCOMPARE(cells.size(), 3);
    QVERIFY(!viewportAtPanelRefresh.isEmpty());
    for (const auto& cells : viewportAtPanelRefresh) QCOMPARE(cells.size(), 3);
    QCOMPARE(visibleCellIds(*view).size(), 3);
    QVERIFY(hasLabel(window, QString::fromUtf8("3 × 1 × 1")));
  }

  void newProjectClearsDisplayWhenGridDialogCancelled() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    Model::HardDataPoint point;
    point.hydraulicConductivityX = 1.0;
    project.hardData().addDataPoint(point);
    project.markClean();
    MainWindow window;
    auto* hardDataTable = window.findChild<HardDataPanel*>()->findChild<QTableWidget*>();
    QVERIFY(hardDataTable);
    QCOMPARE(hardDataTable->rowCount(), 1);
    auto* view = window.findChild<VTKView*>();
    QVERIFY(view);
    view->updateGrid();
    auto* gridPanel = window.findChild<GridPanel*>();
    QVERIFY(gridPanel);
    QVERIFY(QMetaObject::invokeMethod(gridPanel, "onEditXSpacing", Qt::DirectConnection));
    auto* spacingTable = gridPanel->findChild<QTableWidget*>();
    QVERIFY(spacingTable);
    GridRefreshObserver gridRefresh(*spacingTable, *view);
    QList<QList<vtkIdType>> viewportAtPanelRefresh;
    const auto connection = connect(hardDataTable->model(), &QAbstractItemModel::rowsRemoved, &window,
                                    [&] { viewportAtPanelRefresh.append(visibleCellIds(*view)); });
    const auto disconnectRefresh = qScopeGuard([&] { disconnect(connection); });

    QTimer::singleShot(0, [] {
      if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) dialog->reject();
    });
    QVERIFY(QMetaObject::invokeMethod(&window, "onNewProject", Qt::DirectConnection));

    QVERIFY(!project.gridData().grid() || project.gridData().grid()->GetNumberOfCells() == 0);
    QVERIFY(hasLabel(window, "No grid"));
    QCOMPARE(view->maxLayerCount(), 0);
    QCOMPARE(hardDataTable->rowCount(), 0);
    QVERIFY(!gridRefresh.observations.isEmpty());
    for (const auto& cells : gridRefresh.observations) QVERIFY(cells.isEmpty());
    QVERIFY(!viewportAtPanelRefresh.isEmpty());
    for (const auto& cells : viewportAtPanelRefresh) QVERIFY(cells.isEmpty());
    QVERIFY(!project.isDirty());
  }

  // Hard Data is a property input, so it sits in the Properties tab right under Materials; Edit holds only Undo and Redo.
  void hardDataPanelSitsUnderMaterialsAndEditMenuHasNoEntry() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    QVERIFY(!actionByText(window, "&Hard Data"));
    auto* materials = window.findChild<MaterialsPanel*>();
    auto* hardData = window.findChild<HardDataPanel*>();
    QVERIFY(materials && hardData);
    auto* layout = hardData->parentWidget()->layout();
    QVERIFY(layout);
    int materialsIndex = -1;
    int hardDataIndex = -1;
    for (int i = 0; i < layout->count(); ++i) {
      QWidget* widget = layout->itemAt(i)->widget();
      if (widget == materials) materialsIndex = i;
      if (widget == hardData) hardDataIndex = i;
    }
    QVERIFY(materialsIndex >= 0 && hardDataIndex >= 0);
    QCOMPARE(hardDataIndex, materialsIndex + 1);
  }

  // The sidebar tabs follow the workflow: build the grid, assign properties, then set up the run.
  void sidebarTabsFollowTheWorkflow() {
    Module::ProjectManager::instance().newProject();
    MainWindow window;
    auto* tabs = window.findChild<QTabWidget*>();
    QVERIFY(tabs);
    QStringList names;
    for (int i = 0; i < tabs->count(); ++i) names << tabs->tabText(i);
    QCOMPARE(names, (QStringList{"Grid", "Properties", "Run Setup"}));
    bool hintNamesGridTab = false;
    for (auto* label : window.findChildren<QLabel*>()) {
      if (label->text().contains("No grid yet")) hintNamesGridTab = label->text().contains("Grid tab");
    }
    QVERIFY(hintNamesGridTab);
  }

  // Pressing OK on an edit must keep every measured value, including the ones the dialog does not show
  // (transport properties of a flow-only simulation).
  void editingAHardDataPointKeepsValuesTheDialogHides() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    auto settings = project.modelSettings();
    settings.setModelType(Model::ModelSettings::ModelType::Inverse);
    settings.setSimulationType(Model::ModelSettings::SimulationType::SteadyStateFlow);
    project.updateModelSettings(settings);
    QVERIFY(!settings.hasTransport());
    Model::HardDataPoint point;
    point.value(Model::HydroProperty::Kx) = 2.0;
    point.value(Model::HydroProperty::AlphaX) = 3.0;
    point.value(Model::HydroProperty::Longitudinal) = 4.0;
    point.value(Model::HydroProperty::DistributionCoef) = 5.0;
    QVERIFY(project.hardData().addDataPoint(point) >= 0);
    MainWindow window;
    auto* panel = window.findChild<HardDataPanel*>();
    QVERIFY(panel);
    auto* table = panel->findChild<QTableWidget*>();
    QVERIFY(table);
    table->selectRow(0);

    QTimer::singleShot(0, [] {
      if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) dialog->accept();
    });
    QVERIFY(QMetaObject::invokeMethod(panel, "onEditPoint", Qt::DirectConnection));

    const auto* edited = project.hardData().getDataPoint(0);
    QVERIFY(edited);
    QCOMPARE(edited->value(Model::HydroProperty::Kx), std::optional<double>(2.0));
    QCOMPARE(edited->value(Model::HydroProperty::AlphaX), std::optional<double>(3.0));
    QCOMPARE(edited->value(Model::HydroProperty::Longitudinal), std::optional<double>(4.0));
    QCOMPARE(edited->value(Model::HydroProperty::DistributionCoef), std::optional<double>(5.0));
  }

  // Accepting the edit dialog untouched must not round or clamp values to the spin boxes.
  void editingAHardDataPointKeepsValuesTheSpinBoxesCannotShow() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    auto settings = project.modelSettings();
    settings.setModelType(Model::ModelSettings::ModelType::Inverse);
    project.updateModelSettings(settings);
    Model::HardDataPoint point;
    point.x = 0.125;
    point.value(Model::HydroProperty::Kx) = 1e-8;
    point.value(Model::HydroProperty::Ky) = 2e6;
    point.value(Model::HydroProperty::Porosity) = 0.3456;
    QVERIFY(project.hardData().addDataPoint(point) >= 0);
    MainWindow window;
    auto* panel = window.findChild<HardDataPanel*>();
    QVERIFY(panel);
    auto* table = panel->findChild<QTableWidget*>();
    QVERIFY(table);
    table->selectRow(0);

    QTimer::singleShot(0, [] {
      if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) dialog->accept();
    });
    QVERIFY(QMetaObject::invokeMethod(panel, "onEditPoint", Qt::DirectConnection));

    const auto* edited = project.hardData().getDataPoint(0);
    QVERIFY(edited);
    QCOMPARE(edited->x, 0.125);
    QCOMPARE(edited->value(Model::HydroProperty::Kx), std::optional<double>(1e-8));
    QCOMPARE(edited->value(Model::HydroProperty::Ky), std::optional<double>(2e6));
    QCOMPARE(edited->value(Model::HydroProperty::Porosity), std::optional<double>(0.3456));
  }

  // A value the user types must be saved even when it equals what the spin box showed, e.g. 0.346 for a
  // stored 0.3456, and a value above the spin box's maximum is clamped, so only a typed value can fix it.
  void editingAHardDataPointStoresValuesTheUserTypes() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    auto settings = project.modelSettings();
    settings.setModelType(Model::ModelSettings::ModelType::Inverse);
    project.updateModelSettings(settings);
    Model::HardDataPoint point;
    point.x = 0.125;
    point.value(Model::HydroProperty::Ky) = 2e6;
    point.value(Model::HydroProperty::Porosity) = 0.3456;
    QVERIFY(project.hardData().addDataPoint(point) >= 0);
    MainWindow window;
    auto* panel = window.findChild<HardDataPanel*>();
    QVERIFY(panel);
    auto* table = panel->findChild<QTableWidget*>();
    QVERIFY(table);
    table->selectRow(0);

    // Spin boxes are found by object name: coordinateX, and property<enum value> for each property.
    QTimer::singleShot(0, [] {
      auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
      if (!dialog) return;
      const auto property = [dialog](Model::HydroProperty p) {
        return dialog->findChild<QDoubleSpinBox*>(QString("property%1").arg(static_cast<int>(p)));
      };
      // Type over each field, so the edit is what a user does: X stored 0.125 shows as 0.13,
      // Ky stored 2e6 is clamped to the 1e6 maximum, Porosity stored 0.3456 shows as 0.346.
      for (const auto& [spin, text] : {std::pair{dialog->findChild<QDoubleSpinBox*>("coordinateX"), "0.13"},
                                       std::pair{property(Model::HydroProperty::Ky), "1000000"},
                                       std::pair{property(Model::HydroProperty::Porosity), "0.346"}}) {
        if (!spin) {  // close the dialog so the compare below fails instead of the test hanging
          dialog->reject();
          return;
        }
        auto* editor = spin->findChild<QLineEdit*>();
        editor->selectAll();
        QTest::keyClicks(editor, text);
      }
      dialog->accept();
    });
    QVERIFY(QMetaObject::invokeMethod(panel, "onEditPoint", Qt::DirectConnection));

    const auto* edited = project.hardData().getDataPoint(0);
    QVERIFY(edited);
    QCOMPARE(edited->x, 0.13);
    QCOMPARE(edited->value(Model::HydroProperty::Ky), std::optional<double>(1e6));
    QCOMPARE(edited->value(Model::HydroProperty::Porosity), std::optional<double>(0.346));
  }

  // A value the user changes with the spin arrows, keys or wheel is saved. Stepping sets the spin box
  // without emitting textChanged on its editor, so the edit must be detected another way.
  void editingAHardDataPointStoresValuesTheUserSteps() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    auto settings = project.modelSettings();
    settings.setModelType(Model::ModelSettings::ModelType::Inverse);
    project.updateModelSettings(settings);
    Model::HardDataPoint point;
    point.x = 0.125;
    point.value(Model::HydroProperty::Porosity) = 0.3;
    QVERIFY(project.hardData().addDataPoint(point) >= 0);
    MainWindow window;
    auto* panel = window.findChild<HardDataPanel*>();
    QVERIFY(panel);
    auto* table = panel->findChild<QTableWidget*>();
    QVERIFY(table);
    table->selectRow(0);

    // Spin boxes are found by object name: coordinateX, and property<enum value> for each property.
    QTimer::singleShot(0, [] {
      auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
      if (!dialog) return;
      auto* porosity = dialog->findChild<QDoubleSpinBox*>(QString("property%1").arg(static_cast<int>(Model::HydroProperty::Porosity)));
      porosity->setSingleStep(0.1);
      porosity->stepUp();
      dialog->accept();
    });
    QVERIFY(QMetaObject::invokeMethod(panel, "onEditPoint", Qt::DirectConnection));

    const auto* edited = project.hardData().getDataPoint(0);
    QVERIFY(edited);
    QCOMPARE(edited->x, 0.125);
    QCOMPARE(edited->value(Model::HydroProperty::Porosity), std::optional<double>(0.4));
  }

  // A property ticked in the add dialog without typing a value must store the catalogue default.
  void hardDataDialogStartsFromCatalogueDefaults() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    auto settings = project.modelSettings();
    settings.setModelType(Model::ModelSettings::ModelType::Inverse);
    settings.setSimulationType(Model::ModelSettings::SimulationType::SteadyFlowTransientTransport);
    project.updateModelSettings(settings);
    QVERIFY(settings.hasTransport());
    MainWindow window;
    auto* panel = window.findChild<HardDataPanel*>();
    QVERIFY(panel);

    QTimer::singleShot(0, [] {
      auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
      if (!dialog) return;
      for (auto* box : dialog->findChildren<QCheckBox*>()) box->setChecked(true);
      dialog->accept();
    });
    QVERIFY(QMetaObject::invokeMethod(panel, "onAddPoint", Qt::DirectConnection));

    const auto* added = project.hardData().getDataPoint(0);
    QVERIFY(added);
    const Model::HydroPropertySet catalogue;
    for (const auto property : Model::allHydroProperties()) {
      QVERIFY2(added->value(property).has_value(), Model::hydroPropertyToString(property).c_str());
      QVERIFY2(qFuzzyCompare(*added->value(property), catalogue[property].mean),
               Model::hydroPropertyToString(property).c_str());
    }
  }

  // Opening a project must show the Hard Data panel for an Inverse model and hide it for a Forward one,
  // the same as a Settings edit does.
  void openingProjectsRefreshesHardDataPanelVisibility() {
    QTemporaryDir files;
    QVERIFY(files.isValid());
    const QString inversePath = files.filePath("inverse.vsp");
    const QString forwardPath = files.filePath("forward.vsp");
    auto& project = Module::ProjectManager::instance();
    for (const auto type : {Model::ModelSettings::ModelType::Inverse, Model::ModelSettings::ModelType::Forward}) {
      project.newProject();
      QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
      auto settings = project.modelSettings();
      settings.setModelType(type);
      project.updateModelSettings(settings);
      const bool inverse = type == Model::ModelSettings::ModelType::Inverse;
      QVERIFY(Module::saveProjectFile(inverse ? inversePath : forwardPath, {}).ok());
    }
    project.newProject(); // Forward: the panel starts hidden
    project.markClean();
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    settings.setValue("Files/recentFileList", QStringList{inversePath, forwardPath});
    settings.sync();
    MainWindow window;
    auto* panel = window.findChild<HardDataPanel*>();
    QVERIFY(panel);
    QVERIFY(panel->isHidden());

    auto* openInverse = recentAction(window, inversePath);
    QVERIFY(openInverse);
    openInverse->trigger();
    QVERIFY(project.modelSettings().isInverse());
    QVERIFY(!panel->isHidden());

    auto* openForward = recentAction(window, forwardPath);
    QVERIFY(openForward);
    openForward->trigger();
    QVERIFY(!project.modelSettings().isInverse());
    QVERIFY(panel->isHidden());
  }

  void recentProjectLoadReplacesDisplayAndFailedLoadKeepsIt() {
    QTemporaryDir files;
    QVERIFY(files.isValid());
    const QString validPath = files.filePath("loaded.vsp");
    const QString missingPath = files.filePath("missing.vsp");
    const QString emptyPath = files.filePath("empty.vsp");
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(Module::saveProjectFile(emptyPath, {}).ok());
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    ProjectViewState savedView;
    savedView.viewDirection = static_cast<qint32>(ViewDirection::Left);
    savedView.minLayer = 2;
    savedView.maxLayer = 3;
    savedView.showEdges = 1;
    QVERIFY(Module::saveProjectFile(validPath, savedView.toBytes()).ok());
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    Model::HardDataPoint point;
    point.x = 7.0;
    point.hydraulicConductivityX = 1.0;
    project.hardData().addDataPoint(point);
    project.markClean();
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    settings.setValue("Files/recentFileList", QStringList{validPath, missingPath, emptyPath});
    settings.sync();
    MainWindow window;
    auto* hardDataTable = window.findChild<HardDataPanel*>()->findChild<QTableWidget*>();
    QVERIFY(hardDataTable);
    QCOMPARE(hardDataTable->rowCount(), 1);
    auto* view = window.findChild<VTKView*>();
    QVERIFY(view);
    auto* gridPanel = window.findChild<GridPanel*>();
    QVERIFY(gridPanel);
    QVERIFY(QMetaObject::invokeMethod(gridPanel, "onEditXSpacing", Qt::DirectConnection));
    auto* spacingTable = gridPanel->findChild<QTableWidget*>();
    QVERIFY(spacingTable);
    GridRefreshObserver gridRefresh(*spacingTable, *view);
    QList<QList<vtkIdType>> viewportAtPanelRefresh;
    const auto connection = connect(hardDataTable->model(), &QAbstractItemModel::rowsRemoved, &window,
                                    [&] { viewportAtPanelRefresh.append(visibleCellIds(*view)); });
    const auto disconnectRefresh = qScopeGuard([&] { disconnect(connection); });

    auto* load = recentAction(window, validPath);
    QVERIFY(load);
    load->trigger();
    QVERIFY(hasLabel(window, QString::fromUtf8("2 × 1 × 3")));
    QCOMPARE(hardDataTable->rowCount(), 0);
    QVERIFY(!gridRefresh.observations.isEmpty());
    for (const auto& cells : gridRefresh.observations) QCOMPARE(cells.size(), 6);
    QVERIFY(!viewportAtPanelRefresh.isEmpty());
    for (const auto& cells : viewportAtPanelRefresh) QCOMPARE(cells.size(), 6);
    QCOMPARE(view->maxLayerCount(), 2);
    QCOMPARE(visibleCellIds(*view), (QList<vtkIdType>{1, 3, 5}));
    auto* panel = window.findChild<ViewPanel*>();
    QVERIFY(panel);
    QCOMPARE(panel->getMinLayer(), 2);
    QCOMPARE(panel->getMaxLayer(), 2);
    QVERIFY(panel->getShowCellBoundaries());
    QVERIFY(!project.isDirty());

    project.hardData().addDataPoint(point);
    QCOMPARE(hardDataTable->rowCount(), 1);
    auto* missing = recentAction(window, missingPath);
    QVERIFY(missing);
    QTimer::singleShot(0, [] {
      if (auto* dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
        QTimer::singleShot(0, [] {
          if (auto* error = qobject_cast<QDialog*>(QApplication::activeModalWidget())) error->accept();
        });
        if (auto* discard = dialog->button(QMessageBox::Discard)) discard->click();
      }
    });
    missing->trigger();
    QVERIFY(hasLabel(window, QString::fromUtf8("2 × 1 × 3")));
    QCOMPARE(project.gridData().nx(), 2);
    QCOMPARE(hardDataTable->rowCount(), 1);
    QVERIFY(project.isDirty());
    project.markClean();

    auto* empty = recentAction(window, emptyPath);
    QVERIFY(empty);
    viewportAtPanelRefresh.clear();
    gridRefresh.observations.clear();
    empty->trigger();
    QVERIFY(hasLabel(window, "No grid"));
    QCOMPARE(window.findChild<VTKView*>()->maxLayerCount(), 0);
    QCOMPARE(hardDataTable->rowCount(), 0);
    QVERIFY(!gridRefresh.observations.isEmpty());
    for (const auto& cells : gridRefresh.observations) QVERIFY(cells.isEmpty());
    QVERIFY(!viewportAtPanelRefresh.isEmpty());
    for (const auto& cells : viewportAtPanelRefresh) QVERIFY(cells.isEmpty());
    QVERIFY(!project.isDirty());
  }

  void editDuringLoadRefreshRemainsDirty() {
    QTemporaryDir files;
    QVERIFY(files.isValid());
    const QString path = files.filePath("refresh.vsp");
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    settings.setValue("Files/recentFileList", QStringList{path});
    settings.sync();
    MainWindow window;
    auto* panel = window.findChild<StressPanel*>();
    QVERIFY(panel);
    bool edited = false;
    connect(&project, &Module::ProjectManager::projectReplaced, &window, [&] {
      if (!edited) {
        edited = true;
        Model::HardDataPoint point;
        point.x = 42.0;
        project.hardData().addDataPoint(point);
      }
    });
    auto* load = recentAction(window, path);
    QVERIFY(load);
    load->trigger();
    QVERIFY(edited);
    QCOMPARE(project.hardData().count(), 1);
    QVERIFY(project.isDirty());
  }

  // Only a change of the current stress announces "Current stress: ..."; editing one does not.
  void currentStressIsAnnouncedOncePerChange() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    MainWindow window;
    auto* panel = window.findChild<StressPanel*>();
    QVERIFY(panel);
    auto* table = panel->findChild<QTableWidget*>();
    QVERIFY(table);
    Model::Stress second;
    second.name = "Second";
    project.addStress(second);
    QCOMPARE(table->rowCount(), 2);
    QCOMPARE(table->currentRow(), 0);

    int announcements = 0;
    connect(window.statusBar(), &QStatusBar::messageChanged, &window, [&](const QString& message) {
      if (message.startsWith("Current stress:")) ++announcements;
    });

    table->selectRow(1);  // a different stress
    QCOMPARE(announcements, 1);
    announcements = 0;
    table->selectRow(1);  // the same stress again
    QCOMPARE(announcements, 0);

    Model::WellDefinition well;
    well.setName("W1");
    const int wellId = project.addWell(well);
    well.setName("W2");
    project.addWell(well);
    Model::Stress edited = *project.stressData().getCurrentStress();
    Model::WellStressAssignment assignment;
    assignment.setWellId(wellId);
    assignment.enablePumping();
    edited.wellAssignments[wellId] = assignment;
    announcements = 0;
    project.updateStress(edited.id, edited);
    QCOMPARE(announcements, 0);
    // The legend follows: one well pumps and one is not assigned, so two category counts read "(1)"
    int ones = 0;
    for (const auto* label : window.findChildren<QLabel*>()) ones += label->text() == "(1)";
    QCOMPARE(ones, 2);
  }
  void openingRepairedProject_data() {
    QTest::addColumn<QString>("check");
    QTest::newRow("details") << QString("details");
    QTest::newRow("save") << QString("save");
    QTest::newRow("copy") << QString("copy");
  }

  void openingRepairedProject() {
    QFETCH(QString, check);
    QTemporaryDir files;
    QVERIFY(files.isValid());
    const QString path = files.filePath("well-repairs.vsp");
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    auto* stress = project.stressData().getStress(project.stressData().getCurrentStressId());
    constexpr int repairCount = 51;
    int firstWell = -1;
    int measuredWell = -1;
    const int firstStress = stress->id;
    int secondStress = -1;
    for (int i = 1; i <= repairCount; ++i) {
      Model::WellDefinition well;
      well.setName("Repair well " + std::to_string(check == "details" && i == repairCount ? 1 : i));
      const int id = project.addWell(well);
      QVERIFY(id >= 0);
      if (i == 1) firstWell = id;
      auto& assignment = stress->wellAssignments[id];
      assignment.setWellId(id);
      assignment.setPumpingRates({{123.0, -456.0}});
      if (i == repairCount) {
        Model::WellStressAssignment::series()[2].write(assignment, {{1.0, 42.0}});
        measuredWell = id;
      }
    }
    if (check == "details") {
      Model::Stress namesake;
      namesake.name = stress->name;
      namesake.assignWell(firstWell, stress->wellAssignments.at(firstWell));
      secondStress = project.addStress(namesake);
      QVERIFY(secondStress >= 0);
    }
    const int totalRepairs = repairCount + (secondStress >= 0 ? 1 : 0);
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    const auto record = [](double time, double value) {
      QByteArray bytes;
      QDataStream stream(&bytes, QIODevice::WriteOnly);
      stream << time << value;
      return bytes;
    };
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    auto bytes = file.readAll();
    file.close();
    const auto original = record(123.0, -456.0);
    QCOMPARE(bytes.count(original), totalRepairs);
    bytes.replace(original, record(-123.0, -456.0));
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    QCOMPARE(file.write(bytes), bytes.size());
    file.close();
    project.newProject();
    MainWindow window;
    QAction* save = nullptr;
    for (auto* action : window.findChildren<QAction*>()) {
      if (action->shortcut() == QKeySequence(QKeySequence::Save)) save = action;
    }
    QVERIFY(save);
    QVERIFY(!save->isEnabled());

    QStringList pages;
    bool sawRepairDialog = false;
    QTimer dismissDialog;
    dismissDialog.setSingleShot(true);
    connect(&dismissDialog, &QTimer::timeout, &window, [&] {
      auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
      if (!dialog || dialog->parentWidget() != &window) return;
      auto* details = dialog->findChild<QPlainTextEdit*>();
      auto* page = dialog->findChild<QSpinBox*>();
      sawRepairDialog = details && page;
      if (sawRepairDialog && check == "details") {
        for (int number = page->minimum(); number <= page->maximum(); ++number) {
          page->setValue(number);
          pages.append(details->toPlainText());
        }
      }
      dialog->accept();
    });
    dismissDialog.start(0);
    QVERIFY(QMetaObject::invokeMethod(&window, "openProjectFile", Qt::DirectConnection, Q_ARG(QString, path)));
    dismissDialog.stop();
    QVERIFY2(sawRepairDialog, "Expected the well series repair dialog");
    QVERIFY(window.windowTitle().contains("well-repairs"));

    if (check == "details") {
      QVERIFY(pages.size() > 1);
      const auto details = pages.join('\n');
      const auto repairLabel = [](int wellId, int stressId) {
        return QString("Well 'Repair well 1' (ID %1) in stress 'Stress01' (ID %2)").arg(wellId).arg(stressId);
      };
      QVERIFY(details.contains(repairLabel(firstWell, firstStress)));
      QVERIFY(details.contains(repairLabel(measuredWell, firstStress)));
      QVERIFY(details.contains(repairLabel(firstWell, secondStress)));
      QCOMPARE(details.count("Pumping Rates"), totalRepairs);
    } else if (check == "save") {
      QVERIFY(save->isEnabled());
    } else {
      auto* panel = window.findChild<StressPanel*>();
      QVERIFY(panel);
      auto* table = panel->findChild<QTableWidget*>();
      QVERIFY(table);
      table->selectRow(0);
      for (auto* button : panel->findChildren<QPushButton*>()) {
        if (button->text() == "Copy") button->click();
      }
      const auto& stresses = project.stressData().getAllStresses();
      QCOMPARE(stresses.size(), size_t{2});
      QCOMPARE(stresses.back().name, stresses.front().name + " (Copy)");
      const auto& assignment = stresses.back().wellAssignments.at(measuredWell);
      QVERIFY(!assignment.hasFunction());
      QCOMPARE(assignment.measuredHeads().size(), size_t{1});
      QCOMPARE(assignment.measuredHeads().front().value, 42.0);
    }
  }

  // A replace draws the 3D wells once: the viewport redraw in updateGrid covers the stress change that follows.
  void openingProjectDrawsWellsOnce() {
    // Cases: with/without grid, and a file saved with stresses but none selected (the replace selects the first)
    for (const int mode : {0, 1, 2}) {
      const bool withGrid = mode != 1;
      const bool noCurrent = mode == 2;
      QTemporaryDir files;
      QVERIFY(files.isValid());
      const QString path = files.filePath("wells.vsp");
      auto& project = Module::ProjectManager::instance();
      project.newProject();
      if (withGrid) QVERIFY(project.createNewGrid(2, 2, 2, 1.0, 1.0, 1.0));
      Model::WellDefinition well;
      well.setName("W1");
      const int wellId = project.addWell(well);
      Model::Stress edited = *project.stressData().getCurrentStress();
      Model::WellStressAssignment assignment;
      assignment.setWellId(wellId);
      assignment.enablePumping();
      edited.wellAssignments[wellId] = assignment;
      project.updateStress(edited.id, edited);
      if (noCurrent) project.stressData().setCurrentStress(-1);
      QVERIFY(Module::saveProjectFile(path, {}).ok());
      project.newProject();
      QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
      settings.setValue("Files/recentFileList", QStringList{path});
      settings.sync();
      MainWindow window;
      auto* view = window.findChild<VTKView*>();
      QVERIFY(view);
      auto* load = recentAction(window, path);
      QVERIFY(load);
      const int before = view->wellDrawCount();
      load->trigger();
      QVERIFY2(project.wellData().getAllWells().size() == 1, "the well was not loaded");
      QCOMPARE(view->wellDrawCount() - before, 1);
      // The single draw used the stress the replace selected: the well is drawn as pumping, not as not assigned
      auto* pumpingCount = window.findChild<QLabel*>("legend-count-Pumping");
      QVERIFY(pumpingCount);
      QCOMPARE(pumpingCount->text(), QString("(1)"));
      auto* stressPanel = window.findChild<StressPanel*>();
      QVERIFY(stressPanel);
      auto* stressTable = stressPanel->findChild<QTableWidget*>();
      QVERIFY(stressTable);
      QCOMPARE(stressTable->rowCount(), 1);
      QVERIFY(stressTable->item(0, 1));
      QCOMPARE(stressTable->item(0, 1)->text(), QString("Stress01"));
      bool foundSummary = false;
      for (const auto* label : stressPanel->findChildren<QLabel*>())
        foundSummary |= label->text() == QString::fromUtf8("Stress01 · 0 boundary-condition nodes assigned");
      QVERIFY(foundSummary);
    }
  }
  // Regression: opening a project with no grid enabled Run and Save As; both follow the grid.
  void openingGridlessProjectDisablesRunAndSaveAs() {
    QTemporaryDir files;
    QVERIFY(files.isValid());
    const QString path = files.filePath("gridless.vsp");
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(Module::saveProjectFile(path, {}).ok());
    project.newProject();
    MainWindow window;
    const auto action = [&](const QString& statusTip) -> QAction* {
      for (auto* candidate : window.findChildren<QAction*>())
        if (candidate->statusTip() == statusTip) return candidate;
      return nullptr;
    };
    QAction* run = action("Run groundwater flow simulation");
    QAction* saveAs = action("Save project under a new name");
    QVERIFY(run);
    QVERIFY(saveAs);

    QVERIFY(QMetaObject::invokeMethod(&window, "openProjectFile", Qt::DirectConnection, Q_ARG(QString, path)));
    QVERIFY(window.windowTitle().contains("gridless"));
    QCOMPARE(project.gridData().nx(), 0);
    QVERIFY(!run->isEnabled());
    QVERIFY(!saveAs->isEnabled());
  }
  // A disabled toolbar button must say what it is waiting for.
  void runToolTipSaysWhyItIsDisabled() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    for (const bool withGrid : {false, true}) {
      if (withGrid) QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
      MainWindow window;
      QAction* run = actionByText(window, "&Run Simulation");
      QVERIFY(run);
      QCOMPARE(run->isEnabled(), withGrid);
      QCOMPARE(run->toolTip().contains("grid", Qt::CaseInsensitive), !withGrid);
    }
  }
  // Regression: the toolbar built its own Save and Save As actions, so they ignored the grid and dirty rules.
  void toolbarSaveButtonsFollowTheMenuRules() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    MainWindow window;
    QAction* save = nullptr;
    QAction* saveAs = nullptr;
    for (auto* toolbar : window.findChildren<QToolBar*>())
      for (auto* action : toolbar->actions()) {
        const QString text = QString(action->text()).remove('&');
        if (text == "Save") save = action;
        if (text.startsWith("Save As")) saveAs = action;
      }
    QVERIFY(save);
    QVERIFY(saveAs);
    QVERIFY(!save->isEnabled()); // clean project, no file
    QVERIFY(saveAs->isEnabled()); // grid loaded
    // A dirty project without a file cannot Save; the tooltip points to Save As.
    QVERIFY(save->toolTip().contains("Save As"));
    QCOMPARE(saveAs->toolTip(), QStringLiteral("Save project under a new name"));
  }
};

QTEST_MAIN(TstProjectWorkflow)
#include "tst_project_workflow.moc"
