#include <QtTest/QtTest>
#include "GridAxisEdit.h"
#include <QTemporaryDir>
#include <QBuffer>
#include <QDataStream>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkActorCollection.h>
#include <vtkActor2DCollection.h>
#include <vtkCamera.h>
#include <vtkCell.h>
#include <vtkCellData.h>
#include <vtkCommand.h>
#include <vtkDataSetMapper.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkIdTypeArray.h>
#include <vtkMapper.h>
#include <vtkPointData.h>
#include <vtkPolyData.h>
#include <vtkIntArray.h>
#include <vtkUnstructuredGrid.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkRendererCollection.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkScalarBarActor.h>
#include "VTKView.h"
#include "Hover.h"
#include "BoundaryConditionData.h"
#include "StressData.h"
#include "GridData.h"
#include "CellEdit.h"
#include "ProjectManager.h"
#include "ProjectFile.h"
#include "Stress.h"
#include "WellDefinition.h"
#include "WellVisualizer.h"
#include "LegendPanel.h"
#include "ProjectViewState.h"
#include "ViewStateIO.h"
#include "ViewSettingsFile.h"
#include "ViewPanel.h"

namespace {
vtkRenderer* rendererFor(VTKView& view) {
  auto* widget = view.findChild<QVTKOpenGLNativeWidget*>();
  return widget ? widget->renderWindow()->GetRenderers()->GetFirstRenderer() : nullptr;
}

vtkScalarBarActor* legendFor(vtkRenderer* renderer) {
  auto* props = renderer->GetViewProps();
  props->InitTraversal();
  while (auto* prop = props->GetNextProp()) {
    if (auto* legend = vtkScalarBarActor::SafeDownCast(prop)) return legend;
  }
  return nullptr;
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

void configurePicking(VTKView& view) {
  auto* widget = view.findChild<QVTKOpenGLNativeWidget*>();
  widget->renderWindow()->SetSize(400, 400);
  auto* renderer = rendererFor(view);
  auto* camera = renderer->GetActiveCamera();
  camera->SetPosition(1.0, 0.5, 10.0);
  camera->SetFocalPoint(1.0, 0.5, 0.0);
  camera->SetViewUp(0.0, 1.0, 0.0);
  camera->ParallelProjectionOn();
  camera->SetParallelScale(1.5);
  renderer->ResetCameraClippingRange();
}

void clickWorld(VTKView& view, double x, double y, double z) {
  auto* renderer = rendererFor(view);
  renderer->SetWorldPoint(x, y, z, 1.0);
  renderer->WorldToDisplay();
  const auto* position = renderer->GetDisplayPoint();
  auto* widget = view.findChild<QVTKOpenGLNativeWidget*>();
  widget->interactor()->SetEventPosition(static_cast<int>(position[0]), static_cast<int>(position[1]));
  widget->interactor()->InvokeEvent(vtkCommand::LeftButtonPressEvent);
  widget->interactor()->InvokeEvent(vtkCommand::LeftButtonReleaseEvent);
}
}

class TstVtkView : public QObject {
  Q_OBJECT
private slots:
  // The status line shows the Model's long label for the BC under the mouse, and "Unknown" when there is none.
  void hoverBCLabelComesFromTheModel() {
    using Model::BCType;
    for (const auto type : {BCType::Head, BCType::Flux, BCType::Concentration, BCType::ConcFlux, BCType::HeadConc,
                            BCType::FluxConc}) {
      const Model::BoundaryCondition bc("bc", type);
      QCOMPARE(Hover::bcTypeLabel(&bc), QString::fromStdString(Model::bcTypeLabel(type)));
    }
    const Model::BoundaryCondition concFlux("bc", BCType::ConcFlux);
    QCOMPARE(Hover::bcTypeLabel(&concFlux), QString("Concentration Flux"));
    QCOMPARE(Hover::bcTypeLabel(nullptr), QString("Unknown"));
  }

  void standaloneViewRoundTripRestoresControls() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    ViewPanel panel;
    panel.updateLayerRange(view.maxLayerCount());
    panel.setLayerRange(2, 2);
    panel.setShowCellBoundaries(true);
    const auto saved = ViewStateIO::capture(&view, &panel, nullptr);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    QVERIFY(buffer.open(QIODevice::ReadWrite));
    QDataStream output(&buffer);
    ViewSettingsFile::write(output, saved);
    QVERIFY(buffer.seek(0));
    QDataStream input(&buffer);
    ProjectViewState restored;
    QVERIFY(ViewSettingsFile::read(input, restored));
    panel.setLayerRange(1, 3);
    panel.setShowCellBoundaries(false);

    ViewStateIO::apply(&view, &panel, nullptr, restored);

    QCOMPARE(panel.getMinLayer(), 2);
    QCOMPARE(panel.getMaxLayer(), 2);
    QVERIFY(panel.getShowCellBoundaries());
  }

  void restoringViewClampsLayersForRestoredDirection() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    ViewPanel panel;
    panel.updateLayerRange(view.maxLayerCount());
    ProjectViewState state;
    state.viewDirection = static_cast<qint32>(ViewDirection::Left);
    state.minLayer = 2;
    state.maxLayer = 3;

