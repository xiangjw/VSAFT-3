#include "VTKView.h"
#include <algorithm>
#include <cmath>
#include "ThemeLoader.h"
#include <vtkExtractSelection.h>
#include <vtkNew.h>
#include <vtkSelection.h>
#include <vtkSelectionNode.h>
#include "GridBuilder.h"
#include "GridData.h"
#include "WellVisualizer.h"
#include "ProjectManager.h"
#include "Stress.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QResizeEvent>
#include <QVector3D>
#include <QApplication>
#include <QVTKOpenGLNativeWidget.h>
#include <QTimer>
#include <vtkUnsignedIntArray.h>
#include <vtkIdTypeArray.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkAxesActor.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkPolyDataMapper.h>
#include <vtkDataSetMapper.h>
#include <vtkClipDataSet.h>
#include <vtkPlane.h>
#include <vtkCellPicker.h>
#include <vtkPointPicker.h>
#include <vtkLookupTable.h>
#include <vtkFloatArray.h>
#include <vtkIntArray.h>
#include <vtkPointData.h>
#include <vtkCellData.h>
#include <vtkProperty.h>
#include <vtkUnstructuredGrid.h>
#include <vtkMapper.h>
#include <vtkCamera.h>
#include <vtkMath.h>
#include <vtkCaptionActor2D.h>
#include <vtkTextProperty.h>
#include <vtkTextActor.h>
#include <vtkThreshold.h>
#include <vtkLine.h>
#include <vtkProperty2D.h>
#include <vtkPolyDataMapper2D.h>
#include <vtkUnsignedCharArray.h>
#include <algorithm>
#include <numeric>
#include <unordered_map>
#include <vtkSphereSource.h>
#include <vtkGlyph3D.h>
#include <vtkScalarBarActor.h>
#include <vtkTransform.h>
#include "GridLayers.h"
#include "Hover.h"
#include "WorldAxes.h"


namespace {
// Copies a material's hydraulic properties onto the given cells.
void applyMaterialProperties(vtkUnstructuredGrid* grid, const std::unordered_set<long>& cells, const int materialId,
                             const std::vector<Model::MaterialDefinition>& defs) {
  auto it = std::find_if(defs.begin(), defs.end(),
                         [materialId](const Model::MaterialDefinition& m) { return m.id() == materialId; });
  if (it == defs.end()) return;
  auto Kx = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Kx"));
  auto Ky = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Ky"));
  auto Kz = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Kz"));
  auto Ss = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Ss"));
  if (!(Kx && Ky && Kz && Ss)) return;
  for (const long id : cells) {
    Kx->SetValue(id, static_cast<float>(it->Kx()));
    Ky->SetValue(id, static_cast<float>(it->Ky()));
    Kz->SetValue(id, static_cast<float>(it->Kz()));
    Ss->SetValue(id, static_cast<float>(it->specificStorage()));
  }
}
// Builds the grid of `gd`: refined when any cell in any direction has a refinement level, uniform otherwise.
vtkSmartPointer<vtkUnstructuredGrid> buildVariableGrid(const Model::GridData& gd) {
  const auto anyRefined = [](const auto& levels) {
    return std::any_of(levels.begin(), levels.end(), [](auto level) { return level > 0; });
  };
  if (anyRefined(gd.xRefinement()) || anyRefined(gd.yRefinement()) || anyRefined(gd.zRefinement())) {
    return Model::GridBuilder::BuildRefinedGrid(gd.xSpacing(), gd.ySpacing(), gd.zSpacing(), gd.xRefinement(),
                                                gd.yRefinement(), gd.zRefinement(), gd.originX(), gd.originY(),
                                                gd.originZ());
  }
  return Model::GridBuilder::BuildVariableSpacingHexGrid(gd.xSpacing(), gd.ySpacing(), gd.zSpacing(), gd.originX(),
                                                         gd.originY(), gd.originZ());
}
}  // namespace
VTKView::VTKView([[maybe_unused]] std::vector<Model::MaterialDefinition>* sharedMaterials, QWidget* parent)
  : QWidget(parent) {

  auto layout = new QVBoxLayout(this);
  vtkWidget_ = new QVTKOpenGLNativeWidget(this);
  layout->addWidget(vtkWidget_);

  auto* pickingHint = new QLabel(vtkWidget_);
  pickingHint->setTextFormat(Qt::PlainText);
  pickingHint->setAttribute(Qt::WA_TransparentForMouseEvents);
  Theme::setRole(pickingHint, "pickingHint");
  pickingHint->move(12, 12);
  pickingHint->hide();
  connect(this, &VTKView::signalPickingModeChanged, pickingHint, [pickingHint](SelectionMode, const QString& description) {
    pickingHint->setText(description);
    pickingHint->adjustSize();
    pickingHint->setVisible(!description.isEmpty());
    pickingHint->raise();
  });

  emptyHint_ = new QLabel(tr("No grid yet\nCreate a grid on the General tab or open a project"), vtkWidget_);
  emptyHint_->setAlignment(Qt::AlignCenter);
  emptyHint_->setAttribute(Qt::WA_TransparentForMouseEvents);
  Theme::setRole(emptyHint_, "emptyState");
  auto* emptyLayout = new QVBoxLayout(vtkWidget_);
  emptyLayout->addWidget(emptyHint_, 0, Qt::AlignCenter);

  glWindow_ = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
  vtkWidget_->setRenderWindow(glWindow_);

  renderer_ = vtkSmartPointer<vtkRenderer>::New();
  glWindow_->AddRenderer(renderer_);

  picking_ = std::make_unique<PickingService>(renderer_);
  pointer_ = std::make_unique<PointerTool>(*picking_, picks_);

  wellVisualizer_ = std::make_unique<WellVisualizer>();

  renderer_->SetBackground(0.1, 0.1, 0.15);
  axes_.create(vtkWidget_->interactor());
  installInteractorStyle();
  vtkWidget_->installEventFilter(this);
}

// CRITICAL: Define destructor in .cpp where WellVisualizer is fully defined
VTKView::~VTKView() = default;

