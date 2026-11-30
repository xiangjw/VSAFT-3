#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkActorCollection.h>
#include <vtkCellData.h>
#include <vtkDataSetMapper.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkMapper.h>
#include <vtkPointData.h>
#include <vtkRenderer.h>
#include <vtkRendererCollection.h>
#include "VTKView.h"
#include "BoundaryConditionData.h"
#include "StressData.h"
#include "GridData.h"
#include "ProjectManager.h"
#include "ProjectFile.h"
#include "Stress.h"
#include "WellDefinition.h"
#include "WellVisualizer.h"

namespace {
vtkRenderer* rendererFor(VTKView& view) {
  auto* widget = view.findChild<QVTKOpenGLNativeWidget*>();
  return widget ? widget->renderWindow()->GetRenderers()->GetFirstRenderer() : nullptr;
}

vtkActor* boundaryActor(vtkRenderer* renderer) {
  auto* actors = renderer->GetActors();
  actors->InitTraversal();
  while (auto* actor = actors->GetNextActor()) {
    auto* mapper = actor->GetMapper();
    if (!mapper) continue;
    mapper->Update();
    auto* data = mapper->GetInput();
    if (data && data->GetPointData()->GetArray("Colors")) return actor;
  }
  return nullptr;
}
}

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

  void layerFilterDisplaysOriginalCell() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 3, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    view.setVisibleLayerRange(2, 2);

    auto* renderer = rendererFor(view);
    QVERIFY(renderer);
    auto* actors = renderer->GetActors();
    actors->InitTraversal();
    vtkDataSet* displayed = nullptr;
    while (auto* actor = actors->GetNextActor()) {
      if (auto* mapper = vtkDataSetMapper::SafeDownCast(actor->GetMapper())) {
        mapper->Update();
        displayed = mapper->GetInput();
      }
    }
    QVERIFY(displayed);
    QCOMPARE(displayed->GetNumberOfCells(), 1);
    auto* ids = displayed->GetCellData()->GetArray("FullGridCellIds");
    QVERIFY(ids);
    QCOMPARE(ids->GetTuple1(0), 1.0);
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

  void clearingGridRemovesDisplayedGeometry() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    auto* renderer = rendererFor(view);
    QVERIFY(renderer);
    QVERIFY(renderer->GetActors()->GetNumberOfItems() > 0);

    project.newProject();
    view.updateGrid();

    QCOMPARE(renderer->GetActors()->GetNumberOfItems(), 0);
  }

  void loadingProjectReplacesDisplayedGeometry() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 4.0, 1.0, 1.0));
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const auto path = directory.filePath("grid.vsp");
    QVERIFY(Module::saveProjectFile(path, {}).ok());

    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    auto* renderer = rendererFor(view);
    QVERIFY(renderer);
    double before[6];
    renderer->ComputeVisiblePropBounds(before);

    QVERIFY(Module::loadProjectFile(path).ok());
    view.updateGrid();

    double after[6];
    renderer->ComputeVisiblePropBounds(after);
    QVERIFY(after[1] > before[1] + 2.0);
  }

  void gridRefreshMovesBoundaryOverlayAndResizesWells() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 2.0, 1.0));
    const int bc = project.addBC(Model::BoundaryCondition("head", Model::BCType::Head));
    const int stress = project.addStress(Model::Stress());
    project.stressData().setCurrentStress(stress);
    QVERIFY(project.assignBCToNodes(bc, {1}));
    Model::WellDefinition well;
    well.setName("Well");
    const int wellId = project.addWell(well);
    QVERIFY(wellId >= 0);

    VTKView view(nullptr);
    view.buildGrid();
    view.onBoundaryConditionsModified();
    auto* renderer = rendererFor(view);
    QVERIFY(renderer);
    auto* bcActor = boundaryActor(renderer);
    QVERIFY(bcActor);
    double before[6];
    bcActor->GetBounds(before);
    auto* actors = renderer->GetActors();
    actors->InitTraversal();
    vtkActor* wellActor = nullptr;
    while (auto* actor = actors->GetNextActor()) {
      if (view.getWellVisualizer().getWellIdFromActor(actor) == wellId) wellActor = actor;
    }
    QVERIFY(wellActor);
    double wellBefore[6];
    wellActor->GetBounds(wellBefore);

    QVERIFY(project.setGridSpacing('X', {2.0}));
    view.updateGrid(true);

    bcActor = boundaryActor(renderer);
    QVERIFY(bcActor);
    double after[6];
    bcActor->GetBounds(after);
    QVERIFY((after[0] + after[1]) / 2.0 > (before[0] + before[1]) / 2.0 + 0.9);
    actors->InitTraversal();
    wellActor = nullptr;
    while (auto* actor = actors->GetNextActor()) {
      if (view.getWellVisualizer().getWellIdFromActor(actor) == wellId) wellActor = actor;
    }
    QVERIFY(wellActor);
    double wellAfter[6];
    wellActor->GetBounds(wellAfter);
    QVERIFY(wellAfter[1] - wellAfter[0] > wellBefore[1] - wellBefore[0]);
  }
};

QTEST_MAIN(TstVtkView)
#include "tst_vtk_view.moc"
