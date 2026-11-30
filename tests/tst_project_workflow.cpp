#include <QtTest/QtTest>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QLabel>
#include <QMessageBox>
#include <QAbstractButton>
#include <QSettings>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <vtkUnstructuredGrid.h>
#include "GridData.h"
#include "HardData.h"
#include "HardDataPanel.h"
#include "MainWindow.h"
#include "ProjectFile.h"
#include "ProjectManager.h"
#include "ProjectViewState.h"
#include "SelectionAssign.h"
#include "StressPanel.h"
#include "StressData.h"
#include "VTKView.h"
#include "ViewPanel.h"
#include "ViewStateIO.h"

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

  void missingStressReportsFailureForAssignmentAndRemoval() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    VTKView view(nullptr);
    project.stressData().setCurrentStress(-1);
    project.markClean();
    for (const int bc : {1, -1}) {
      QTimer::singleShot(0, [] {
        if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) dialog->accept();
      });
      QVERIFY(SelectionAssign::boundaryCondition(&view, bc, false, &view).message.isEmpty());
      QVERIFY(!project.isDirty());
    }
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

    QTimer::singleShot(0, [] {
      if (auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget())) dialog->reject();
    });
    QVERIFY(QMetaObject::invokeMethod(&window, "onNewProject", Qt::DirectConnection));

    QVERIFY(!project.gridData().grid() || project.gridData().grid()->GetNumberOfCells() == 0);
    QVERIFY(hasLabel(window, "No grid"));
    QCOMPARE(view->maxLayerCount(), 0);
    QCOMPARE(hardDataTable->rowCount(), 0);
    QVERIFY(!project.isDirty());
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

    auto* load = recentAction(window, validPath);
    QVERIFY(load);
    load->trigger();
    QVERIFY(hasLabel(window, QString::fromUtf8("2 × 1 × 3")));
    QCOMPARE(hardDataTable->rowCount(), 0);
    QCOMPARE(window.findChild<VTKView*>()->maxLayerCount(), 2);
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
    empty->trigger();
    QVERIFY(hasLabel(window, "No grid"));
    QCOMPARE(window.findChild<VTKView*>()->maxLayerCount(), 0);
    QCOMPARE(hardDataTable->rowCount(), 0);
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
    connect(panel, &StressPanel::signalCurrentStressChanged, &window, [&](int) {
      if (!edited && project.projectFilename() == path.toStdString()) {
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
};

QTEST_MAIN(TstProjectWorkflow)
#include "tst_project_workflow.moc"