bool VTKView::eventFilter(QObject* watched, QEvent* event) {
  if (watched == vtkWidget_ && event->type() == QEvent::Resize) {
    const QSize size = static_cast<QResizeEvent*>(event)->size();
    if (size.width() > 0 && size.height() > 0) {
      // Widen the vertical field of view in narrow panes without moving the camera.
      const double scale = std::max(1.0, 1.1 * size.height() / size.width());
      const double change = scale / viewportFramingScale_;
      auto* camera = renderer_->GetActiveCamera();
      const double halfAngle = vtkMath::RadiansFromDegrees(camera->GetViewAngle()) / 2.0;
      camera->SetViewAngle(vtkMath::DegreesFromRadians(2.0 * std::atan(std::tan(halfAngle) * change)));
      camera->SetParallelScale(camera->GetParallelScale() * change);
      viewportFramingScale_ = scale;
    }
  }
  return QWidget::eventFilter(watched, event);
}


void VTKView::installInteractorStyle() {
  auto style = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
  vtkWidget_->interactor()->SetInteractorStyle(style);

  vtkWidget_->interactor()->AddObserver(vtkCommand::LeftButtonPressEvent, this, &VTKView::onLeftButtonPress);
  vtkWidget_->interactor()->AddObserver(vtkCommand::LeftButtonDoubleClickEvent, this,
                                        &VTKView::onLeftButtonDoubleClick);
  vtkWidget_->interactor()->AddObserver(vtkCommand::RightButtonPressEvent, this, &VTKView::onRightButtonPress);
  vtkWidget_->interactor()->AddObserver(vtkCommand::MouseMoveEvent, this, &VTKView::onMouseMove);
  vtkWidget_->interactor()->AddObserver(vtkCommand::EndInteractionEvent, this, &VTKView::onEndInteraction);
}

bool VTKView::cameraMatchesNamedView() const {
  if (!renderer_ || !renderer_->IsActiveCameraCreated()) return true;
  vtkCamera* camera = renderer_->GetActiveCamera();
  const auto look = GridLayers::lookFor(currentViewDirection_);
  double dir[3];
  vtkMath::Subtract(camera->GetPosition(), camera->GetFocalPoint(), dir);
  vtkMath::Normalize(dir);
  return vtkMath::Dot(dir, look.offset) >= 0.999;
}

void VTKView::onEndInteraction(vtkObject*, unsigned long, void*) {
  if (!cameraMatchesNamedView()) emit signalViewRotated();
}

// ========== ENABLE PICKING MODES ==========

SelectionMode VTKView::getPickingMode() const {
  return pointer_->mode();
}

SelectionMode VTKView::pickingTarget() const {
  const auto mode = getPickingMode();
  if (mode != SelectionMode::Polygon) return mode;
  return pointer_->polygonTargetsNodes() ? SelectionMode::Node : SelectionMode::Cell;
}

void VTKView::enableNodePicking() {
  pointer_->enterNodeMode();

  clearPolygonFeedback();

  setCursor(Qt::PointingHandCursor);
  emit signalPickingModeChanged(SelectionMode::Node, tr("Click to toggle a node · Esc to exit"));
  qDebug() << "Node picking mode enabled";
}

void VTKView::enableCellPicking() {
  pointer_->enterCellMode();

  clearPolygonFeedback();

  setCursor(Qt::OpenHandCursor);
  emit signalPickingModeChanged(SelectionMode::Cell, tr("Click to toggle a cell · Esc to exit"));
  qDebug() << "Cell picking mode enabled";
}

bool VTKView::enablePolygonSelection() {
  // The polygon targets whatever node or cell mode is active
  if (!pointer_->enterPolygonMode()) return false;

  emit signalPickingModeChanged(SelectionMode::Polygon,
                                tr("Click to add points · Double-click to finish\nRight-click to undo · Esc to exit"));

  clearPolygonFeedback();

  setCursor(Qt::CrossCursor);
  return true;
}
void VTKView::disablePickingMode() {
  pointer_->setMode(SelectionMode::None);

  // Clear all selections
  picks_.clearNodes();
  updateNodeSelectionOverlay();

  picks_.clearCells();
  updateCellOverlay();

  // Clear polygon
  picks_.clearPolygon();
  clearPolygonFeedback();

  setCursor(Qt::ArrowCursor);
  emit signalPickingModeChanged(SelectionMode::None, {});

  vtkWidget_->renderWindow()->Render();
  qDebug() << "Picking mode disabled";
}

// ========== MOUSE EVENT HANDLERS ==========

void VTKView::onLeftButtonPress(vtkObject*, unsigned long, void*) {
  int* pos = vtkWidget_->interactor()->GetEventPosition();
  applyPointerResult(pointer_->leftPress(pos[0], pos[1], pickScene()));
}

void VTKView::onRightButtonPress(vtkObject*, unsigned long, void*) {
  applyPointerResult(pointer_->rightPress());
}

PointerTool::Scene VTKView::pickScene() const {
  auto* surfaceOutput = display_.surfaceFilter() ? display_.surfaceFilter()->GetOutput() : nullptr;
  return {grid_, surfaceOutput, display_.surfaceActor(), display_.volumeActor(), overlays_.bcNodeActor()};
}

void VTKView::applyPointerResult(const PointerTool::Result& result) {
  switch (result.event) {
    case PointerTool::Event::NodeToggled:
      updateNodeSelectionOverlay();
      emit signalNodePicked(static_cast<vtkIdType>(result.id), result.pos[0], result.pos[1], result.pos[2]);
      break;
    case PointerTool::Event::CellToggled:
      updateCellOverlay();
      vtkWidget_->renderWindow()->Render();
      emit signalCellPicked(result.id, result.pos[0], result.pos[1], result.pos[2]);
      break;
    case PointerTool::Event::PolygonPointAdded:
      drawPolygonFeedback();
      break;
    case PointerTool::Event::PolygonPointRemoved:
      if (picks_.drawing()) {
        drawPolygonFeedback();
      } else {
        clearPolygonFeedback();
      }
      break;
    case PointerTool::Event::PolygonCompleted:
      if (pointer_->polygonTargetsNodes()) {
        updateNodeSelectionOverlay();
        enableNodePicking();
      } else {
        updateCellOverlay();
        vtkWidget_->renderWindow()->Render();
        enableCellPicking();
      }
      clearPolygonFeedback();
      break;
    case PointerTool::Event::None:
      break;
  }
}
void VTKView::drawPolygonFeedback() {
  overlays_.setPolygon(renderer_, picks_.polygon());
  vtkWidget_->renderWindow()->Render();
}

