#include <QtTest/QtTest>
#include "VTKView.h"
#include "GridData.h"
#include "ProjectManager.h"

class TstVtkView : public QObject {
  Q_OBJECT
private slots:
  void buildingViewPreservesProjectGridAndProperties() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    project.setCellProperty(1, Model::HydroProperty::Kx, 0.125);
    auto* originalGrid = project.gridData().grid();
    QVERIFY(originalGrid);

    VTKView view(nullptr);
    view.buildGrid();

    QCOMPARE(project.gridData().grid(), originalGrid);
    QCOMPARE(project.getCellProperty(1, Model::HydroProperty::Kx), 0.125);
    QCOMPARE(view.maxLayerCount(), 1);
  }

  void replacingGridCancelsPolygonAndShowsNewLayers() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    view.enableCellPicking();
    QVERIFY(view.enablePolygonSelection());

    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 3, 1.0, 1.0, 1.0));
    view.updateGrid();

    QVERIFY(view.getPickingMode() != SelectionMode::Polygon);
    QCOMPARE(view.maxLayerCount(), 3);
  }

  void visibilityRefreshPreservesPropertyRangeAndCamera() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 3, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    view.setViewMode(VTKView::ViewMode::Property, Model::HydroProperty::Kx);
    view.setPropertyVisualizationRange(Model::HydroProperty::Kx, 0.1, 0.8, false);
    QVector3D position, focal, up;
    double distance;
    view.getCameraProperties(position, focal, up, distance);

    view.setVisibleLayerRange(2, 2);

    QCOMPARE(view.getCurrentViewMode(), VTKView::ViewMode::Property);
    QCOMPARE(view.getCurrentPropertyMin(), 0.1);
    QCOMPARE(view.getCurrentPropertyMax(), 0.8);
    QVector3D updatedPosition, updatedFocal, updatedUp;
    double updatedDistance;
    view.getCameraProperties(updatedPosition, updatedFocal, updatedUp, updatedDistance);
    QCOMPARE(updatedPosition, position);
    QCOMPARE(updatedFocal, focal);
    QCOMPARE(updatedUp, up);
    QCOMPARE(updatedDistance, distance);
  }

  void gridRefreshFollowsRefinementUndoAndRedo() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();

    QVERIFY(project.refineGridCells('Z', 0, 0, 2));
    view.updateGrid();
    QCOMPARE(view.maxLayerCount(), 2);
    QVERIFY(project.undoStack()->undo());
    view.updateGrid();
    QCOMPARE(view.maxLayerCount(), 1);
    QVERIFY(project.undoStack()->redo());
    view.updateGrid();
    QCOMPARE(view.maxLayerCount(), 2);
  }
};

QTEST_MAIN(TstVtkView)
#include "tst_vtk_view.moc"