    ViewStateIO::apply(&view, &panel, nullptr, state);

    QCOMPARE(view.maxLayerCount(), 2);
    QCOMPARE(panel.getMinLayer(), 2);
    QCOMPARE(panel.getMaxLayer(), 2);
  }

  void restoresBoundaryAndWellVisibilityWithoutMaterialState() {
    LegendPanel legend;
    Model::BoundaryCondition boundary;
    boundary.setId(1);
    boundary.setName("boundary");
    legend.setBoundaryConditions({boundary}, false);
    ProjectViewState state;
    state.bcVisibility.insert(1, false);
    state.wellTypeVisibility.insert("Pumping", false);

    ViewStateIO::apply(nullptr, nullptr, &legend, state);

    QVERIFY(!legend.getBCVisibilityStates().value(1, true));
    QVERIFY(!legend.getWellTypeVisibilityStates().value("Pumping", true));
  }

  void buildingViewPreservesProjectGridAndProperties() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    CellEdit::setProperty(project, 1, Model::HydroProperty::Kx, 0.125);
    auto* originalGrid = project.gridData().grid();
    QVERIFY(originalGrid);

    VTKView view(nullptr);
    view.buildGrid();

    QCOMPARE(project.gridData().grid(), originalGrid);
    QCOMPARE(project.getCellProperty(1, Model::HydroProperty::Kx), 0.125);
    QCOMPARE(view.maxLayerCount(), 1);
  }

  void clearSelectionRemovesNodePickAndHighlight() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    configurePicking(view);
    view.enableNodePicking();
    auto* renderer = rendererFor(view);
    const int baseline = renderer->GetActors()->GetNumberOfItems();

    clickWorld(view, 1.8, 0.8, 1.0);
    QCOMPARE(renderer->GetActors()->GetNumberOfItems(), baseline + 1);

    view.onClearCellSelection();

    QCOMPARE(view.getPickingMode(), SelectionMode::None);
    QCOMPARE(renderer->GetActors()->GetNumberOfItems(), baseline);
    view.enableNodePicking();
    clickWorld(view, 1.8, 0.8, 1.0);
    QCOMPARE(renderer->GetActors()->GetNumberOfItems(), baseline + 1);
  }

  void clearSelectionRemovesCellPickAndHighlight() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    configurePicking(view);
    view.enableCellPicking();
    auto* renderer = rendererFor(view);
    const int baseline = renderer->GetActors()->GetNumberOfItems();

    clickWorld(view, 0.5, 0.5, 1.0);
    QCOMPARE(renderer->GetActors()->GetNumberOfItems(), baseline + 1);

    view.onClearCellSelection();

    QCOMPARE(view.getPickingMode(), SelectionMode::None);
    QCOMPARE(renderer->GetActors()->GetNumberOfItems(), baseline);
    view.enableCellPicking();
    clickWorld(view, 0.5, 0.5, 1.0);
    QCOMPARE(renderer->GetActors()->GetNumberOfItems(), baseline + 1);
  }

  void clearSelectionDiscardsUnfinishedPolygon() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    configurePicking(view);
    view.enableCellPicking();
    QVERIFY(view.enablePolygonSelection());
    auto* renderer = rendererFor(view);
    const int baseline = renderer->GetActors2D()->GetNumberOfItems();

    clickWorld(view, 0.2, 0.2, 1.0);
    clickWorld(view, 0.8, 0.2, 1.0);
    QCOMPARE(renderer->GetActors2D()->GetNumberOfItems(), baseline + 1);

    view.onClearCellSelection();

    QCOMPARE(view.getPickingMode(), SelectionMode::None);
    QCOMPARE(renderer->GetActors2D()->GetNumberOfItems(), baseline);
    clickWorld(view, 0.8, 0.8, 1.0);
    QCOMPARE(renderer->GetActors2D()->GetNumberOfItems(), baseline);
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

  void gridRebuildPreservesPickingPolicy_data() {
    QTest::addColumn<bool>("initialDisplay");
    QTest::addColumn<bool>("nodes");
    QTest::addColumn<bool>("polygon");
    for (const bool initial : {false, true}) {
      for (const bool node : {false, true}) {
        for (const bool poly : {false, true}) {
          const QByteArray name = QByteArray(initial ? "initial" : "refresh") +
                                  (node ? "-node" : "-cell") + (poly ? "-polygon" : "-ordinary");
          QTest::newRow(name.constData()) << initial << node << poly;
        }
      }
    }
  }

  void gridRebuildPreservesPickingPolicy() {
    QFETCH(bool, initialDisplay);
    QFETCH(bool, nodes);
    QFETCH(bool, polygon);
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    configurePicking(view);
    if (nodes) view.enableNodePicking();
    else view.enableCellPicking();
    auto* renderer = rendererFor(view);
    const int baseline = renderer->GetActors2D()->GetNumberOfItems();
    if (polygon) {
      QVERIFY(view.enablePolygonSelection());
      clickWorld(view, 0.2, 0.2, 1.0);
      clickWorld(view, 0.8, 0.2, 1.0);
      QCOMPARE(renderer->GetActors2D()->GetNumberOfItems(), baseline + 1);
    }

    if (initialDisplay) view.buildGrid();
    else view.updateGrid();

    QCOMPARE(view.getPickingMode(), polygon ? SelectionMode::None : (nodes ? SelectionMode::Node : SelectionMode::Cell));
    QCOMPARE(renderer->GetActors2D()->GetNumberOfItems(), initialDisplay ? 0 : baseline);
    if (!polygon) {
      configurePicking(view);
      QSignalSpy nodePicks(&view, &VTKView::signalNodePicked);
      QSignalSpy cellPicks(&view, &VTKView::signalCellPicked);
      clickWorld(view, nodes ? 1.8 : 0.5, nodes ? 0.8 : 0.5, 1.0);
      QCOMPARE(nodes ? nodePicks.size() : cellPicks.size(), 1);
    }
  }

  void gridRebuildPropertyScaleAndScene_data() {
    QTest::addColumn<int>("operation");
    QTest::newRow("initial") << 0;
    QTest::newRow("refresh-reset") << 1;
    QTest::newRow("refresh-preserve") << 2;
  }

  void gridRebuildPropertyScaleAndScene() {
    QFETCH(int, operation);
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    CellEdit::setProperty(project, 0, Model::HydroProperty::Kx, 2.0);
    CellEdit::setProperty(project, 1, Model::HydroProperty::Kx, 6.0);
    VTKView view(nullptr);
    view.buildGrid();
    view.setViewMode(VTKView::ViewMode::Property, Model::HydroProperty::Kx);
    view.setPropertyVisualizationRange(Model::HydroProperty::Kx, 0.1, 0.8, true);
    auto* renderer = rendererFor(view);
    auto extra = vtkSmartPointer<vtkActor>::New();
    renderer->AddActor(extra);

    if (operation == 0) view.buildGrid();
    else view.updateGrid(operation == 2);

    QCOMPARE(view.getCurrentPropertyMin(), operation == 2 ? 0.1 : 2.0);
    QCOMPARE(view.getCurrentPropertyMax(), operation == 2 ? 0.8 : 6.0);
    QCOMPARE(renderer->HasViewProp(extra), operation == 0 ? 0 : 1);
  }

  void visibilityRefreshPreservesPropertyRangeAndCamera() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 3, 1.0, 1.0, 1.0));
    for (int cell = 0; cell < 3; ++cell) {
      CellEdit::setProperty(project, cell, Model::HydroProperty::Kx, 2.0 * (cell + 1));
      CellEdit::setProperty(project, cell, Model::HydroProperty::Ky, 20.0 * (cell + 1));
    }
    VTKView view(nullptr);
    view.buildGrid();
    view.setViewMode(VTKView::ViewMode::Property, Model::HydroProperty::Kx);
    view.setPropertyVisualizationRange(Model::HydroProperty::Kx, 0.1, 0.8, true);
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
    view.setPropertyToVisualize(Model::HydroProperty::Ky);
    QCOMPARE(view.getCurrentPropertyMin(), 20.0);
    QCOMPARE(view.getCurrentPropertyMax(), 60.0);
    view.setPropertyToVisualize(Model::HydroProperty::Kx);
    QCOMPARE(view.getCurrentPropertyMin(), 2.0);
    QCOMPARE(view.getCurrentPropertyMax(), 6.0);
  }

  void viewModeSwitchShowsAndHidesPropertyLegend() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    CellEdit::setProperty(project, 0, Model::HydroProperty::Kx, 2.0);
    CellEdit::setProperty(project, 1, Model::HydroProperty::Kx, 6.0);
    VTKView view(nullptr);
    view.buildGrid();
    auto* renderer = rendererFor(view);

    view.setViewMode(VTKView::ViewMode::Property, Model::HydroProperty::Kx);
    QVERIFY(legendFor(renderer));
    QVERIFY(legendFor(renderer)->GetVisibility());

    view.setViewMode(VTKView::ViewMode::Material);
    QCOMPARE(view.getCurrentViewMode(), VTKView::ViewMode::Material);
    QVERIFY(!legendFor(renderer)->GetVisibility());

    view.setViewMode(VTKView::ViewMode::Property, Model::HydroProperty::Kx);
    QCOMPARE(view.getCurrentViewMode(), VTKView::ViewMode::Property);
    QVERIFY(legendFor(renderer)->GetVisibility());
  }

  void fullLayerRangeReusesSurfaceGeometryAndRefreshesData() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 2, 1.0, 1.0, 1.0));
    const int material = project.addMaterial(Model::MaterialDefinition(0, "New material"));
    QVERIFY(material >= 0);
    VTKView view(nullptr);
    view.buildGrid();
    auto* grid = project.gridData().grid();
    auto* renderer = rendererFor(view);
    const auto surface = [&]() -> vtkPolyData* {
      auto* actors = renderer->GetActors();
      actors->InitTraversal();
      while (auto* actor = actors->GetNextActor()) {
        auto* mapper = actor->GetMapper();
        auto* data = mapper ? vtkPolyData::SafeDownCast(mapper->GetInput()) : nullptr;
        if (data && data->GetPointData()->GetArray("vtkOriginalPointIds")) return data;
      }
      return nullptr;
    };
    QVERIFY(surface());
    vtkSmartPointer<vtkCellArray> fullFaces = surface()->GetPolys();
    view.setVisibleLayerRange(2, 2);
    QVERIFY(surface());
    QVERIFY(surface()->GetPolys() != fullFaces);
    QVERIFY(project.assignMaterialToCells({0}, material));
    auto probe = vtkSmartPointer<vtkIntArray>::New();
    probe->SetName("Probe");
    probe->SetNumberOfTuples(grid->GetNumberOfPoints());
    for (vtkIdType id = 0; id < grid->GetNumberOfPoints(); ++id) probe->SetValue(id, static_cast<int>(id + 10));
    grid->GetPointData()->AddArray(probe);

    view.setVisibleLayerRange(1, 2);
    auto* restored = surface();
    QVERIFY(restored);
    QCOMPARE(restored->GetPolys(), fullFaces.GetPointer());
    auto* cellIds = vtkIdTypeArray::SafeDownCast(restored->GetCellData()->GetArray("vtkOriginalCellIds"));
    auto* nodeIds = vtkIdTypeArray::SafeDownCast(restored->GetPointData()->GetArray("vtkOriginalPointIds"));
    auto* materialIds = restored->GetCellData()->GetArray("MaterialId");
    auto* colorIndices = restored->GetCellData()->GetArray("MaterialIndex");
    auto* restoredProbe = restored->GetPointData()->GetArray("Probe");
    QVERIFY(cellIds && nodeIds && materialIds && colorIndices && restoredProbe);
    for (vtkIdType i = 0; i < restored->GetNumberOfCells(); ++i) {
      const auto id = cellIds->GetValue(i);
      QVERIFY(id >= 0 && id < grid->GetNumberOfCells());
      if (id == 0) QCOMPARE(materialIds->GetTuple1(i), double(material));
      QCOMPARE(colorIndices->GetTuple1(i), grid->GetCellData()->GetArray("MaterialIndex")->GetTuple1(id));
    }
    for (vtkIdType i = 0; i < restored->GetNumberOfPoints(); ++i) {
      const auto id = nodeIds->GetValue(i);
      QVERIFY(id >= 0 && id < grid->GetNumberOfPoints());
      QCOMPARE(restoredProbe->GetTuple1(i), double(id + 10));
    }

    view.setVisibleLayerRange(2, 2);
    auto* points = grid->GetPoints();
    points->SetPoint(0, -1.0, 0.0, 0.0);
    points->Modified();
    view.setVisibleLayerRange(1, 2);
    QVERIFY(surface());
    QVERIFY(surface()->GetPolys() != fullFaces);
    QCOMPARE(surface()->GetBounds()[0], -1.0);
  }

  void visibilityIntersectionSurvivesGridRebuild() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 2, 1.0, 1.0, 1.0));
    const int hidden = project.addMaterial(Model::MaterialDefinition(0, "Hidden"));
    const int visible = project.addMaterial(Model::MaterialDefinition(0, "Visible"));
    QVERIFY(hidden >= 0);
    QVERIFY(visible >= 0);
    QVERIFY(project.assignMaterialToCells({0, 2}, hidden));
    QVERIFY(project.assignMaterialToCells({1, 3}, visible));
    VTKView view(nullptr);
    view.buildGrid();
    configurePicking(view);
    view.setViewMode(VTKView::ViewMode::Property, Model::HydroProperty::Kx);
    view.setPropertyVisualizationRange(Model::HydroProperty::Kx, 0.1, 0.8, true);
    view.onToggleCellBoundaries(true);
    view.setMaterialVisible(hidden, false);
    view.setVisibleLayerRange(2, 2);

    QSignalSpy cells(&view, &VTKView::signalCellPicked);
    QSignalSpy nodes(&view, &VTKView::signalNodePicked);
    auto* renderer = rendererFor(view);
    QVERIFY(renderer);

    const auto verifyDisplay = [&](int count) {
      auto* actors = renderer->GetActors();
      actors->InitTraversal();
      vtkActor* volume = nullptr;
      while (auto* actor = actors->GetNextActor()) {
        if (vtkDataSetMapper::SafeDownCast(actor->GetMapper())) volume = actor;
      }
      QVERIFY(volume);
      auto* mapper = vtkDataSetMapper::SafeDownCast(volume->GetMapper());
      mapper->Update();
      QCOMPARE(mapper->GetInput()->GetNumberOfCells(), static_cast<vtkIdType>(count));
      QVERIFY(volume->GetProperty()->GetEdgeVisibility());
      QVERIFY(mapper->GetScalarVisibility());
      QCOMPARE(view.getCurrentViewMode(), VTKView::ViewMode::Property);
      QCOMPARE(view.getCurrentPropertyMin(), 0.1);
      QCOMPARE(view.getCurrentPropertyMax(), 0.8);
    };

    const auto verifyPicks = [&](bool expectCell, bool expectLeftCell) {
      view.enableCellPicking();
      clickWorld(view, 0.5, 0.5, 2.0);
      QCOMPARE(cells.size(), expectLeftCell ? 1 : 0);
      if (expectLeftCell) QCOMPARE(cells.takeFirst().at(0).toLongLong(), 2LL);
      clickWorld(view, 1.5, 0.5, 2.0);
      QCOMPARE(cells.size(), expectCell ? 1 : 0);
      if (expectCell) QCOMPARE(cells.takeFirst().at(0).toLongLong(), 3LL);

      view.enableNodePicking();
      clickWorld(view, 1.8, 0.8, 2.0);
      QCOMPARE(nodes.size(), expectCell ? 1 : 0);
      if (expectCell) QCOMPARE(nodes.takeFirst().at(0).toLongLong(), 17LL);
    };
    const auto verifyClipping = [&] {
      auto* camera = renderer->GetActiveCamera();
      const double* clipping = camera->GetClippingRange();
      const double* position = camera->GetPosition();
      const double* direction = camera->GetDirectionOfProjection();
      const double depth = (1.5 - position[0]) * direction[0] +
                           (0.5 - position[1]) * direction[1] +
                           (2.0 - position[2]) * direction[2];
      QVERIFY(clipping[0] > 0.0);
      QVERIFY(clipping[0] < depth && depth < clipping[1]);
    };
    const auto verifyBothPaths = [&](int cellCount) {
      verifyDisplay(cellCount);
      if (cellCount > 0) verifyClipping();
      verifyPicks(cellCount > 0, cellCount == 4);
      view.updateGrid(true);
      verifyDisplay(cellCount);
      if (cellCount > 0) verifyClipping();
      configurePicking(view);
      verifyPicks(cellCount > 0, cellCount == 4);
    };

    verifyBothPaths(1);
    view.setMaterialVisible(visible, false);
    QTest::qWait(100);
    verifyBothPaths(0);
    view.setMaterialVisible(hidden, true);
    view.setMaterialVisible(visible, true);
    view.setVisibleLayerRange(1, 2);
    verifyBothPaths(4);
  }

  void materialVisibilityFollowsAssignmentsAndGridReplacement() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    const int first = project.addMaterial(Model::MaterialDefinition(0, "First"));
    const int second = project.addMaterial(Model::MaterialDefinition(0, "Second"));
    QVERIFY(project.assignMaterialToCells({0}, first));
    QVERIFY(project.assignMaterialToCells({1}, second));

    VTKView view(nullptr);
    view.buildGrid();
    view.setViewMode(VTKView::ViewMode::Property, Model::HydroProperty::Kx);
    view.setPropertyVisualizationRange(Model::HydroProperty::Kx, 0.1, 0.8, true);
    const auto volume = [&]() -> vtkDataSetMapper* {
      auto* actors = rendererFor(view)->GetActors();
      actors->InitTraversal();
      while (auto* actor = actors->GetNextActor()) {
        if (auto* mapper = vtkDataSetMapper::SafeDownCast(actor->GetMapper())) return mapper;
      }
      return nullptr;
    };
    const auto verifyDisplay = [&](vtkIdType count, double minX) {
      auto* mapper = volume();
      QVERIFY(mapper);
      mapper->Update();
      QCOMPARE(mapper->GetInput()->GetNumberOfCells(), count);
      if (count > 0) QCOMPARE(mapper->GetInput()->GetBounds()[0], minX);
      QVERIFY(mapper->GetScalarVisibility());
      QCOMPARE(QByteArray(mapper->GetArrayName()), QByteArray("Kx"));
      QCOMPARE(view.getCurrentPropertyMin(), 0.1);
      QCOMPARE(view.getCurrentPropertyMax(), 0.8);
    };

    view.setMaterialVisible(first, false);
    QTest::qWait(100);
    verifyDisplay(1, 1.0);

    view.setMaterialVisibilityStates({{second, false}});
    verifyDisplay(1, 0.0);
    QVERIFY(project.assignMaterialToCells({0}, second));
    view.onMaterialAssignmentsModified();
    verifyDisplay(0, 0.0);

    view.setMaterialVisible(second, true);
    view.setMaterialVisible(first, false);
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    QVERIFY(project.assignMaterialToCells({1}, first));
    QVERIFY(project.assignMaterialToCells({0}, second));
    view.updateGrid(true);
    verifyDisplay(1, 0.0);
    vtkSmartPointer<vtkDataSetMapper> refreshedMapper = volume();
    QTest::qWait(100);
    verifyDisplay(1, 0.0);
    QCOMPARE(volume(), refreshedMapper.GetPointer());

    view.setMaterialVisible(first, true);
    QTest::qWait(100);
    verifyDisplay(2, 0.0);
  }

  void layerAndMaterialFiltersKeepOriginalCellIds() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 3, 1.0, 1.0, 1.0));
    const int hidden = project.addMaterial(Model::MaterialDefinition(0, "Hidden"));
    QVERIFY(hidden >= 0);
    QVERIFY(project.assignMaterialToCells({0, 2, 4}, hidden));
    VTKView view(nullptr);
    view.buildGrid();
    view.setMaterialVisible(hidden, false);
    QTest::qWait(100);
    view.setVisibleLayerRange(2, 2);

    auto* renderer = rendererFor(view);
    QVERIFY(renderer);
    const auto verifyVisibleIds = [&](const QList<vtkIdType>& expected) {
      auto* actors = renderer->GetActors();
      actors->InitTraversal();
      while (auto* actor = actors->GetNextActor()) {
        auto* mapper = vtkDataSetMapper::SafeDownCast(actor->GetMapper());
        if (!mapper) continue;
        mapper->Update();
        auto* ids = vtkIdTypeArray::SafeDownCast(mapper->GetInput()->GetCellData()->GetArray("FullGridCellIds"));
        QVERIFY(ids);
        QList<vtkIdType> actual;
        for (vtkIdType index = 0; index < ids->GetNumberOfTuples(); ++index)
          actual.append(ids->GetValue(index));
        QCOMPARE(actual, expected);
        return;
      }
      QFAIL("No grid mapper");
    };
    auto* cellData = project.gridData().grid()->GetCellData();
    verifyVisibleIds({3});
    QVERIFY(cellData->GetArray("CombinedVisibility"));

    configurePicking(view);
    QSignalSpy cells(&view, &VTKView::signalCellPicked);
    view.enableCellPicking();
    clickWorld(view, 0.5, 0.5, 2.0);
    QCOMPARE(cells.size(), 0);
    clickWorld(view, 1.5, 0.5, 2.0);
    QCOMPARE(cells.size(), 1);
    QCOMPARE(cells.takeFirst().at(0).toLongLong(), 3LL);

    view.setVisibleLayerRange(1, view.maxLayerCount());
    verifyVisibleIds({1, 3, 5});
    QVERIFY(!cellData->GetArray("CombinedVisibility"));

    view.setVisibleLayerRange(2, 2);
    view.setMaterialVisibilityStates({});
    verifyVisibleIds({2, 3});
    QVERIFY(!cellData->GetArray("CombinedVisibility"));
  }

  void filteredPickingAndSelectionInvalidation() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    const int firstMaterial = project.addMaterial(Model::MaterialDefinition(0, "First"));
    const int material = project.addMaterial(Model::MaterialDefinition(0, "Second"));
    QVERIFY(firstMaterial >= 0);
    QVERIFY(material >= 0);
    QVERIFY(project.assignMaterialToCells({0}, firstMaterial));
    QVERIFY(project.assignMaterialToCells({1}, material));
    VTKView view(nullptr);
    view.buildGrid();
    view.setMaterialVisible(material, false);
    QTest::qWait(100);
    configurePicking(view);

    QSignalSpy cells(&view, &VTKView::signalCellPicked);
    view.enableCellPicking();
    clickWorld(view, 0.5, 0.5, 1.0);
    QCOMPARE(cells.size(), 1);
    QCOMPARE(cells.takeFirst().at(0).toLongLong(), 0LL);
    clickWorld(view, 1.5, 0.5, 1.0);
    QCOMPARE(cells.size(), 0);

    view.setMaterialVisible(material, true);
    QTest::qWait(100);
    view.setMaterialVisible(firstMaterial, false);
    QTest::qWait(100);
    clickWorld(view, 1.5, 0.5, 1.0);
    QCOMPARE(cells.size(), 1);
    QCOMPARE(cells.takeFirst().at(0).toLongLong(), 1LL);

    QSignalSpy nodes(&view, &VTKView::signalNodePicked);
    view.enableNodePicking();
    clickWorld(view, 0.2, 0.8, 1.0);
    QCOMPARE(nodes.size(), 0);
    clickWorld(view, 1.8, 0.8, 1.0);
    QCOMPARE(nodes.size(), 1);
    const auto first = nodes.takeFirst();
    QVERIFY(first.at(4).toBool());
    double pickedPoint[3];
    project.gridData().grid()->GetPoint(first.at(0).toLongLong(), pickedPoint);
    QCOMPARE(pickedPoint[0], 2.0);
    QCOMPARE(pickedPoint[1], 1.0);
    QCOMPARE(pickedPoint[2], 1.0);
    view.updateGrid(true);
    configurePicking(view);
    clickWorld(view, 1.8, 0.8, 1.0);
    QCOMPARE(nodes.size(), 1);
    const auto second = nodes.takeFirst();
    QCOMPARE(second.at(0), first.at(0));
    QVERIFY(second.at(4).toBool());

    view.enableCellPicking();
    clickWorld(view, 1.5, 0.5, 1.0);
    QCOMPARE(cells.size(), 1);
    const int replacement = project.addMaterial(Model::MaterialDefinition(0, "Replacement"));
    QVERIFY(replacement >= 0);
    QCOMPARE(view.editPickedMaterial(replacement).outcome, SelectionEdit::Outcome::Changed);
    const auto& assignments = project.materialData().getAllCellAssignments();
    QCOMPARE(assignments.at(0), firstMaterial);
    QCOMPARE(assignments.at(1), replacement);
  }

  void layerFilteredPicksUseOriginalIds() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 3, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();
    view.setVisibleLayerRange(2, 2);
    configurePicking(view);

    QSignalSpy cells(&view, &VTKView::signalCellPicked);
    view.enableCellPicking();
    clickWorld(view, 0.5, 0.5, 2.0);
    QCOMPARE(cells.size(), 1);
    QCOMPARE(cells.takeFirst().at(0).toLongLong(), 1LL);

    QSignalSpy nodes(&view, &VTKView::signalNodePicked);
    view.enableNodePicking();
    clickWorld(view, 0.8, 0.8, 2.0);
    QCOMPARE(nodes.size(), 1);
    const auto nodeId = nodes.takeFirst().at(0).toLongLong();
    auto* cell = project.gridData().grid()->GetCell(1);
    bool belongsToCell = false;
    for (vtkIdType index = 0; index < cell->GetNumberOfPoints(); ++index)
      belongsToCell |= cell->GetPointId(index) == nodeId;
    QVERIFY(belongsToCell);
  }

  void boundaryAssignmentReportsChangesAndPreservesUndo() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    const int bc = project.addBC(Model::BoundaryCondition("head", Model::BCType::Head));
    QVERIFY(bc > 0);
    VTKView view(nullptr);
    view.buildGrid();
    configurePicking(view);
    view.enableNodePicking();
    QSignalSpy nodes(&view, &VTKView::signalNodePicked);
    clickWorld(view, 1.8, 0.8, 1.0);
    QCOMPARE(nodes.size(), 1);
    const long node = nodes.takeFirst().at(0).toLongLong();
    project.markClean();
    QVERIFY((view.editPickedBoundaryCondition(bc, false).outcome == SelectionEdit::Outcome::Changed));
    QCOMPARE(project.stressData().getCurrentStress()->nodeBCAssignments.at(node), bc);
    QVERIFY(project.undoStack()->undo());
    QVERIFY(!project.stressData().getCurrentStress()->nodeBCAssignments.contains(node));
    QVERIFY(project.undoStack()->redo());
    project.markClean();
    const int edits = project.undoStack()->count();
    clickWorld(view, 1.8, 0.8, 1.0);
    QVERIFY(!(view.editPickedBoundaryCondition(bc, false).outcome == SelectionEdit::Outcome::Changed));
    QCOMPARE(project.undoStack()->count(), edits);
    QVERIFY(!project.isDirty());
    clickWorld(view, 1.8, 0.8, 1.0);
    QVERIFY((view.editPickedBoundaryCondition(-1, false).outcome == SelectionEdit::Outcome::Changed));
    QVERIFY(project.undoStack()->undo());
    QCOMPARE(project.stressData().getCurrentStress()->nodeBCAssignments.at(node), bc);
  }

  void boundaryAssignmentAllLayersAndMissingStress() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 2, 1.0, 1.0, 1.0));
    const int bc = project.addBC(Model::BoundaryCondition("head", Model::BCType::Head));
    QVERIFY(bc > 0);
    VTKView view(nullptr);
    view.buildGrid();
    configurePicking(view);
    view.enableNodePicking();
    project.markClean();
    const int stressId = project.stressData().getCurrentStressId();
    project.stressData().setCurrentStress(-1);
    clickWorld(view, 1.8, 0.8, 2.0);
    QVERIFY(!(view.editPickedBoundaryCondition(bc, true).outcome == SelectionEdit::Outcome::Changed));
    QVERIFY(!project.isDirty());
    project.stressData().setCurrentStress(stressId);
    // Picks survive the missing-stress rejection, so the same selection can be applied now.
    QVERIFY((view.editPickedBoundaryCondition(bc, true).outcome == SelectionEdit::Outcome::Changed));
    QVERIFY(project.stressData().getCurrentStress()->nodeBCAssignments.size() > 1);
    clickWorld(view, 1.8, 0.8, 2.0);
    const int edits = project.undoStack()->count();
    QVERIFY(!(view.editPickedBoundaryCondition(bc, true).outcome == SelectionEdit::Outcome::Changed));
    QCOMPARE(project.undoStack()->count(), edits);
    QVERIFY(project.undoStack()->undo());
    QVERIFY(project.stressData().getCurrentStress()->nodeBCAssignments.empty());
    QVERIFY(project.undoStack()->redo());
    clickWorld(view, 1.8, 0.8, 2.0);
    QVERIFY((view.editPickedBoundaryCondition(-1, true).outcome == SelectionEdit::Outcome::Changed));
    QVERIFY(project.stressData().getCurrentStress()->nodeBCAssignments.empty());
    QVERIFY(project.undoStack()->undo());
    QVERIFY(project.stressData().getCurrentStress()->nodeBCAssignments.size() > 1);
  }

  void boundaryAssignmentRejectsInteriorNode() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(3, 3, 3, 1.0, 1.0, 1.0));
    const int bc = project.addBC(Model::BoundaryCondition("head", Model::BCType::Head));
    QVERIFY(bc > 0);
    VTKView view(nullptr);
    view.buildGrid();
    view.setVisibleLayerRange(2, 2);
    configurePicking(view);
    view.enableNodePicking();
    QSignalSpy nodes(&view, &VTKView::signalNodePicked);
    clickWorld(view, 1.1, 1.1, 2.0);
    QCOMPARE(nodes.size(), 1);
    project.markClean();
    const int edits = project.undoStack()->count();
    QVERIFY(!(view.editPickedBoundaryCondition(bc, false).outcome == SelectionEdit::Outcome::Changed));
    QCOMPARE(project.undoStack()->count(), edits);
    QVERIFY(!project.isDirty());
    QVERIFY(project.stressData().getCurrentStress()->nodeBCAssignments.empty());
  }

  void missingStressKeepsPicks() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(3, 3, 3, 1.0, 1.0, 1.0));
    const int bc = project.addBC(Model::BoundaryCondition("Head", Model::BCType::Head));
    const int stressId = project.stressData().getCurrentStressId();
    project.stressData().setCurrentStress(-1);
    project.markClean();
    for (const int id : {bc, -1}) {
      for (const bool allLayers : {false, true}) {
        VTKView view(nullptr);
        view.buildGrid();
        view.setVisibleLayerRange(2, 2);
        configurePicking(view);
        view.enableNodePicking();
        QSignalSpy picks(&view, &VTKView::signalNodePicked);
        clickWorld(view, 0.1, 1.1, 2.0);
        QCOMPARE(picks.size(), 1);
        QVERIFY(picks.last().at(4).toBool());
        QCOMPARE(view.editPickedBoundaryCondition(id, allLayers).count, 0);
        clickWorld(view, 0.1, 1.1, 2.0);
        QCOMPARE(picks.size(), 2);
        QVERIFY(!picks.last().at(4).toBool());  // picks were kept, so this click deselects
        QVERIFY(!project.isDirty());
      }
    }
    project.stressData().setCurrentStress(stressId);
    QVERIFY(project.stressData().getCurrentStress()->nodeBCAssignments.empty());
  }

  void gridRefreshFollowsRefinementUndoAndRedo() {
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(1, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    view.buildGrid();

    QVERIFY(GridAxisEdit::refine(project, 'Z', 0, 0, 2));
    view.updateGrid();
    QCOMPARE(view.maxLayerCount(), 2);
    QVERIFY(project.undoStack()->undo());
    view.updateGrid();
    QCOMPARE(view.maxLayerCount(), 1);
    QVERIFY(project.undoStack()->redo());
    view.updateGrid();
    QCOMPARE(view.maxLayerCount(), 2);
  }

  void displayRecoversMissingMesh_data() {
    QTest::addColumn<bool>("initialDisplay");
    QTest::newRow("initial") << true;
    QTest::newRow("refresh") << false;
  }

  void displayRecoversMissingMesh() {
    QFETCH(bool, initialDisplay);
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    VTKView view(nullptr);
    if (!initialDisplay) {
      view.buildGrid();
      QCOMPARE(view.maxLayerCount(), 1);
    }
    QVERIFY(GridAxisEdit::refine(project, 'Z', 0, 0, 3));
    project.gridData().setGrid(nullptr);

    if (initialDisplay) view.buildGrid();
    else view.updateGrid();

    QVERIFY(project.gridData().grid());
    QCOMPARE(view.maxLayerCount(), 3);
    configurePicking(view);
    QSignalSpy cells(&view, &VTKView::signalCellPicked);
    view.enableCellPicking();
    clickWorld(view, 0.5, 0.5, 1.0);
    QCOMPARE(cells.size(), 1);
  }

  void failedMeshRecoveryClearsDisplayedGeometryAndPick_data() {
    displayRecoversMissingMesh_data();
  }

  void failedMeshRecoveryClearsDisplayedGeometryAndPick() {
    QFETCH(bool, initialDisplay);
    auto& project = Module::ProjectManager::instance();
    project.newProject();
    QVERIFY(project.createNewGrid(2, 1, 1, 1.0, 1.0, 1.0));
    const int bc = project.addBC(Model::BoundaryCondition("head", Model::BCType::Head));
    const int stress = project.addStress(Model::Stress());
    project.stressData().setCurrentStress(stress);
    VTKView view(nullptr);
    view.buildGrid();
    configurePicking(view);
    QSignalSpy nodes(&view, &VTKView::signalNodePicked);
    view.enableNodePicking();
    clickWorld(view, 1.8, 0.8, 1.0);
    QCOMPARE(nodes.size(), 1);
    const auto picked = nodes.takeFirst();
    QVERIFY(picked.at(4).toBool());
    const auto node = static_cast<long>(picked.at(0).toLongLong());
    QCOMPARE(project.assignBCToNodes(bc, {node}), Module::BCEditResult::Changed);

    project.gridData().setGrid(nullptr);
    project.gridData().setOrigin(1e16, 0.0, 0.0);
    QVERIFY(project.gridData().isValid());
    if (initialDisplay) view.buildGrid();
    else view.updateGrid();

    QVERIFY(!project.gridData().grid());
    QCOMPARE(rendererFor(view)->GetActors()->GetNumberOfItems(), 0);
    QCOMPARE(view.editPickedBoundaryCondition(-1, false).count, 0);
    clickWorld(view, 1.8, 0.8, 1.0);
    QCOMPARE(nodes.size(), 0);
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
    QCOMPARE(project.assignBCToNodes(bc, {1}), Module::BCEditResult::Changed);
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

    QVERIFY(GridAxisEdit::setSpacing(project, 'X', {2.0}));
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