void VTKView::clearPolygonFeedback() {
  overlays_.setPolygon(renderer_, {});
  vtkWidget_->renderWindow()->Render();
}

void VTKView::onMouseMove([[maybe_unused]] vtkObject* caller, [[maybe_unused]] unsigned long eventId,
                          [[maybe_unused]] void* callData) {
  if (!hoverEnabled_ || !grid_)
    return;

  int* pos = vtkWidget_->interactor()->GetEventPosition();
  auto& pm = Module::ProjectManager::instance();
  const Model::Stress* stress = pm.stressData().getCurrentStress();

  // Wells first: they are rendered on top
  if (wellVisualizer_) {
    if (vtkActor* pickedActor = picking_->pickAnyActor(pos[0], pos[1])) {
      const int wellId = wellVisualizer_->getWellIdFromActor(pickedActor);
      if (wellId >= 0) {
        if (const Model::WellDefinition* well = pm.wellData().getWell(wellId)) {
          QString wellName = wellVisualizer_->wellName(wellId);
          if (wellName.isEmpty()) wellName = QString::fromStdString(well->name()); // Fallback if cache miss
          emit signalWellHovered(wellId, wellName, WellClassifier::hoverLabel(stress, wellId), well->x(), well->y(),
                                 well->z());
          return;
        }
      }
    }
  }

  const auto hit = pointer_->hoverAt(pos[0], pos[1], pickScene(), stress, bcVisibility_);
  switch (hit.kind) {
    case PointerTool::HoverTarget::Kind::BCNode:
      emit signalNodeHovered(static_cast<vtkIdType>(hit.id), hit.bcId, Hover::bcTypeLabel(pm.bcData().getBC(hit.bcId)),
                             hit.pos[0], hit.pos[1], hit.pos[2]);
      return;
    case PointerTool::HoverTarget::Kind::Cell:
      emit signalCellHovered(static_cast<long>(hit.id), hit.pos[0], hit.pos[1], hit.pos[2]);
      return;
    case PointerTool::HoverTarget::Kind::None:
      break;
  }

  // No entity under mouse - emit -1 to clear info
  emit signalCellHovered(-1, 0, 0, 0);
}
void VTKView::updateCellOverlay() {
  overlays_.setCells(renderer_, grid_, picks_.cells());
}
void VTKView::onClearCellSelection() {
  // Clear all selections
  picks_.clearNodes();
  updateNodeSelectionOverlay();

  picks_.clearCells();
  updateCellOverlay();

  // Also disable picking mode
  disablePickingMode();

  vtkWidget_->renderWindow()->Render();
}

void VTKView::updateNodeSelectionOverlay() {
  if (!grid_)
    return;

  overlays_.setNodes(renderer_, grid_, picks_.nodes());
  vtkWidget_->renderWindow()->Render();
}
void VTKView::buildGrid(const int nx, const int ny, const int nz, const double dx, const double dy, const double dz) {
  nx_ = nx;
  ny_ = ny;
  nz_ = nz;

  // UPDATE THE MODEL FIRST - This is critical!
  auto& gridData = Module::ProjectManager::instance().gridData();
  gridData.setDimensions(nx, ny, nz);
  gridData.setUniformSpacing(dx, dy, dz);
  gridData.setOrigin(0.0, 0.0, 0.0);

  // Initialize materials with default Material1
  auto& materialData = Module::ProjectManager::instance().materialData();
  materialData.initializeWithDefaultMaterial(nx * ny * nz);

  // Now build the VTK grid using GridBuilder
  // Picks hold ids of the old grid; a replacement would otherwise let a BC land on a stale node id
  picks_.clearNodes();
  picks_.clearCells();
  overlays_.forgetCells();
  grid_ = Model::GridBuilder::BuildStructuredHexGrid(nx, ny, nz, dx, dy, dz);
  modelSurfaceNodesValid_ = false;

  // Store the grid in GridData so it can be accessed by other components
  gridData.setGrid(grid_);

  grid_->GetBounds(bounds_);

  renderer_->RemoveAllViewProps();
  display_.rebuild(renderer_, grid_);
  updateNodeSelectionOverlay(); // drops the old node marks (picks are already empty)
  updateCellOverlay();

  // Setup materials BEFORE camera reset
  ensureHeadArray();
  ensureMaterialArrays();

  axes_.fitTo(bounds_);
  axes_.show(renderer_); // RemoveAllViewProps above dropped it
  emptyHint_->hide();
  // Enable cell boundaries
  cellBoundariesVisible_ = true;
  display_.setEdges(true);

  // Update wells after grid is created
  updateWellsVisualization();

  resetCamera();
  vtkWidget_->renderWindow()->Render();
}


void VTKView::resetCamera() const {
  renderer_->ResetCamera();
  renderer_->GetActiveCamera()->Zoom(1.3); // ResetCamera fits the bounding sphere, which leaves a wide margin
  vtkWidget_->renderWindow()->Render();
}


void VTKView::ensureHeadArray() const {
  if (!grid_)
    return;
  auto pd = grid_->GetPointData();
  if (!pd)
    return; // Add null check for point data

  auto head = vtkFloatArray::SafeDownCast(pd->GetArray("Head"));
  if (!head) {
    auto newHead = vtkSmartPointer<vtkFloatArray>::New();
    newHead->SetName("Head");
    newHead->SetNumberOfComponents(1);
    newHead->SetNumberOfTuples(grid_->GetNumberOfPoints());
    for (vtkIdType i = 0; i < grid_->GetNumberOfPoints(); ++i) {
      newHead->SetValue(i, 0.0f);
    }
    pd->AddArray(newHead);
    head = newHead; // Update head pointer to the newly created array
  }
  pd->SetActiveScalars("Head");
}


void VTKView::applyMaterialLUTColors() const {
  GridColoring::applyMaterialPalette(scene(), getMaterials());
}

void VTKView::refreshMaterialIndexArray() const {
  GridColoring::refreshMaterialIndex(grid_, getMaterials());
}

void VTKView::setMaterialColoring() const {
  if (!display_.volumeActor() || !grid_)
    return;

  GridColoring::showMaterials(scene(), getMaterials());
  vtkWidget_->renderWindow()->Render();
}

GridColoring::Scene VTKView::scene() const {
  return {renderer_, grid_, display_.surfaceActor(), display_.volumeActor(), display_.surfaceFilter(), display_.clipX(), display_.clipY(), display_.clipZ()};
}

void VTKView::onMaterialsModified() {
  // The material list changed: reindex and recolour for the current view mode (never infer the mode from the
  // mappers; Property mode also has scalars visible, with a different palette and scale bar).
  if (grid_ && display_.surfaceActor() && display_.volumeActor()) {
    updateMaterialColors();
  }
}

void VTKView::onMaterialAssignmentsModified() {
  // A grid being replaced or restored signals before the view is rebuilt: colouring the old cells
  // would be wrong, and gridChanged / buildGrid recolour the new ones.
  const auto& gridData = Module::ProjectManager::instance().gridData();
  if (!grid_ || grid_->GetNumberOfCells() != gridData.getTotalCellsWithRefinement()) {
    return;
  }
  ensureMaterialArrays();
  updateMaterialColors();
  updatePropertyVisualization();
}

void VTKView::onAssignMaterialToSelection(const int materialId) {
  if (!grid_)
    return;

  const auto& pickedCells = picks_.cells();
  if (pickedCells.empty()) {
    QMessageBox::information(this, tr("Assign Material"), tr("No cells selected."));
    return;
  }
  auto& pm = Module::ProjectManager::instance();
  pm.assignMaterialToCells(std::vector<long>(pickedCells.begin(), pickedCells.end()), materialId);

  // ✅ CHANGED: Get materials when needed
  const auto& materials = getMaterials();
  applyMaterialProperties(grid_, picks_.cells(), materialId, materials);
  ensureMaterialArrays();
  updateMaterialColors();

  // CLEAR SELECTION AFTER ASSIGNMENT
  picks_.clearCells();
  updateCellOverlay();

  vtkWidget_->renderWindow()->Render();
}

void VTKView::onSelectCellLayers(const Axis axis, const bool fromMin, const int layers) {
  picks_.addCellLayers(axis, fromMin, layers, nx_, ny_, nz_);
  updateCellOverlay();
  vtkWidget_->renderWindow()->Render();
}

void VTKView::onClipEnabled(const Axis axis, const bool enabled) {
  int idx = axis == Axis::X ? 0 : axis == Axis::Y ? 1 : 2;
  display_.clip.enabled[idx] = enabled;
  display_.rebuild(renderer_, grid_);

  // Reapply material coloring after rebuilding actors
  if (grid_) {
    ensureMaterialArrays();
  }

  // Restore cell boundaries state
  if (cellBoundariesVisible_) display_.setEdges(true);

  vtkWidget_->renderWindow()->Render();
}

void VTKView::onClipPosition(const Axis axis, const double normalized01) {
  int idx = axis == Axis::X ? 0 : axis == Axis::Y ? 1 : 2;
  display_.clip.norm01[idx] = normalized01 < 0.0 ? 0.0 : normalized01 > 1.0 ? 1.0 : normalized01;
  onClipEnabled(axis, display_.clip.enabled[idx]);
}

void VTKView::onClipFromMin(const Axis axis, const bool fromMin) {
  int idx = axis == Axis::X ? 0 : axis == Axis::Y ? 1 : 2;
  display_.clip.fromMin[idx] = fromMin;
  onClipEnabled(axis, display_.clip.enabled[idx]);
}

void VTKView::onBCColorChanged(const int bcId, const QColor& color) {
  bcColors_[bcId] = color;
  applyBCOverlayColors();
  vtkWidget_->renderWindow()->Render();
}

void VTKView::onBoundaryConditionsModified() {
  updateBCColors();
  updateBCNodeOverlay(); // ✅ Update BC node visualization
  vtkWidget_->renderWindow()->Render();
}

// ✅ NEW: Public method to refresh BC visualization (called when stress changes)
void VTKView::onCurrentStressChanged() {
  // Update BC node overlay for new stress
  updateBCNodeOverlay();

  // Update well visualization for new stress
  updateWellsVisualization();

  qDebug() << "Visualization updated for new current stress";
}

void VTKView::updateBCColors() {
  // Get all BC definitions from ProjectManager
  auto& bcData = Module::ProjectManager::instance().bcData();
  const auto& allBCs = bcData.getAllBCs(); // ✅ Changed from getAllBCDefinitions()

  // Update color map
  bcColors_.clear();
  for (const auto& bc : allBCs) {
    unsigned char r, g, b;
    bc.getColor(r, g, b);
    bcColors_[bc.getId()] = ColorUtils::boundaryDisplayColor(QColor(r, g, b));
  }
}

void VTKView::applyBCOverlayColors() {
  updateBCNodeOverlay();
}


void VTKView::updateMaterialColors() {
  if (!grid_)
    return;

  refreshMaterialIndexArray();
  grid_->Modified(); // Mark grid as modified
  restoreColoring();
  vtkWidget_->renderWindow()->Render();
}


void VTKView::onToggleCellBoundaries(const bool on) {
  cellBoundariesVisible_ = on;

  display_.setEdges(on);

  vtkWidget_->renderWindow()->Render();
}

void VTKView::updateGrid() {
  // This method is called after grid refinement or structure changes
  // Fetch the updated grid from ProjectManager

  auto& gridData = Module::ProjectManager::instance().gridData();

  // Check if grid is valid
  if (!gridData.isValid()) {
    return;
  }

  grid_ = buildVariableGrid(gridData);
  // Store the rebuilt grid back in GridData
  gridData.setGrid(grid_);

  // Update bounds
  grid_->GetBounds(bounds_);

  // Update dimensions (may have changed due to refinement)
  nx_ = gridData.nx();
  ny_ = gridData.ny();
  nz_ = gridData.nz();

  // Save current selection state
  const auto savedMode = pointer_->mode();

  // Rebuild the clip chain, surface filter and actors with the updated grid
  modelSurfaceNodesValid_ = false;
  display_.rebuild(renderer_, grid_);

  axes_.fitTo(bounds_);
  axes_.show(renderer_);
  emptyHint_->hide();

  // Picks hold ids of the old grid; a refinement undo/redo can shrink or reshuffle it, so drop them
  picks_.clearNodes();
  picks_.clearCells();
  updateNodeSelectionOverlay();
  updateCellOverlay();

  // Restore material visualization
  ensureHeadArray();
  ensureMaterialArrays();

  // Restore cell boundaries state
  if (cellBoundariesVisible_) display_.setEdges(true);

  // Restore selection mode
  pointer_->setMode(savedMode);

  // Update the display
  resetCamera();
  vtkWidget_->renderWindow()->Render();
}

void VTKView::setView(const ViewDirection direction) {
  if (!renderer_ || !renderer_->GetActiveCamera())
    return;

  // Store the current view direction
  currentViewDirection_ = direction;

  vtkCamera* camera = renderer_->GetActiveCamera();

  // The camera moves to the named side of the focal point, keeping its distance
  const auto look = GridLayers::lookFor(direction);
  const double* focalPoint = camera->GetFocalPoint();
  const double distance = camera->GetDistance();
  camera->SetPosition(focalPoint[0] + look.offset[0] * distance, focalPoint[1] + look.offset[1] * distance,
                      focalPoint[2] + look.offset[2] * distance);
  camera->SetViewUp(look.up);
  camera->OrthogonalizeViewUp();
  renderer_->ResetCameraClippingRange();
  vtkWidget_->renderWindow()->Render();
}

void VTKView::updateWellsVisualization() {
  // Wells can be defined before the grid exists, so only the visualizer is required
  if (!wellVisualizer_) return;

  auto& pm = Module::ProjectManager::instance();

  // Wells in the current stress are coloured by type, all others (or all, with no stress) are gray
  std::map<int, Model::WellStressAssignment> wellAssignments;
  if (const Model::Stress* currentStress = pm.stressData().getCurrentStress()) {
    wellAssignments = currentStress->wellAssignments;
  }

  // Without a grid, use a default box centred on the origin
  double bounds[6] = {-50.0, 50.0, -50.0, 50.0, 0.0, 100.0};
  if (grid_) {
    grid_->GetBounds(bounds);
  } else {
    qDebug() << "No grid exists - using default bounds for well visualization";
  }

  wellVisualizer_->updateWells(pm.wellData().getAllWells(), wellAssignments, renderer_.GetPointer(), bounds);

  if (vtkWidget_ && vtkWidget_->renderWindow()) {
    vtkWidget_->renderWindow()->Render();
  }
}

void VTKView::onWellsModified() {
  updateWellsVisualization();
}

void VTKView::ensureMaterialArrays() {
  if (!grid_) return;

  // CellVisibility is derived from the legend's hidden set and the current ids, so an assignment, an undo or a
  // replaced grid (which has no such array) can never leave a hidden material drawn or a shown one missing.
  // With nothing hidden and no array there is no filter to keep.
  syncMaterialIdsFromProject();
  const bool anyHidden = std::any_of(materialVisibility_.begin(), materialVisibility_.end(),
                                     [](const auto& entry) { return !entry.second; });
  bool visibilityChanged = false;
  if (anyHidden || grid_->GetCellData()->GetArray("CellVisibility")) {
    GridRenderer::setMaterialVisibility(grid_, materialVisibility_, &visibilityChanged);
  }
  if (visibilityChanged) rebuildActorsWithVisibilityFilter();

  coloring_.syncMaterials(scene(), Module::ProjectManager::instance().materialData(), getMaterials());
  restoreColoring();  // syncMaterials points the mappers at MaterialIndex
}

void VTKView::restoreColoring() {
  if (currentViewMode_ == ViewMode::Property) {
    applyPropertyColoring(currentProperty_);
    coloring_.showLegend(true);
  } else {
    setMaterialColoring();
    coloring_.showLegend(false);
  }
}

void VTKView::onAssignMaterialToSelectionAllLayers(const int materialId, int minLayer, int maxLayer) {
  if (!grid_)
    return;

  auto selectedCells = picks_.cells();
  const auto dims = layerDims();
  const int maxCellLayers = GridLayers::forView(currentViewDirection_, dims).maxCellLayers;

  // Validate layer range
  minLayer = std::max(minLayer, 1);
  maxLayer = std::min(maxLayer, maxCellLayers);
  minLayer = std::min(minLayer, maxLayer);

  // Propagate the picked cells away from the viewer
  const std::vector<long> allTargetCellIds = GridLayers::propagateCells(selectedCells, currentViewDirection_, dims);
  if (allTargetCellIds.empty()) {
    QMessageBox::information(this, tr("Assign Material"), tr("No cells selected."));
    return;
  }

  // Assign material to all collected cells using ProjectManager
  auto& pm = Module::ProjectManager::instance();
  pm.assignMaterialToCells(allTargetCellIds, materialId);

  // ✅ CHANGED: Get materials when needed
  const auto& materials = getMaterials();
  applyMaterialProperties(grid_, picks_.cells(), materialId, materials);
  ensureMaterialArrays();
  updateMaterialColors();
  // CLEAR SELECTION AFTER ASSIGNMENT
  picks_.clearCells();
  updateCellOverlay();
  vtkWidget_->renderWindow()->Render();
}

void VTKView::finishBCEdit() {
  picks_.clearNodes();
  updateNodeSelectionOverlay();
  updateBCNodeOverlay();
}

void VTKView::onAssignBCToSelection(const int bcId) {
  if (picks_.nodes().empty()) {
    qDebug() << "No nodes selected for BC assignment";
    return;
  }

  // Filter to only boundary nodes
  const std::vector<vtkIdType>& boundaryNodes = filterBoundaryNodes(picks_.nodes());

  if (boundaryNodes.empty()) {
    qDebug() << "Warning: None of the selected nodes are on the boundary";
    picks_.clearNodes();
    updateNodeSelectionOverlay();
    return;
  }

  auto& pm = Module::ProjectManager::instance();

  // Check if there's a current stress
  if (!pm.stressData().getCurrentStress()) {
    qDebug() << "Error: No active stress period. Please create a stress first.";
    picks_.clearNodes();
    updateNodeSelectionOverlay();
    return;
  }

  // Assign BC to boundary nodes - single call handles everything
  std::vector<long> boundaryNodesVTK(boundaryNodes.begin(), boundaryNodes.end());
  pm.assignBCToNodes(bcId, boundaryNodesVTK);

  qDebug() << "Assigned BC" << bcId << "to" << boundaryNodes.size() << "boundary nodes";

  finishBCEdit();
}

void VTKView::onRemoveBCFromSelection() {
  if (picks_.nodes().empty()) {
    qDebug() << "No nodes selected for BC removal";
    return;
  }

  auto& pm = Module::ProjectManager::instance();

  if (!pm.stressData().getCurrentStress()) {
    qDebug() << "Error: No active stress period";
    picks_.clearNodes();
    updateNodeSelectionOverlay();
    return;
  }

  // Convert set to vector
  std::vector<long> nodeList(picks_.nodes().begin(), picks_.nodes().end());

  // Remove BC assignments - single call handles everything
  pm.removeNodeAssignments(nodeList);

  qDebug() << "Removed BC from" << nodeList.size() << "nodes";

  finishBCEdit();
}


void VTKView::setViewMode(const ViewMode mode, Model::HydroProperty property) {
  currentViewMode_ = mode;
  currentProperty_ = property;

  if (mode == ViewMode::Material) {
    // ✅ MATERIAL VIEW: Show material coloring, hide property legend
    setMaterialColoring();

    // Hide property legend
    if (coloring_.legend()) {
      coloring_.legend()->SetVisibility(false);
    }

  } else {
    // ✅ PROPERTY VIEW: Ensure property arrays exist
    ensurePropertyArrays();

    // ✅ CRITICAL: Only update from GridData if arrays are stale
    // Check if property arrays need updating
    auto propArray = vtkFloatArray::SafeDownCast(grid_->GetCellData()->GetArray(GridColoring::arrayName(property)));

    // ✅ Only update if array doesn't exist or is empty
    if (!propArray || propArray->GetNumberOfTuples() == 0) {
      qDebug() << "Property arrays need initialization - updating from GridData";
      updatePropertyArraysFromGridData();
    } else {
      qDebug() << "Property arrays already exist - reusing cached data";
    }

    // Apply property coloring (will use custom range if set)
    applyPropertyColoring(property);

    // Show property legend
    if (coloring_.legend()) {
      coloring_.legend()->SetVisibility(true);
    }
  }

  vtkWidget_->renderWindow()->Render();

  // Emit signal to notify MainWindow about view mode change
  emit viewModeChanged(mode);
}

void VTKView::setPropertyToVisualize(const Model::HydroProperty property) {
  if (currentViewMode_ != ViewMode::Property) {
    return; // Only applies in property view mode
  }

  // ✅ Check if property changed
  bool propertyChanged = currentProperty_ != property;

  currentProperty_ = property;

  // ✅ If property changed, reset custom scale (use auto range for new property)
  if (propertyChanged) {
    coloring_.resetCustomScale();
    qDebug() << "Property changed - resetting to auto color scale";
  }

  // Apply property coloring (will use custom range if still set for same property)
  applyPropertyColoring(property);
  vtkWidget_->renderWindow()->Render();
}


void VTKView::applyPropertyColoring(Model::HydroProperty property) {
  if (coloring_.applyProperty(scene(), Module::ProjectManager::instance().gridData(), property, currentProperty_)) {
    vtkWidget_->renderWindow()->Render();
  }
}

std::unordered_set<long long> VTKView::pickedNodesAllLayers(const char* noStressMessage) {
  if (picks_.nodes().empty()) {
    qDebug() << "No nodes selected for BC edit";
    return {};
  }

  if (!Module::ProjectManager::instance().stressData().getCurrentStress()) {
    qDebug() << noStressMessage;
    picks_.clearNodes();
    updateNodeSelectionOverlay();
    return {};
  }

  // Propagate the picked nodes away from the viewer
  return GridLayers::propagateNodes(picks_.nodes(), currentViewDirection_, layerDims());
}

// minLayer and maxLayer are unused on purpose (ADR 002): propagation always runs to the far side.
void VTKView::onAssignBCToSelectionAllLayers(const int bcId, int /*minLayer*/, int /*maxLayer*/) {
  const auto allLayerNodes = pickedNodesAllLayers("Error: No active stress period. Please create a stress first.");
  if (allLayerNodes.empty()) return;

  // Filter to only boundary nodes
  const std::vector<vtkIdType> boundaryNodes = filterBoundaryNodes(allLayerNodes);
  qDebug() << "Propagated nodes:" << allLayerNodes.size() << "boundary nodes:" << boundaryNodes.size();

  if (boundaryNodes.empty()) {
    qDebug() << "Warning: None of the propagated nodes are on the boundary";
    picks_.clearNodes();
    updateNodeSelectionOverlay();
    return;
  }

  Module::ProjectManager::instance().assignBCToNodes(bcId, std::vector<long>(boundaryNodes.begin(), boundaryNodes.end()));
  finishBCEdit();
}

void VTKView::onRemoveBCFromSelectionAllLayers(int /*minLayer*/, int /*maxLayer*/) {
  const auto allLayerNodes = pickedNodesAllLayers("Error: No active stress period");
  if (allLayerNodes.empty()) return;

  // Removing does not filter to boundary nodes (ADR 002)
  Module::ProjectManager::instance().removeNodeAssignments(std::vector<long>(allLayerNodes.begin(), allLayerNodes.end()));
  finishBCEdit();
}

void VTKView::setMaterialVisibilityStates(const QMap<int, bool>& states) {
  materialVisibility_.clear();
  for (auto it = states.constBegin(); it != states.constEnd(); ++it) materialVisibility_[it.key()] = it.value();
  // A grid being replaced signals before the view is rebuilt; buildGrid then applies the map itself.
  const auto& gridData = Module::ProjectManager::instance().gridData();
  if (grid_ && grid_->GetNumberOfCells() == gridData.getTotalCellsWithRefinement()) ensureMaterialArrays();
}

void VTKView::setMaterialVisible(const int materialId, const bool visible) {
  if (!grid_ || !display_.volumeActor() || !renderer_) {
    qDebug() << "Cannot set material visibility: grid or actors not ready";
    return;
  }

  // Track visibility state
  materialVisibility_[materialId] = visible;

  // Get cell data from grid
  GridRenderer::setMaterialVisibility(grid_, materialVisibility_);
  // ✅ DEBOUNCE: Only rebuild if not already scheduled
  if (!rebuildScheduled_) {
    rebuildScheduled_ = true;
    QTimer::singleShot(50, this, [this] {
      rebuildActorsWithVisibilityFilter();
      rebuildScheduled_ = false;
    });
  }

  qDebug() << "Material" << materialId << (visible ? "shown" : "hidden");
}

void VTKView::setWellVisible(const int wellId, const bool visible) const {
  if (wellVisualizer_) {
    wellVisualizer_->setWellVisible(wellId, visible);
    vtkWidget_->renderWindow()->Render();
  }
}

void VTKView::setWellTypeVisible(const QString& wellType, const bool visible) const {
  if (!wellVisualizer_) {
    return;
  }

  auto& pm = Module::ProjectManager::instance();
  const auto* stress = pm.stressData().getCurrentStress();
  // With no stress every well is NotAssigned, so other types change nothing: skip the re-render.
  if (!stress && wellType != "NotAssigned") {
    return;
  }
  wellVisualizer_->setWellTypeVisible(wellType, visible, pm.wellData().getAllWells(), stress);
  vtkWidget_->renderWindow()->Render();
}
void VTKView::setBoundaryConditionVisibilityStates(const QMap<int, bool>& states) {
  bcVisibility_.clear();
  for (auto it = states.constBegin(); it != states.constEnd(); ++it) bcVisibility_[it.key()] = it.value();
  updateBCNodeOverlay();
}

void VTKView::setBoundaryConditionVisible(const int bcId, const bool visible) {
  bcVisibility_[bcId] = visible;

  qDebug() << "BC" << bcId << (visible ? "shown" : "hidden");

  // ✅ Rebuild BC overlay with new visibility settings
  updateBCNodeOverlay();
}

GridLayers::Dims VTKView::layerDims() const {
  // Ids follow the built grid, which is the refined one
  const auto& g = Module::ProjectManager::instance().gridData();
  return {g.refinedNx(), g.refinedNy(), g.refinedNz()};
}

void VTKView::syncMaterialIdsFromProject() const {
  const auto& cellAssignments = Module::ProjectManager::instance().materialData().getAllCellAssignments();
  auto cd = grid_->GetCellData();

  auto matId = vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"));
  if (!matId) {
    auto arr = vtkSmartPointer<vtkIntArray>::New();
    arr->SetName("MaterialId");
    arr->SetNumberOfComponents(1);
    arr->SetNumberOfTuples(grid_->GetNumberOfCells());
    cd->AddArray(arr);
    matId = arr;
  }

  for (vtkIdType i = 0; i < grid_->GetNumberOfCells(); ++i) {
    auto it = cellAssignments.find(i);
    matId->SetValue(i, it != cellAssignments.end() ? it->second : 0);
  }

  refreshMaterialIndexArray();
  grid_->Modified();
}

int VTKView::maxLayerCount() const {
  return GridLayers::forView(currentViewDirection_, layerDims()).maxCellLayers;
}

void VTKView::setVisibleLayerRange(int minLayer, int maxLayer) {
  if (!grid_)
    return;

  const auto dims = layerDims();

  // The axis to filter follows the view direction
  const auto layers = GridLayers::forView(currentViewDirection_, dims);
  const int maxLayers = layers.maxCellLayers;

  // Both ends inside [1, layer count]: a saved 0-0 would otherwise hide every cell
  const auto range = GridLayers::clampRange(minLayer, maxLayer, maxLayers);
  minLayer = visibleMinLayer_ = range.min;
  maxLayer = visibleMaxLayer_ = range.max;

  auto cd = grid_->GetCellData();
  if (minLayer == 1 && maxLayer == maxLayers) {
    cd->RemoveArray("LayerVisibility"); // showing all layers: no layer filter
  } else {
    // Mark cells as visible by their layer index in the viewing direction
    auto visibility = vtkSmartPointer<vtkUnsignedCharArray>::New();
    visibility->SetName("LayerVisibility");
    visibility->SetNumberOfTuples(grid_->GetNumberOfCells());
    for (vtkIdType cellId = 0; cellId < grid_->GetNumberOfCells(); ++cellId) {
      const int layer = GridLayers::cellLayer(cellId, layers.axis, dims);
      visibility->SetValue(cellId, layer >= minLayer && layer <= maxLayer ? 1 : 0);
    }
    cd->AddArray(visibility);
  }
  grid_->Modified();

  // The renderer composes this with the legend's material visibility and tags full-grid ids for picking
  display_.rebuildWithVisibility(renderer_, grid_);

  // Only update the material arrays here; the colouring is restored below
  syncMaterialIdsFromProject();

  if (cellBoundariesVisible_) display_.setEdges(true);
  axes_.show(renderer_);

  // Restore the current view mode after rebuilding the actors
  restoreColoring();

  vtkWidget_->renderWindow()->Render();
  qDebug() << "Layer range changed to:" << minLayer << "-" << maxLayer;
}
void VTKView::getCameraProperties(QVector3D& position, QVector3D& focalPoint, QVector3D& viewUp,
                                  double& distance) const {
  if (!renderer_ || !renderer_->GetActiveCamera())
    return;

  vtkCamera* camera = renderer_->GetActiveCamera();

  double* pos = camera->GetPosition();
  position = QVector3D(pos[0], pos[1], pos[2]);

  double* focal = camera->GetFocalPoint();
  focalPoint = QVector3D(focal[0], focal[1], focal[2]);

  double* up = camera->GetViewUp();
  viewUp = QVector3D(up[0], up[1], up[2]);

  distance = camera->GetDistance();
}

void VTKView::setCameraProperties(const QVector3D& position, const QVector3D& focalPoint, const QVector3D& viewUp,
                                  [[maybe_unused]] double distance) const {
  if (!renderer_ || !renderer_->GetActiveCamera())
    return;

  vtkCamera* camera = renderer_->GetActiveCamera();

  camera->SetPosition(position.x(), position.y(), position.z());
  camera->SetFocalPoint(focalPoint.x(), focalPoint.y(), focalPoint.z());
  camera->SetViewUp(viewUp.x(), viewUp.y(), viewUp.z());
  camera->SetViewAngle(vtkMath::DegreesFromRadians(
      2.0 * std::atan(std::tan(vtkMath::RadiansFromDegrees(15.0)) * viewportFramingScale_)));

  // Recalculate camera to maintain distance
  camera->OrthogonalizeViewUp();
  renderer_->ResetCameraClippingRange();

  vtkWidget_->renderWindow()->Render();
}

void VTKView::updateBCNodeOverlay() {
  if (!grid_)
    return;

  const Model::Stress* currentStress = Module::ProjectManager::instance().stressData().getCurrentStress();
  const auto* assignments = currentStress ? &currentStress->nodeBCAssignments : nullptr;
  if (assignments && !assignments->empty()) updateBCColors();

  overlays_.setBCNodes(renderer_, grid_, assignments, bcColors_, bcVisibility_);
  vtkWidget_->renderWindow()->Render();
}
const std::unordered_set<vtkIdType>& VTKView::modelSurfaceNodes() const {
  if (!modelSurfaceNodesValid_) {
    // The rendered surface depends on layers, legend and clip; BC eligibility must not
    auto surface = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
    surface->SetInputData(grid_);
    surface->PassThroughPointIdsOn();
    surface->Update();
    modelSurfaceNodes_ = PickingService::surfaceNodeIds(surface->GetOutput());
    modelSurfaceNodesValid_ = true;
  }
  return modelSurfaceNodes_;
}

std::vector<vtkIdType> VTKView::filterBoundaryNodes(const std::unordered_set<vtkIdType>& nodes) const {
  std::vector<vtkIdType> boundaryNodes;
  boundaryNodes.reserve(nodes.size());

  const auto& materials = Module::ProjectManager::instance().materialData();
  const auto& surfaceNodes = modelSurfaceNodes();
  for (vtkIdType nodeId : nodes) {
    if (PickingService::isNodeOnBoundary(nodeId, grid_, surfaceNodes, materials)) {
      boundaryNodes.push_back(nodeId);
    }
  }

  return boundaryNodes;
}

//  NEW: Rebuild actors using threshold filter for visibility
void VTKView::rebuildActorsWithVisibilityFilter() {
  // ✅ CRITICAL: Prevent recursion
  if (isRebuildingActors_) {
    qDebug() << "Already rebuilding actors, skipping...";
    return;
  }

  if (!grid_ || !renderer_) {
    qDebug() << "Cannot rebuild: grid or renderer not ready";
    return;
  }

  isRebuildingActors_ = true;

  if (!display_.rebuildWithVisibility(renderer_, grid_)) {
    isRebuildingActors_ = false;
    return;
  }
  // Reapply material coloring
  if (display_.volumeActor() && display_.surfaceActor()) {
    restoreColoring();
  }

  // Restore cell boundaries
  if (cellBoundariesVisible_) display_.setEdges(true);

  // Re-add axes
  axes_.show(renderer_);

  // ✅ Render the changes
  if (vtkWidget_ && vtkWidget_->renderWindow()) {
    vtkWidget_->renderWindow()->Render();
  }

  isRebuildingActors_ = false;

  qDebug() << "Actors rebuilt with visibility filter";
}

void VTKView::ensurePropertyArrays() const {
  GridColoring::ensurePropertyArrays(grid_, Module::ProjectManager::instance().gridData());
}

void VTKView::onLeftButtonDoubleClick(vtkObject*, unsigned long, void*) {
  int* pos = vtkWidget_->interactor()->GetEventPosition();

  // ✅ Check if double-clicking on property legend
  if (currentViewMode_ == ViewMode::Property && coloring_.legend() && coloring_.legend()->GetVisibility()) {

    double* legendPos = coloring_.legend()->GetPosition();
    double legendWidth = coloring_.legend()->GetWidth();
    double legendHeight = coloring_.legend()->GetHeight();

    int* size = vtkWidget_->renderWindow()->GetSize();
    int legendX = static_cast<int>(legendPos[0] * size[0]);
    int legendY = static_cast<int>(legendPos[1] * size[1]);
    int legendW = static_cast<int>(legendWidth * size[0]);
    int legendH = static_cast<int>(legendHeight * size[1]);

    // Check if click is within legend bounds
    if (pos[0] >= legendX && pos[0] <= legendX + legendW && pos[1] >= legendY && pos[1] <= legendY + legendH) {
      emit propertyLegendDoubleClicked();
      return; // Don't process as polygon completion
    }
  }

  applyPointerResult(pointer_->doubleClick(pickScene()));
}

void VTKView::setPropertyVisualizationRange(Model::HydroProperty property, const double minVal, const double maxVal,
                                            const bool logScale) {
  coloring_.setCustomRange(scene(), property, minVal, maxVal, logScale);
  vtkWidget_->renderWindow()->Render();
}


void VTKView::updatePropertyVisualization() {
  //  Refresh the current property display
  if (currentViewMode_ == ViewMode::Property) {
    // CRITICAL: Update arrays from GridData first
    updatePropertyArraysFromGridData();

    // Re-apply the current property visualization (recalculates range)
    applyPropertyColoring(currentProperty_);
    vtkWidget_->renderWindow()->Render();
  }
}

void VTKView::updatePropertyArraysFromGridData() {
  coloring_.refreshPropertyArrays(grid_, Module::ProjectManager::instance().gridData());
}
