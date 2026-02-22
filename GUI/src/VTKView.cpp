#include "VTKView.h"
#include "SelectionManager.h"
#include "GridBuilder.h"
#include "WellVisualizer.h"
#include "ProjectManager.h"
#include "Stress.h"
#include <QVBoxLayout>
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
#include <vtkCaptionActor2D.h>
#include <vtkTextProperty.h>
#include <vtkTextActor.h>
#include <vtkThreshold.h>
#include <vtkLine.h>
#include <vtkProperty2D.h>
#include <vtkPolyDataMapper2D.h>
#include <vtkUnsignedCharArray.h>
#include <algorithm>
#include <unordered_map>
#include <vtkSphereSource.h>
#include <vtkGlyph3D.h>
#include <vtkScalarBarActor.h>
#include <vtkTransform.h>

struct LayerPropagationConfig {
  Axis layerAxis;
  int maxCellLayers;
  bool propagateIncreasing;

  static LayerPropagationConfig fromViewDirection(const ViewDirection direction, const int nx, const int ny,
                                                  const int nz) {
    LayerPropagationConfig config;

    switch (direction) {
      case ViewDirection::Top:
        config.layerAxis = Axis::Z;
        config.maxCellLayers = nz;
        config.propagateIncreasing = false;
        break;
      case ViewDirection::Bottom:
        config.layerAxis = Axis::Z;
        config.maxCellLayers = nz;
        config.propagateIncreasing = true;
        break;
      case ViewDirection::Front:
        config.layerAxis = Axis::Y;
        config.maxCellLayers = ny;
        config.propagateIncreasing = true;
        break;
      case ViewDirection::Back:
        config.layerAxis = Axis::Y;
        config.maxCellLayers = ny;
        config.propagateIncreasing = false;
        break;
      case ViewDirection::Left:
        config.layerAxis = Axis::X;
        config.maxCellLayers = nx;
        config.propagateIncreasing = true;
        break;
      case ViewDirection::Right:
        config.layerAxis = Axis::X;
        config.maxCellLayers = nx;
        config.propagateIncreasing = false;
        break;
    }

    return config;
  }
};


VTKView::VTKView([[maybe_unused]] std::vector<Model::MaterialDefinition>* sharedMaterials, QWidget* parent)
  : QWidget(parent) {

  auto layout = new QVBoxLayout(this);
  vtkWidget_ = new QVTKOpenGLNativeWidget(this);
  layout->addWidget(vtkWidget_);

  glWindow_ = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
  vtkWidget_->setRenderWindow(glWindow_);

  renderer_ = vtkSmartPointer<vtkRenderer>::New();
  glWindow_->AddRenderer(renderer_);

  cellPicker_ = vtkSmartPointer<vtkCellPicker>::New();
  cellPicker_->SetTolerance(0.0005);
  pointPicker_ = vtkSmartPointer<vtkPointPicker>::New();
  pointPicker_->SetTolerance(0.005);

  wellVisualizer_ = std::make_unique<WellVisualizer>();

  setupDefaultPipeline();
  installInteractorStyle();
}

// CRITICAL: Define destructor in .cpp where WellVisualizer is fully defined
VTKView::~VTKView() = default;


void VTKView::installInteractorStyle() {
  auto style = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
  vtkWidget_->interactor()->SetInteractorStyle(style);

  vtkWidget_->interactor()->AddObserver(vtkCommand::LeftButtonPressEvent, this, &VTKView::onLeftButtonPress);
  vtkWidget_->interactor()->AddObserver(vtkCommand::LeftButtonDoubleClickEvent, this,
                                        &VTKView::onLeftButtonDoubleClick);
  vtkWidget_->interactor()->AddObserver(vtkCommand::RightButtonPressEvent, this, &VTKView::onRightButtonPress);
  vtkWidget_->interactor()->AddObserver(vtkCommand::MouseMoveEvent, this, &VTKView::onMouseMove);
}

// ========== ENABLE PICKING MODES ==========

void VTKView::enableNodePicking() {
  mode_ = SelectionMode::Node;

  if (!pointPicker_) {
    pointPicker_ = vtkSmartPointer<vtkPointPicker>::New();
    pointPicker_->SetTolerance(0.005);
  }

  // Clear polygon state
  polygonPoints_.clear();
  isDrawingPolygon_ = false;
  clearPolygonFeedback();

  setCursor(Qt::PointingHandCursor);
  emit signalPickingModeChanged("Node Picking: Click to toggle selection, Esc to exit");
  qDebug() << "Node picking mode enabled";
}

void VTKView::enableCellPicking() {
  mode_ = SelectionMode::Cell;

  // Clear polygon state
  polygonPoints_.clear();
  isDrawingPolygon_ = false;
  clearPolygonFeedback();

  setCursor(Qt::OpenHandCursor);
  emit signalPickingModeChanged("Cell Picking: Click to toggle selection, Esc to exit");
  qDebug() << "Cell picking mode enabled";
}

void VTKView::enablePolygonSelection() {
  // ✅ Check current mode to determine polygon target
  if (mode_ == SelectionMode::Node) {
    polygonSelectsNodes_ = true;
    emit signalPickingModeChanged(
        "Polygon Node Selection: Click=add point, Double-click/Start=complete, Right-click=undo, Esc=cancel");
  } else if (mode_ == SelectionMode::Cell) {
    polygonSelectsNodes_ = false;
    emit signalPickingModeChanged(
        "Polygon Cell Selection: Click=add point, Double-click/Start=complete, Right-click=undo, Esc=cancel");
  } else {
    // No picking mode active - cannot use polygon
    qDebug() << "Polygon selection requires Node or Cell picking mode to be active first";
    return;
  }

  mode_ = SelectionMode::Polygon;

  if (!areaPicker_) {
    areaPicker_ = vtkSmartPointer<vtkRenderedAreaPicker>::New();
  }

  polygonPoints_.clear();
  isDrawingPolygon_ = false;
  clearPolygonFeedback();

  setCursor(Qt::CrossCursor);
  qDebug() << "Polygon selection mode enabled (targets:" << (polygonSelectsNodes_ ? "nodes" : "cells") << ")";
}

void VTKView::disablePickingMode() {
  mode_ = SelectionMode::None;

  // Clear all selections
  selectedNodes_.clear();
  updateNodeSelectionOverlay();

  if (selection_) {
    selection_->ClearCellSelection();
    selection_->UpdateCellOverlay(renderer_, grid_);
  }

  // Clear polygon
  polygonPoints_.clear();
  isDrawingPolygon_ = false;
  clearPolygonFeedback();

  setCursor(Qt::ArrowCursor);
  emit signalPickingModeChanged("Normal camera mode");

  vtkWidget_->renderWindow()->Render();
  qDebug() << "Picking mode disabled";
}

// ========== MOUSE EVENT HANDLERS ==========

void VTKView::onLeftButtonPress(vtkObject*, unsigned long, void*) {
  // ===== NODE PICKING MODE =====
  int* pos = vtkWidget_->interactor()->GetEventPosition();

  // ===== NODE PICKING MODE =====
  if (mode_ == SelectionMode::Node) {
    // ✅ USE CELL PICKER for better depth handling
    cellPicker_->InitializePickList();
    cellPicker_->AddPickList(surfaceActor_);
    cellPicker_->PickFromListOn();

    if (cellPicker_->Pick(pos[0], pos[1], 0, renderer_)) {
      // Get the picked position (on the visible surface)
      double* pickPos = cellPicker_->GetPickPosition();

      // Find the closest surface node to this position
      auto surfOutput = surfFilter_->GetOutput();
      if (!surfOutput) {
        qDebug() << "Warning: No surface output available";
        return;
      }

      // Find closest point in surface mesh
      vtkIdType closestSurfNodeId = -1;
      double minDist = VTK_DOUBLE_MAX;

      for (vtkIdType i = 0; i < surfOutput->GetNumberOfPoints(); ++i) {
        double p[3];
        surfOutput->GetPoint(i, p);

        double dx = p[0] - pickPos[0];
        double dy = p[1] - pickPos[1];
        double dz = p[2] - pickPos[2];
        double dist = dx * dx + dy * dy + dz * dz;

        if (dist < minDist) {
          minDist = dist;
          closestSurfNodeId = i;
        }
      }

      if (closestSurfNodeId >= 0) {
        // Map surface node to volume node
        auto origPointIds = vtkIdTypeArray::SafeDownCast(surfOutput->GetPointData()->GetArray("vtkOriginalPointIds"));

        if (!origPointIds) {
          qDebug() << "ERROR: vtkOriginalPointIds not found";
          return;
        }

        vtkIdType volumeNodeId = origPointIds->GetValue(closestSurfNodeId);

        if (volumeNodeId < 0 || volumeNodeId >= grid_->GetNumberOfPoints()) {
          qDebug() << "ERROR: Invalid volume node ID" << volumeNodeId;
          return;
        }

        // Toggle selection
        toggleNodeSelection(volumeNodeId);
        updateNodeSelectionOverlay();

        emit signalNodePicked(volumeNodeId, pickPos[0], pickPos[1], pickPos[2]);

        qDebug() << "Picked surface node" << closestSurfNodeId << "→ Volume node" << volumeNodeId
            << "(closest to pick position, dist:" << sqrt(minDist) << ")"
            << "Total selected:" << selectedNodes_.size();
      }
    }
    return;
  }

  // ===== CELL PICKING MODE =====
  if (mode_ == SelectionMode::Cell) {
    cellPicker_->InitializePickList();
    cellPicker_->AddPickList(surfaceActor_);
    cellPicker_->PickFromListOn();

    if (cellPicker_->Pick(pos[0], pos[1], 0, renderer_)) {
      auto surfCellId = cellPicker_->GetCellId();
      auto volCellId = selection_->MapSurfaceCellToVolumeCell(surfCellId);

      if (volCellId >= 0) {
        // ✅ SIMPLE TOGGLE - no modifiers
        toggleCellSelection(volCellId);
        selection_->UpdateCellOverlay(renderer_, grid_);
        vtkWidget_->renderWindow()->Render();

        double* pickPos = cellPicker_->GetPickPosition();
        emit signalCellPicked(volCellId, pickPos[0], pickPos[1], pickPos[2]);

        qDebug() << "Cell toggled:" << volCellId << "Total selected:" << selection_->GetPickedCells().size();
      }
    }
    return;
  }

  // ===== POLYGON SELECTION MODE =====
  if (mode_ == SelectionMode::Polygon) {
    // Check if clicking near first point to close polygon
    if (polygonPoints_.size() >= 3 && isFirstPolygonPoint(pos[0], pos[1])) {
      completePolygonSelection();
    } else {
      addPolygonPoint(pos[0], pos[1]);
    }
  }
}

void VTKView::onRightButtonPress(vtkObject*, unsigned long, void*) {
  // ✅ Right-click removes last polygon point
  if (mode_ == SelectionMode::Polygon && isDrawingPolygon_) {
    removeLastPolygonPoint();
  }
}

// ========== HELPER METHODS ==========

void VTKView::toggleNodeSelection(const vtkIdType nodeId) {
  auto it = selectedNodes_.find(nodeId);
  if (it != selectedNodes_.end()) {
    // Already selected - remove it
    selectedNodes_.erase(it);
    qDebug() << "Node removed:" << nodeId;
  } else {
    // Not selected - add it
    selectedNodes_.insert(nodeId);
    qDebug() << "Node added:" << nodeId;
  }
}

void VTKView::toggleCellSelection(const long cellId) const {
  const auto& pickedCells = selection_->GetPickedCells();

  if (pickedCells.contains(cellId)) {
    // Already selected - remove it
    selection_->RemovePickedCell(cellId);
    qDebug() << "Cell removed:" << cellId;
  } else {
    // Not selected - add it
    selection_->AddPickedCell(cellId);
    qDebug() << "Cell added:" << cellId;
  }
}

void VTKView::addPolygonPoint(const int x, const int y) {
  polygonPoints_.push_back(vtkVector2i(x, y));
  isDrawingPolygon_ = true;
  drawPolygonFeedback();

  qDebug() << "Polygon point added:" << x << y << "Total:" << polygonPoints_.size();
}

void VTKView::removeLastPolygonPoint() {
  if (!polygonPoints_.empty()) {
    polygonPoints_.pop_back();
    qDebug() << "Last polygon point removed. Remaining:" << polygonPoints_.size();

    if (polygonPoints_.empty()) {
      isDrawingPolygon_ = false;
      clearPolygonFeedback();
    } else {
      drawPolygonFeedback();
    }
  }
}

bool VTKView::isFirstPolygonPoint(const int x, const int y) const {
  if (polygonPoints_.empty())
    return false;

  constexpr int SNAP_DISTANCE = 10; // pixels
  int dx = x - polygonPoints_[0].GetX();
  int dy = y - polygonPoints_[0].GetY();

  return (dx * dx + dy * dy) < (SNAP_DISTANCE * SNAP_DISTANCE);
}

void VTKView::completePolygonSelection() {
  if (polygonPoints_.size() < 3) {
    qDebug() << "Polygon needs at least 3 points";
    return;
  }

  qDebug() << "Completing polygon selection with" << polygonPoints_.size() << "points...";

  // ✅ IMPLEMENT ACTUAL POLYGON SELECTION
  if (polygonSelectsNodes_) {
    // ===== SELECT NODES WITHIN POLYGON =====
    selectNodesInPolygon();
  } else {
    // ===== SELECT CELLS WITHIN POLYGON =====
    selectCellsInPolygon();
  }

  // Clean up polygon
  polygonPoints_.clear();
  isDrawingPolygon_ = false;
  clearPolygonFeedback();

  // Return to normal picking mode (node or cell)
  if (polygonSelectsNodes_) {
    enableNodePicking();
  } else {
    enableCellPicking();
  }
}

void VTKView::drawPolygonFeedback() {
  if (polygonPoints_.size() < 2) {
    clearPolygonFeedback();
    return;
  }

  auto polyData = vtkSmartPointer<vtkPolyData>::New();
  auto points = vtkSmartPointer<vtkPoints>::New();
  auto lines = vtkSmartPointer<vtkCellArray>::New();

  // Add all points
  for (size_t i = 0; i < polygonPoints_.size(); i++) {
    points->InsertNextPoint(polygonPoints_[i].GetX(),
                            polygonPoints_[i].GetY(), 0);

    if (i > 0) {
      auto line = vtkSmartPointer<vtkLine>::New();
      line->GetPointIds()->SetId(0, i - 1);
      line->GetPointIds()->SetId(1, i);
      lines->InsertNextCell(line);
    }
  }

  polyData->SetPoints(points);
  polyData->SetLines(lines);

  auto mapper = vtkSmartPointer<vtkPolyDataMapper2D>::New();
  mapper->SetInputData(polyData);

  if (polygonActor_) {
    renderer_->RemoveViewProp(polygonActor_);
  }

  polygonActor_ = vtkSmartPointer<vtkActor2D>::New();
  polygonActor_->SetMapper(mapper);
  polygonActor_->GetProperty()->SetColor(1.0, 1.0, 0.0); // Yellow
  polygonActor_->GetProperty()->SetLineWidth(2.0);

  renderer_->AddViewProp(polygonActor_);
  vtkWidget_->renderWindow()->Render();
}

void VTKView::clearPolygonFeedback() {
  if (polygonActor_) {
    renderer_->RemoveViewProp(polygonActor_);
    polygonActor_ = nullptr;
    vtkWidget_->renderWindow()->Render();
  }
}

void VTKView::onMouseMove([[maybe_unused]] vtkObject* caller, [[maybe_unused]] unsigned long eventId,
                          [[maybe_unused]] void* callData) {
  if (!hoverEnabled_ || !grid_)
    return;

  int* pos = vtkWidget_->interactor()->GetEventPosition();
  bool foundSomething = false;

  // ✅ CHECK FOR WELL HOVER FIRST (wells are rendered on top)
  if (wellVisualizer_) {
    // ✅ IMPORTANT: Initialize pick list properly
    cellPicker_->InitializePickList();
    cellPicker_->PickFromListOff(); // Allow picking from all actors

    // Try to pick any actor at this position
    if (cellPicker_->Pick(pos[0], pos[1], 0, renderer_)) {
      vtkActor* pickedActor = cellPicker_->GetActor();

      if (pickedActor) {
        // Check if this actor belongs to a well
        int wellId = wellVisualizer_->getWellIdFromActor(pickedActor);

        if (wellId >= 0) {
          // Found a well - emit hover signal with well info
          auto& wellData = Module::ProjectManager::instance().wellData();
          const Model::WellDefinition* well = wellData.getWell(wellId);

          if (well) {
            QString wellType;

            // Get well type from current stress assignment
            auto& stressData = Module::ProjectManager::instance().stressData();
            const Model::Stress* currentStress = stressData.getCurrentStress();

            if (currentStress) {
              const Model::WellStressAssignment* assignment = currentStress->getWellAssignment(wellId);

              if (!assignment || !assignment->isActive()) {
                wellType = "Not Assigned";
              } else if (assignment->hasPumping() && assignment->isMonitoring()) {
                wellType = "Pumping & Monitoring";
              } else if (assignment->hasPumping()) {
                wellType = "Pumping";
              } else if (assignment->isMonitoring()) {
                wellType = "Monitoring";
              } else {
                wellType = "Inactive";
              }
            } else {
              wellType = "No Active Stress";
            }
            auto nameIt = wellNameCache_.find(wellId);
            const QString& wellName = (nameIt != wellNameCache_.end())
                                        ? nameIt->second
                                        : QString::fromStdString(well->name()); // Fallback if cache miss
            emit signalWellHovered(wellId, wellName, wellType, well->x(), well->y(),
                                   well->z());
            foundSomething = true;
            return; // Exit early - we found a well
          }
        }
      }
    }
  }

  // ✅ CHECK FOR BC NODE HOVER (boundary nodes with spheres)
  if (bcNodeActor_ && !foundSomething) {
    // Pick the glyph (BC spheres) using point picker for better accuracy
    pointPicker_->InitializePickList();
    pointPicker_->AddPickList(bcNodeActor_);
    pointPicker_->PickFromListOn();

    if (pointPicker_->Pick(pos[0], pos[1], 0, renderer_)) {
      double* pickPos = pointPicker_->GetPickPosition();

      // Find the closest BC node to the pick position
      auto& stressData = Module::ProjectManager::instance().stressData();
      const Model::Stress* currentStress = stressData.getCurrentStress();

      if (currentStress) {
        const auto& nodeBCAssignments = currentStress->nodeBCAssignments;

        double minDist = VTK_DOUBLE_MAX;
        vtkIdType closestNodeId = -1;
        int closestBcId = -1;

        // Find the closest BC node to the pick position
        for (const auto& [nodeId, bcId] : nodeBCAssignments) {
          // Skip hidden BCs
          auto visIt = bcVisibility_.find(bcId);
          if (visIt != bcVisibility_.end() && !visIt->second) {
            continue;
          }

          if (nodeId >= grid_->GetNumberOfPoints()) {
            continue;
          }

          double p[3];
          grid_->GetPoint(nodeId, p);

          // Calculate distance to pick position
          double dx = p[0] - pickPos[0];
          double dy = p[1] - pickPos[1];
          double dz = p[2] - pickPos[2];
          double dist = dx * dx + dy * dy + dz * dz;

          if (dist < minDist) {
            minDist = dist;
            closestNodeId = nodeId;
            closestBcId = bcId;
          }
        }

        // If we found a close node, emit the hover signal
        if (closestNodeId >= 0) {
          auto& bcData = Module::ProjectManager::instance().bcData();
          const Model::BoundaryCondition* bc = bcData.getBC(closestBcId);

          QString bcType = "Unknown";
          if (bc) {
            // Convert BCType enum to string
            switch (bc->getType()) {
              case Model::BCType::Head:
                bcType = "Head";
                break;
              case Model::BCType::Flux:
                bcType = "Flux";
                break;
              case Model::BCType::Concentration:
                bcType = "Concentration";
                break;
              case Model::BCType::ConcFlux:
                bcType = "Concentration Flux";
                break;
              case Model::BCType::HeadConc:
                bcType = "Head & Concentration";
                break;
              case Model::BCType::FluxConc:
                bcType = "Flux & Concentration";
                break;
              default:
                bcType = "Unknown";
                break;
            }
          }

          double p[3];
          grid_->GetPoint(closestNodeId, p);
          emit signalNodeHovered(closestNodeId, closestBcId, bcType, p[0], p[1], p[2]);
          foundSomething = true;
          return; // Exit early
        }
      }
    }
  }

  // ✅ FALLBACK: Try to pick volume cells
  if (!foundSomething) {
    cellPicker_->InitializePickList();
    cellPicker_->AddPickList(volumeActor_);
    cellPicker_->PickFromListOn();

    if (cellPicker_->Pick(pos[0], pos[1], 0, renderer_) && cellPicker_->GetActor() == volumeActor_) {
      auto cellId = cellPicker_->GetCellId();
      double p[3];
      cellPicker_->GetPickPosition(p);
      emit signalCellHovered(cellId, p[0], p[1], p[2]);
      return;
    }

    // If no volume cell picked, try surface
    cellPicker_->InitializePickList();
    cellPicker_->AddPickList(surfaceActor_);
    cellPicker_->PickFromListOn();

    if (cellPicker_->Pick(pos[0], pos[1], 0, renderer_) && cellPicker_->GetActor() == surfaceActor_) {
      auto surfCellId = cellPicker_->GetCellId();
      auto volCellId = selection_->MapSurfaceCellToVolumeCell(surfCellId);
      double p[3];
      cellPicker_->GetPickPosition(p);
      emit signalCellHovered(volCellId, p[0], p[1], p[2]);
      return;
    }
  }

  // No entity under mouse - emit -1 to clear info
  if (!foundSomething) {
    emit signalCellHovered(-1, 0, 0, 0);
  }
}

void VTKView::onClearCellSelection() {
  // Clear all selections
  selectedNodes_.clear();
  updateNodeSelectionOverlay();

  if (selection_) {
    selection_->ClearCellSelection();
    selection_->UpdateCellOverlay(renderer_, grid_);
  }

  // Also disable picking mode
  disablePickingMode();

  vtkWidget_->renderWindow()->Render();
}

void VTKView::updateNodeSelectionOverlay() {
  if (!grid_)
    return;

  // Remove old overlay
  if (nodeSelectionActor_) {
    renderer_->RemoveActor(nodeSelectionActor_);
    nodeSelectionActor_ = nullptr;
  }

  if (selectedNodes_.empty()) {
    vtkWidget_->renderWindow()->Render();
    return;
  }

  // ✅ Calculate adaptive sphere size based on grid dimensions
  double bounds[6];
  grid_->GetBounds(bounds);
  double maxDim = std::max({bounds[1] - bounds[0], bounds[3] - bounds[2], bounds[5] - bounds[4]});

  // Make sphere 1.5% of max grid dimension (visible but not too large)
  double sphereRadius = maxDim * 0.015;

  qDebug() << "Node sphere radius:" << sphereRadius << "(based on max grid dim:" << maxDim << ")";

  // Create points for selected nodes
  auto points = vtkSmartPointer<vtkPoints>::New();
  for (vtkIdType nodeId : selectedNodes_) {
    double p[3];
    grid_->GetPoint(nodeId, p);
    points->InsertNextPoint(p);
  }

  // Create polydata with the points
  auto polyData = vtkSmartPointer<vtkPolyData>::New();
  polyData->SetPoints(points);

  // Create spheres at each selected node
  auto sphereSource = vtkSmartPointer<vtkSphereSource>::New();
  sphereSource->SetRadius(sphereRadius); // ✅ ADAPTIVE SIZE
  sphereSource->SetPhiResolution(12); // ✅ Better quality
  sphereSource->SetThetaResolution(12);

  auto glyph = vtkSmartPointer<vtkGlyph3D>::New();
  glyph->SetInputData(polyData);
  glyph->SetSourceConnection(sphereSource->GetOutputPort());
  glyph->ScalingOff();
  glyph->Update();

  // Create mapper and actor
  auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  mapper->SetInputConnection(glyph->GetOutputPort());

  nodeSelectionActor_ = vtkSmartPointer<vtkActor>::New();
  nodeSelectionActor_->SetMapper(mapper);
  nodeSelectionActor_->GetProperty()->SetColor(1.0, 1.0, 0.0); // Yellow spheres
  nodeSelectionActor_->GetProperty()->SetOpacity(0.9); // ✅ More opaque

  renderer_->AddActor(nodeSelectionActor_);
  vtkWidget_->renderWindow()->Render();

  qDebug() << "Updated node overlay:" << selectedNodes_.size() << "nodes";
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
  selection_ = std::make_unique<SelectionManager>();
  grid_ = Model::GridBuilder::BuildStructuredHexGrid(nx, ny, nz, dx, dy, dz);

  // Store the grid in GridData so it can be accessed by other components
  gridData.setGrid(grid_);

  grid_->GetBounds(bounds_);

  renderer_->RemoveAllViewProps();
  rebuildClipPipeline();
  rebuildSurfaceAndVolumeActors();

  selection_->Init(grid_, surfaceActor_, nx_, ny_, nz_);

  // Setup materials BEFORE camera reset
  ensureHeadArray();
  ensureMaterialArrays();

  // UPDATE AXES SIZE based on grid dimensions
  if (worldAxes_) {
    double xLen = bounds_[1] - bounds_[0];
    double yLen = bounds_[3] - bounds_[2];
    double zLen = bounds_[5] - bounds_[4];
    double maxDim = std::max({xLen, yLen, zLen});

    // Make axes 25% of the maximum grid dimension
    double axisLength = maxDim * 0.25;
    worldAxes_->SetTotalLength(axisLength, axisLength, axisLength);

    // Position axes at the minimum corner of the model
    auto axesTransform = vtkSmartPointer<vtkTransform>::New();
    double offset = maxDim * 0.10;
    axesTransform->Translate(bounds_[0] - offset, bounds_[2] - offset, bounds_[4] - offset);
    worldAxes_->SetUserTransform(axesTransform);
    // Re-add the axes actor (it was removed by RemoveAllViewProps above)
    renderer_->AddActor(worldAxes_);
  }
  // Enable cell boundaries
  cellBoundariesVisible_ = true;
  if (surfaceActor_) {
    surfaceActor_->GetProperty()->SetEdgeVisibility(true);
    surfaceActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
  }
  if (volumeActor_) {
    volumeActor_->GetProperty()->SetEdgeVisibility(true);
    volumeActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
  }

  // Update wells after grid is created
  updateWellsVisualization();

  resetCamera();
  vtkWidget_->renderWindow()->Render();
}

void VTKView::rebuildClipPipeline() {
  planeX_ = vtkSmartPointer<vtkPlane>::New();
  planeY_ = vtkSmartPointer<vtkPlane>::New();
  planeZ_ = vtkSmartPointer<vtkPlane>::New();

  auto setPlane = [&](const Axis ax, vtkPlane* p) {
    double origin[3] = {0, 0, 0}, normal[3] = {0, 0, 0};
    double min = 0, max = 0;
    if (ax == Axis::X) {
      min = bounds_[0];
      max = bounds_[1];
      origin[0] = min + clipNorm01_[0] * (max - min);
      normal[0] = clipFromMin_[0] ? 1 : -1;
    }
    if (ax == Axis::Y) {
      min = bounds_[2];
      max = bounds_[3];
      origin[1] = min + clipNorm01_[1] * (max - min);
      normal[1] = clipFromMin_[1] ? 1 : -1;
    }
    if (ax == Axis::Z) {
      min = bounds_[4];
      max = bounds_[5];
      origin[2] = min + clipNorm01_[2] * (max - min);
      normal[2] = clipFromMin_[2] ? 1 : -1;
    }
    p->SetOrigin(origin);
    p->SetNormal(normal);
  };
  setPlane(Axis::X, planeX_.GetPointer());
  setPlane(Axis::Y, planeY_.GetPointer());
  setPlane(Axis::Z, planeZ_.GetPointer());

  clipX_ = nullptr;
  clipY_ = nullptr;
  clipZ_ = nullptr;

  vtkAlgorithmOutput* out = nullptr;
  if (clipEnabled_[0]) {
    clipX_ = vtkSmartPointer<vtkClipDataSet>::New();
    clipX_->SetInputData(grid_);
    clipX_->SetClipFunction(planeX_);
    clipX_->InsideOutOff();
    clipX_->Update();
    out = clipX_->GetOutputPort();
  }
  if (clipEnabled_[1]) {
    clipY_ = vtkSmartPointer<vtkClipDataSet>::New();
    if (out)
      clipY_->SetInputConnection(out);
    else
      clipY_->SetInputData(grid_);
    clipY_->SetClipFunction(planeY_);
    clipY_->InsideOutOff();
    clipY_->Update();
    out = clipY_->GetOutputPort();
  }
  if (clipEnabled_[2]) {
    clipZ_ = vtkSmartPointer<vtkClipDataSet>::New();
    if (out)
      clipZ_->SetInputConnection(out);
    else
      clipZ_->SetInputData(grid_);
    clipZ_->SetClipFunction(planeZ_);
    clipZ_->InsideOutOff();
    clipZ_->Update();
    out = clipZ_->GetOutputPort();
  }

  surfFilter_ = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
  if (out)
    surfFilter_->SetInputConnection(out);
  else
    surfFilter_->SetInputData(grid_);
  surfFilter_->PassThroughCellIdsOn();
  surfFilter_->PassThroughPointIdsOn();
  surfFilter_->SetNonlinearSubdivisionLevel(0);

  // ✅ Force update to ensure arrays are created
  surfFilter_->Update();

  // ✅ DEBUG: Verify the array exists
  auto surfOutput = surfFilter_->GetOutput();
  if (surfOutput) {
    auto origPointIds = surfOutput->GetPointData()->GetArray("vtkOriginalPointIds");
    if (origPointIds) {
      qDebug() << "✓ vtkOriginalPointIds array created with" << origPointIds->GetNumberOfTuples() << "entries";
    } else {
      qDebug() << "✗ WARNING: vtkOriginalPointIds array NOT created!";
    }
  }
}

void VTKView::rebuildSurfaceAndVolumeActors() {
  // Surface
  auto surfMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  surfMapper->SetInputConnection(surfFilter_->GetOutputPort());
  surfMapper->SetScalarModeToUseCellData();
  surfMapper->SetScalarVisibility(false); // Will be enabled by setMaterialColoring
  surfaceActor_ = vtkSmartPointer<vtkActor>::New();
  surfaceActor_->SetMapper(surfMapper);
  surfaceActor_->GetProperty()->SetOpacity(1.0);
  // DON'T set a solid color - let scalar coloring work
  renderer_->AddActor(surfaceActor_); // RE-ENABLE THIS

  // Volume
  auto volMapper = vtkSmartPointer<vtkDataSetMapper>::New();
  if (clipZ_)
    volMapper->SetInputConnection(clipZ_->GetOutputPort());
  else if (clipY_)
    volMapper->SetInputConnection(clipY_->GetOutputPort());
  else if (clipX_)
    volMapper->SetInputConnection(clipX_->GetOutputPort());
  else
    volMapper->SetInputData(grid_);
  volMapper->SetScalarModeToUseCellData();
  volMapper->SetScalarVisibility(false); // Will be enabled by setMaterialColoring
  volumeActor_ = vtkSmartPointer<vtkActor>::New();
  volumeActor_->SetMapper(volMapper);
  volumeActor_->GetProperty()->SetOpacity(1.0);
  // DON'T set a solid color here either!
  renderer_->AddActor(volumeActor_);
}

void VTKView::resetCamera() const {
  renderer_->ResetCamera();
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
  auto lut = vtkSmartPointer<vtkLookupTable>::New();

  // ✅ CHANGED: Get materials when needed
  const auto& materials = getMaterials();
  int n = static_cast<int>(materials.size());
  lut->SetNumberOfTableValues(n);
  lut->SetTableRange(0, n - 1);
  lut->Build();

  // ✅ CHANGED: Use local reference
  for (int i = 0; i < static_cast<int>(materials.size()); ++i) {
    const Model::MaterialDefinition& mat = materials[i];
    QColor c = mat.color();
    lut->SetTableValue(i, c.redF(), c.greenF(), c.blueF(), 1.0);
  }

  // Apply to volume mapper
  if (volumeActor_) {
    auto volMapper = vtkDataSetMapper::SafeDownCast(volumeActor_->GetMapper());
    if (volMapper) {
      volMapper->SetLookupTable(lut);
      volMapper->SetScalarRange(0, n - 1);
    }
  }

  // Apply to surface mapper
  if (surfaceActor_) {
    auto surfMapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
    if (surfMapper) {
      surfMapper->SetLookupTable(lut);
      surfMapper->SetScalarRange(0, n - 1);
    }
  }
}

void VTKView::refreshMaterialIndexArray() const {
  if (!grid_)
    return;
  auto cd = grid_->GetCellData();
  auto matId = vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"));
  if (!matId)
    return;

  vtkSmartPointer<vtkUnsignedIntArray> matIdx = vtkUnsignedIntArray::SafeDownCast(cd->GetArray("MaterialIndex"));
  if (!matIdx) {
    matIdx = vtkSmartPointer<vtkUnsignedIntArray>::New();
    matIdx->SetName("MaterialIndex");
    matIdx->SetNumberOfComponents(1);
    matIdx->SetNumberOfTuples(grid_->GetNumberOfCells());
    cd->AddArray(matIdx);
  }

  // ✅ CHANGED: Get materials when needed
  const auto& materials = getMaterials();
  std::unordered_map<int, unsigned int> idToIndex;

  unsigned int lutIndex = 0;
  for (const auto& mat : materials) {
    idToIndex[mat.id()] = lutIndex;
    lutIndex++;
  }
  for (vtkIdType cid = 0; cid < grid_->GetNumberOfCells(); ++cid) {
    int id = matId->GetValue(cid);
    unsigned int idx = 0; // Default to first material if not found
    auto it = idToIndex.find(id);
    if (it != idToIndex.end())
      idx = it->second;
    matIdx->SetValue(cid, idx);
  }

  // Mark the array as modified
  matIdx->Modified();
}

void VTKView::setMaterialColoring() {
  if (!volumeActor_ || !grid_)
    return;

  // ✅ CHANGED: Get materials when needed
  const auto& materials = getMaterials();
  int maxIndex = static_cast<int>(materials.size()) - 1;

  // Work with volume mapper
  auto volMapper = vtkDataSetMapper::SafeDownCast(volumeActor_->GetMapper());
  if (volMapper) {
    volMapper->SetScalarModeToUseCellFieldData();
    volMapper->SelectColorArray("MaterialIndex");
    volMapper->SetScalarVisibility(true);
    volMapper->SetColorModeToMapScalars();
    volMapper->SetScalarRange(0, maxIndex);
  }

  // Work with surface mapper
  if (surfaceActor_) {
    auto surfMapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
    if (surfMapper) {
      surfMapper->SetScalarModeToUseCellFieldData();
      surfMapper->SelectColorArray("MaterialIndex");
      surfMapper->SetScalarVisibility(true);
      surfMapper->SetColorModeToMapScalars();
      surfMapper->SetScalarRange(0, maxIndex);
    }
  }

  applyMaterialLUTColors();
  vtkWidget_->renderWindow()->Render();
}

void VTKView::onMaterialsModified() {
  // Update the visualization when materials are modified
  if (grid_) {
    // Just update the colors, don't rebuild arrays
    if (surfaceActor_ && volumeActor_) {
      auto surfMapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
      //auto volMapper = vtkDataSetMapper::SafeDownCast(volumeActor_->GetMapper());

      // Check if we're already using material coloring
      if (surfMapper && surfMapper->GetScalarVisibility()) {
        // Just update the LUT with new colors
        applyMaterialLUTColors();
        vtkWidget_->renderWindow()->Render();
      } else {
        // Not yet set up for material coloring, do full setup
        updateMaterialColors();
      }
    }
  }
}

void VTKView::onAssignMaterialToSelection(const int materialId) {
  if (!grid_ || !selection_)
    return;

  const auto& pickedCells = selection_->GetPickedCells();
  auto& pm = Module::ProjectManager::instance();
  pm.assignMaterialToCells(std::vector<long>(pickedCells.begin(), pickedCells.end()), materialId);

  // ✅ CHANGED: Get materials when needed
  const auto& materials = getMaterials();
  selection_->ApplyMaterialPropertiesToCells(grid_, materialId, materials);
  ensureMaterialArrays();
  updateMaterialColors();

  // CLEAR SELECTION AFTER ASSIGNMENT
  selection_->ClearCellSelection();
  selection_->UpdateCellOverlay(renderer_, grid_);

  vtkWidget_->renderWindow()->Render();
}

void VTKView::onSelectCellLayers(const Axis axis, const bool fromMin, const int layers) const {
  selection_->SelectCellLayers(axis, fromMin, layers);
  selection_->UpdateCellOverlay(renderer_, grid_);
  vtkWidget_->renderWindow()->Render();
}

void VTKView::onClipEnabled(const Axis axis, const bool enabled) {
  int idx = (axis == Axis::X ? 0 : axis == Axis::Y ? 1 : 2);
  clipEnabled_[idx] = enabled;
  rebuildClipPipeline();
  renderer_->RemoveActor(surfaceActor_);
  renderer_->RemoveActor(volumeActor_);
  rebuildSurfaceAndVolumeActors();

  // Reapply material coloring after rebuilding actors
  if (grid_) {
    ensureMaterialArrays();
  }

  // Restore cell boundaries state
  if (cellBoundariesVisible_) {
    if (surfaceActor_) {
      surfaceActor_->GetProperty()->SetEdgeVisibility(true);
      surfaceActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
    }
    if (volumeActor_) {
      volumeActor_->GetProperty()->SetEdgeVisibility(true);
      volumeActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
    }
  }

  vtkWidget_->renderWindow()->Render();
}

void VTKView::onClipPosition(const Axis axis, const double normalized01) {
  int idx = (axis == Axis::X ? 0 : axis == Axis::Y ? 1 : 2);
  clipNorm01_[idx] = (normalized01 < 0.0) ? 0.0 : (normalized01 > 1.0) ? 1.0 : normalized01;
  onClipEnabled(axis, clipEnabled_[idx]);
}

void VTKView::onClipFromMin(const Axis axis, const bool fromMin) {
  int idx = (axis == Axis::X ? 0 : axis == Axis::Y ? 1 : 2);
  clipFromMin_[idx] = fromMin;
  onClipEnabled(axis, clipEnabled_[idx]);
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
    bcColors_[bc.getId()] = QColor(r, g, b); // ✅ Use getColor() and getId()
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
  setMaterialColoring();
  vtkWidget_->renderWindow()->Render();
}


void VTKView::onToggleCellBoundaries(const bool on) {
  cellBoundariesVisible_ = on;

  if (surfaceActor_) {
    surfaceActor_->GetProperty()->SetRepresentationToSurface();
    surfaceActor_->GetProperty()->SetEdgeVisibility(on);
    surfaceActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
  }

  if (volumeActor_) {
    volumeActor_->GetProperty()->SetRepresentationToSurface();
    volumeActor_->GetProperty()->SetEdgeVisibility(on);
    volumeActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
  }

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

  // REBUILD THE GRID WITH REFINEMENT
  // Use BuildRefinedGrid if refinement is present, otherwise use BuildVariableSpacingHexGrid
  bool hasRefinement = false;
  for (auto level : gridData.xRefinement()) {
    if (level > 0) {
      hasRefinement = true;
      break;
    }
  }
  if (!hasRefinement) {
    for (auto level : gridData.yRefinement()) {
      if (level > 0) {
        hasRefinement = true;
        break;
      }
    }
  }
  if (!hasRefinement) {
    for (auto level : gridData.zRefinement()) {
      if (level > 0) {
        hasRefinement = true;
        break;
      }
    }
  }

  if (hasRefinement) {
    // Build refined grid
    grid_ = Model::GridBuilder::BuildRefinedGrid(
        gridData.xSpacing(),
        gridData.ySpacing(),
        gridData.zSpacing(),
        gridData.xRefinement(),
        gridData.yRefinement(),
        gridData.zRefinement(),
        gridData.originX(),
        gridData.originY(),
        gridData.originZ()
        );
  } else {
    // Build variable spacing grid (no refinement)
    grid_ = Model::GridBuilder::BuildVariableSpacingHexGrid(
        gridData.xSpacing(),
        gridData.ySpacing(),
        gridData.zSpacing(),
        gridData.originX(),
        gridData.originY(),
        gridData.originZ()
        );
  }

  // Store the rebuilt grid back in GridData
  gridData.setGrid(grid_);

  // Update bounds
  grid_->GetBounds(bounds_);

  // Update dimensions (may have changed due to refinement)
  nx_ = gridData.nx();
  ny_ = gridData.ny();
  nz_ = gridData.nz();

  // Save current selection state
  auto savedMode = mode_;

  // Rebuild the clipping pipeline with updated grid
  rebuildClipPipeline();

  // Remove and rebuild actors
  renderer_->RemoveActor(surfaceActor_);
  renderer_->RemoveActor(volumeActor_);
  rebuildSurfaceAndVolumeActors();

  // UPDATE AND RE-ADD AXES
  if (worldAxes_) {
    double xLen = bounds_[1] - bounds_[0];
    double yLen = bounds_[3] - bounds_[2];
    double zLen = bounds_[5] - bounds_[4];
    double maxDim = std::max({xLen, yLen, zLen});
    double axisLength = maxDim * 0.25;
    worldAxes_->SetTotalLength(axisLength, axisLength, axisLength);

    // Offset axes away from the model corner by 10% of the largest dimension
    auto axesTransform = vtkSmartPointer<vtkTransform>::New();
    double offset = maxDim * 0.10;
    axesTransform->Translate(bounds_[0] - offset, bounds_[2] - offset, bounds_[4] - offset);
    worldAxes_->SetUserTransform(axesTransform);

    renderer_->AddActor(worldAxes_); // Re-add axes
  }

  // Reinitialize selection manager with updated grid
  if (selection_) {
    selection_->Init(grid_, surfaceActor_, nx_, ny_, nz_);
  }

  // Restore material visualization
  ensureHeadArray();
  ensureMaterialArrays();

  // Restore cell boundaries state
  if (cellBoundariesVisible_) {
    if (surfaceActor_) {
      surfaceActor_->GetProperty()->SetEdgeVisibility(true);
      surfaceActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
    }
    if (volumeActor_) {
      volumeActor_->GetProperty()->SetEdgeVisibility(true);
      volumeActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
    }
  }

  // Restore selection mode
  mode_ = savedMode;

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

  // Get the focal point (center of the scene)
  double* focalPoint = camera->GetFocalPoint();

  // Calculate camera position based on view direction
  double distance = camera->GetDistance();
  double position[3];

  switch (direction) {
    case ViewDirection::Top:
      position[0] = focalPoint[0];
      position[1] = focalPoint[1];
      position[2] = focalPoint[2] + distance;
      camera->SetPosition(position);
      camera->SetViewUp(0, 1, 0); // Y is up
      break;

    case ViewDirection::Bottom:
      position[0] = focalPoint[0];
      position[1] = focalPoint[1];
      position[2] = focalPoint[2] - distance;
      camera->SetPosition(position);
      camera->SetViewUp(0, -1, 0);
      break;

    case ViewDirection::Front:
      position[0] = focalPoint[0];
      position[1] = focalPoint[1] - distance;
      position[2] = focalPoint[2];
      camera->SetPosition(position);
      camera->SetViewUp(0, 0, 1); // Z is up
      break;

    case ViewDirection::Back:
      position[0] = focalPoint[0];
      position[1] = focalPoint[1] + distance;
      position[2] = focalPoint[2];
      camera->SetPosition(position);
      camera->SetViewUp(0, 0, 1);
      break;

    case ViewDirection::Left:
      position[0] = focalPoint[0] - distance;
      position[1] = focalPoint[1];
      position[2] = focalPoint[2];
      camera->SetPosition(position);
      camera->SetViewUp(0, 0, 1);
      break;

    case ViewDirection::Right:
      position[0] = focalPoint[0] + distance;
      position[1] = focalPoint[1];
      position[2] = focalPoint[2];
      camera->SetPosition(position);
      camera->SetViewUp(0, 0, 1);
      break;
  }

  camera->OrthogonalizeViewUp();
  renderer_->ResetCameraClippingRange();
  vtkWidget_->renderWindow()->Render();
}

void VTKView::updateWellsVisualization() {
  //  ALLOW well visualization even without grid
  // Wells can be defined before grid creation
  if (!wellVisualizer_) {
    return; // Only return if visualizer doesn't exist
  }

  //  Get wells and assignments
  auto& wellData = Module::ProjectManager::instance().wellData();
  const auto& wells = wellData.getAllWells();
  wellNameCache_.clear();
  for (const auto& well : wells) {
    wellNameCache_[well.id()] = QString::fromStdString(well.name());
  }
  //  ALWAYS get assignments from current stress (or empty map if no stress)
  std::map<int, Model::WellStressAssignment> wellAssignments;

  auto& stressData = Module::ProjectManager::instance().stressData();
  const Model::Stress* currentStress = stressData.getCurrentStress();

  if (currentStress) {
    // Use assignments from current stress
    wellAssignments = currentStress->wellAssignments;
  }

  // Use default bounds if grid doesn't exist yet
  double bounds[6];
  if (grid_) {
    // Use actual grid bounds
    grid_->GetBounds(bounds);
  } else {
    //  DEFAULT BOUNDS: Center at origin with reasonable size
    bounds[0] = -50.0;
    bounds[1] = 50.0; // X: -50 to 50
    bounds[2] = -50.0;
    bounds[3] = 50.0; // Y: -50 to 50
    bounds[4] = 0.0;
    bounds[5] = 100.0; // Z: 0 to 100

    qDebug() << "No grid exists - using default bounds for well visualization";
  }

  // ✅ This will now show ALL wells (even without grid):
  // - If in current stress → colored by type
  // - If not in current stress (or no stress) → gray
  wellVisualizer_->updateWells(wells, wellAssignments, renderer_.GetPointer(), bounds);

  if (vtkWidget_ && vtkWidget_->renderWindow()) {
    vtkWidget_->renderWindow()->Render();
  }
}

void VTKView::onWellsModified() {
  updateWellsVisualization();
}

void VTKView::ensureMaterialArrays() {
  if (!grid_)
    return;

  auto cd = grid_->GetCellData();

  // Get material assignments from ProjectManager
  auto& materialData = Module::ProjectManager::instance();
  const auto& cellAssignments = materialData.materialData().getAllCellAssignments();

  // Create MaterialId array
  auto matId = vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"));
  if (!matId) {
    auto arr = vtkSmartPointer<vtkIntArray>::New();
    arr->SetName("MaterialId");
    arr->SetNumberOfComponents(1);
    arr->SetNumberOfTuples(grid_->GetNumberOfCells());
    cd->AddArray(arr);
    matId = arr;
  }

  // FIXED: Initialize MaterialId array from ProjectManager's assignments
  for (vtkIdType i = 0; i < grid_->GetNumberOfCells(); ++i) {
    auto it = cellAssignments.find(i);
    if (it != cellAssignments.end()) {
      matId->SetValue(i, it->second); // Use assigned material
    } else {
      matId->SetValue(i, 0); // Default to "Not_Used"
    }
  }

  // Create/update MaterialIndex array
  refreshMaterialIndexArray();

  // ✅ REMOVED: Don't create property arrays here
  // Property arrays are only created when switching to property view mode
  // ensurePropertyArrays();

  grid_->Modified();

  // Copy MaterialIndex to surface filter output
  if (surfFilter_) {
    surfFilter_->Modified();
    surfFilter_->Update();

    auto surfOutput = surfFilter_->GetOutput();
    auto surfCd = surfOutput->GetCellData();
    auto origCellIds = vtkIdTypeArray::SafeDownCast(surfCd->GetArray("vtkOriginalCellIds"));
    auto gridMatIdx = cd->GetArray("MaterialIndex");

    if (origCellIds && gridMatIdx) {
      if (surfCd->GetArray("MaterialIndex")) {
        surfCd->RemoveArray("MaterialIndex");
      }

      auto surfMatIdx = vtkSmartPointer<vtkUnsignedIntArray>::New();
      surfMatIdx->SetName("MaterialIndex");
      surfMatIdx->SetNumberOfTuples(surfOutput->GetNumberOfCells());

      for (vtkIdType i = 0; i < surfOutput->GetNumberOfCells(); ++i) {
        vtkIdType origId = origCellIds->GetValue(i);
        unsigned int matIdx = vtkUnsignedIntArray::SafeDownCast(gridMatIdx)->GetValue(origId);
        surfMatIdx->SetValue(i, matIdx);
      }

      surfCd->AddArray(surfMatIdx);
      surfCd->Modified();
      surfOutput->Modified();
    }
  }

  setMaterialColoring();
}

void VTKView::onAssignMaterialToSelectionAllLayers(const int materialId, int minLayer, int maxLayer) {
  if (!grid_ || !selection_)
    return;

  auto selectedCells = selection_->GetPickedCells();
  auto& gridData = Module::ProjectManager::instance().gridData();
  int nx = gridData.nx();
  int ny = gridData.ny();
  int nz = gridData.nz();

  // Get layer propagation configuration
  auto config = LayerPropagationConfig::fromViewDirection(currentViewDirection_, nx, ny, nz);

  // Validate layer range
  if (minLayer < 1)
    minLayer = 1;
  if (maxLayer > config.maxCellLayers)
    maxLayer = config.maxCellLayers;
  if (minLayer > maxLayer)
    minLayer = maxLayer;

  // Collect all target cell IDs to assign
  std::vector<long> allTargetCellIds;

  for (long cellId : selectedCells) {
    int k = cellId / (nx * ny);
    int j = (cellId % (nx * ny)) / nx;
    int i = cellId % nx;

    int selectedCellLayer = 0;
    switch (config.layerAxis) {
      case Axis::X:
        selectedCellLayer = i + 1;
        break;
      case Axis::Y:
        selectedCellLayer = j + 1;
        break;
      case Axis::Z:
        selectedCellLayer = k + 1;
        break;
    }

    int startCellLayer, endCellLayer;
    if (config.propagateIncreasing) {
      startCellLayer = selectedCellLayer;
      endCellLayer = config.maxCellLayers;
    } else {
      startCellLayer = 1;
      endCellLayer = selectedCellLayer;
    }

    for (int targetCellLayer = startCellLayer; targetCellLayer <= endCellLayer; ++targetCellLayer) {
      if (targetCellLayer < 1 || targetCellLayer > config.maxCellLayers)
        continue;
      long targetCellId;
      switch (config.layerAxis) {
        case Axis::X:
          targetCellId = (targetCellLayer - 1) + j * nx + k * nx * ny;
          break;
        case Axis::Y:
          targetCellId = i + (targetCellLayer - 1) * nx + k * nx * ny;
          break;
        case Axis::Z:
          targetCellId = i + j * nx + (targetCellLayer - 1) * nx * ny;
          break;
      }
      if (targetCellId >= 0 && targetCellId < grid_->GetNumberOfCells()) {
        allTargetCellIds.push_back(targetCellId);
      }
    }
  }

  // Assign material to all collected cells using ProjectManager
  auto& pm = Module::ProjectManager::instance();
  pm.assignMaterialToCells(allTargetCellIds, materialId);

  // ✅ CHANGED: Get materials when needed
  const auto& materials = getMaterials();
  selection_->ApplyMaterialPropertiesToCells(grid_, materialId, materials);
  ensureMaterialArrays();
  updateMaterialColors();
  // CLEAR SELECTION AFTER ASSIGNMENT
  selection_->ClearCellSelection();
  selection_->UpdateCellOverlay(renderer_, grid_);
  vtkWidget_->renderWindow()->Render();
}

void VTKView::onAssignBCToSelection(const int bcId) {
  if (selectedNodes_.empty()) {
    qDebug() << "No nodes selected for BC assignment";
    return;
  }

  // Filter to only boundary nodes
  const std::vector<vtkIdType>& boundaryNodes = filterBoundaryNodes(selectedNodes_);

  if (boundaryNodes.empty()) {
    qDebug() << "Warning: None of the selected nodes are on the boundary";
    selectedNodes_.clear();
    updateNodeSelectionOverlay();
    return;
  }

  auto& pm = Module::ProjectManager::instance();

  // Check if there's a current stress
  if (!pm.stressData().getCurrentStress()) {
    qDebug() << "Error: No active stress period. Please create a stress first.";
    selectedNodes_.clear();
    updateNodeSelectionOverlay();
    return;
  }

  // Assign BC to boundary nodes - single call handles everything
  std::vector<long> boundaryNodesVTK(boundaryNodes.begin(), boundaryNodes.end());
  pm.assignBCToNodes(bcId, boundaryNodesVTK);

  qDebug() << "Assigned BC" << bcId << "to" << boundaryNodes.size() << "boundary nodes";

  // Clear selection and update overlays
  selectedNodes_.clear();
  updateNodeSelectionOverlay();
  updateBCNodeOverlay();
}

void VTKView::onRemoveBCFromSelection() {
  if (selectedNodes_.empty()) {
    qDebug() << "No nodes selected for BC removal";
    return;
  }

  auto& pm = Module::ProjectManager::instance();

  if (!pm.stressData().getCurrentStress()) {
    qDebug() << "Error: No active stress period";
    selectedNodes_.clear();
    updateNodeSelectionOverlay();
    return;
  }

  // Convert set to vector
  std::vector<long> nodeList(selectedNodes_.begin(), selectedNodes_.end());

  // Remove BC assignments - single call handles everything
  pm.removeNodeAssignments(nodeList);

  qDebug() << "Removed BC from" << nodeList.size() << "nodes";

  // Clear selection and update overlays
  selectedNodes_.clear();
  updateNodeSelectionOverlay();
  updateBCNodeOverlay();
}


void VTKView::setViewMode(const ViewMode mode, Model::HydroProperty property) {
  currentViewMode_ = mode;
  currentProperty_ = property;

  if (mode == ViewMode::Material) {
    // ✅ MATERIAL VIEW: Show material coloring, hide property legend
    setMaterialColoring();

    // Hide property legend
    if (propertyLegendActor_) {
      propertyLegendActor_->SetVisibility(false);
    }

  } else {
    // ✅ PROPERTY VIEW: Ensure property arrays exist
    ensurePropertyArrays();

    // ✅ CRITICAL: Only update from GridData if arrays are stale
    // Check if property arrays need updating
    auto cd = grid_->GetCellData();
    const char* propertyNames[] = {"Kx",
                                   "Ky",
                                   "Kz",
                                   "Porosity",
                                   "Ss",
                                   "AlphaX",
                                   "BetaX",
                                   "AlphaY",
                                   "BetaY",
                                   "AlphaZ",
                                   "BetaZ",
                                   "AlphaM",
                                   "BetaM",
                                   "SaturatedContent",
                                   "ResidualContent",
                                   "Longitudinal",
                                   "Transverse",
                                   "Diffusion",
                                   "BulkDensity",
                                   "DistributionCoef"};
    int propIndex = static_cast<int>(property);
    auto propArray = vtkFloatArray::SafeDownCast(cd->GetArray(propertyNames[propIndex]));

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
    if (propertyLegendActor_) {
      propertyLegendActor_->SetVisibility(true);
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
  bool propertyChanged = (currentProperty_ != property);

  currentProperty_ = property;

  // ✅ If property changed, reset custom scale (use auto range for new property)
  if (propertyChanged) {
    hasCustomColorScale_ = false;
    qDebug() << "Property changed - resetting to auto color scale";
  }

  // Apply property coloring (will use custom range if still set for same property)
  applyPropertyColoring(property);
  vtkWidget_->renderWindow()->Render();
}


void VTKView::applyPropertyColoring(Model::HydroProperty property) {
  if (!grid_) {
    return;
  }

  // Map property enum to array name
  const char* propertyNames[] = {"Kx",
                                 "Ky",
                                 "Kz",
                                 "Porosity",
                                 "Ss",
                                 "AlphaX",
                                 "BetaX",
                                 "AlphaY",
                                 "BetaY",
                                 "AlphaZ",
                                 "BetaZ",
                                 "AlphaM",
                                 "BetaM",
                                 "SaturatedContent",
                                 "ResidualContent",
                                 "Longitudinal",
                                 "Transverse",
                                 "Diffusion",
                                 "BulkDensity",
                                 "DistributionCoef"};

  int propIndex = static_cast<int>(property);
  const char* arrayName = propertyNames[propIndex];

  // ✅ ALWAYS check grid_ for property arrays
  auto propertyArray = grid_->GetCellData()->GetArray(arrayName);
  if (!propertyArray) {
    qDebug() << "Property array not found on grid_:" << arrayName;
    ensurePropertyArrays();
    propertyArray = grid_->GetCellData()->GetArray(arrayName);
    if (!propertyArray) {
      qDebug() << "Failed to create property array:" << arrayName;
      return;
    }
  }

  // ✅ CRITICAL: Mark array as modified and force pipeline update
  propertyArray->Modified();
  grid_->GetCellData()->Modified();
  grid_->Modified();

  // ✅ Force all filters to update and propagate the property array
  if (clipX_) {
    clipX_->Modified();
    clipX_->Update();
  }
  if (clipY_) {
    clipY_->Modified();
    clipY_->Update();
  }
  if (clipZ_) {
    clipZ_->Modified();
    clipZ_->Update();
  }
  if (surfFilter_) {
    surfFilter_->Modified();
    surfFilter_->Update();
  }

  // ✅ Determine which range to use
  double minValue, maxValue;
  bool logScale;

  if (hasCustomColorScale_ && currentProperty_ == property) {
    minValue = customMinValue_;
    maxValue = customMaxValue_;
    logScale = useLogScale_;
    qDebug() << "Using custom color scale:" << minValue << "to" << maxValue << "(log:" << logScale << ")";
  } else {
    double range[2];
    propertyArray->GetRange(range);
    minValue = range[0];
    maxValue = range[1];
    logScale = false;

    qDebug() << "Auto-calculated range from grid_:" << minValue << "to" << maxValue << "for" << arrayName;
  }

  // ✅ SANITY CHECK
  if (std::abs(minValue - maxValue) < 1e-10) {
    qDebug() << "WARNING: Property array has constant value:" << minValue;
    maxValue = minValue + 1.0;
  }

  // Update stored range
  currentPropertyMin_ = minValue;
  currentPropertyMax_ = maxValue;

  // Create lookup table with determined range
  createPropertyLookupTable(minValue, maxValue, logScale);

  // ✅ CRITICAL: Get the actual datasets that the mappers are using
  vtkDataSet* surfaceData = surfFilter_ ? surfFilter_->GetOutput() : nullptr;
  vtkDataSet* volumeData = nullptr;

  if (clipZ_)
    volumeData = clipZ_->GetOutput();
  else if (clipY_)
    volumeData = clipY_->GetOutput();
  else if (clipX_)
    volumeData = clipX_->GetOutput();
  else
    volumeData = grid_;

  // ✅ DEBUG: Check if property array exists on the mapper's input
  if (surfaceData) {
    auto arr = surfaceData->GetCellData()->GetArray(arrayName);
    qDebug() << "Surface data has" << arrayName << "array:" << (arr != nullptr)
        << "(cells:" << surfaceData->GetNumberOfCells() << ")";
    if (arr) {
      double r[2];
      arr->GetRange(r);
      qDebug() << "  Surface array range:" << r[0] << "to" << r[1];
    }
  }

  if (volumeData) {
    auto arr = volumeData->GetCellData()->GetArray(arrayName);
    qDebug() << "Volume data has" << arrayName << "array:" << (arr != nullptr)
        << "(cells:" << volumeData->GetNumberOfCells() << ")";
    if (arr) {
      double r[2];
      arr->GetRange(r);
      qDebug() << "  Volume array range:" << r[0] << "to" << r[1];
    }
  }

  // ✅ Apply to surface mapper
  if (surfaceActor_ && surfaceData && surfaceData->GetCellData()->GetArray(arrayName)) {
    auto mapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
    if (mapper) {
      mapper->SetScalarModeToUseCellFieldData();
      mapper->SelectColorArray(arrayName);
      mapper->SetScalarVisibility(true);
      mapper->SetColorModeToMapScalars();
      mapper->SetScalarRange(minValue, maxValue);
      mapper->Modified();
      qDebug() << "✓ Surface mapper configured for" << arrayName;
    }
  }

  // ✅ Apply to volume mapper
  if (volumeActor_ && volumeData && volumeData->GetCellData()->GetArray(arrayName)) {
    auto mapper = vtkDataSetMapper::SafeDownCast(volumeActor_->GetMapper());
    if (mapper) {
      mapper->SetScalarModeToUseCellFieldData();
      mapper->SelectColorArray(arrayName);
      mapper->SetScalarVisibility(true);
      mapper->SetColorModeToMapScalars();
      mapper->SetScalarRange(minValue, maxValue);
      mapper->Modified();
      qDebug() << "✓ Volume mapper configured for" << arrayName;
    }
  }

  // Update property legend
  if (propertyLegendActor_) {
    if (surfaceActor_) {
      auto mapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
      if (mapper) {
        propertyLegendActor_->SetLookupTable(mapper->GetLookupTable());
      }
    }
    propertyLegendActor_->SetTitle(Model::getHydroPropertyDisplayName(property).c_str());
  }

  vtkWidget_->renderWindow()->Render();
}

void VTKView::createPropertyLookupTable(const double minValue, const double maxValue, const bool logScale) {
  auto lut = vtkSmartPointer<vtkLookupTable>::New();

  if (logScale && minValue > 0) {
    lut->SetScaleToLog10();
  } else {
    lut->SetScaleToLinear();
  }

  // Rainbow color scheme (blue -> cyan -> green -> yellow -> red)
  lut->SetHueRange(0.667, 0.0);
  lut->SetSaturationRange(1.0, 1.0);
  lut->SetValueRange(1.0, 1.0);
  lut->SetTableRange(minValue, maxValue);
  lut->SetNumberOfTableValues(256);
  lut->Build();

  // ✅ Apply to BOTH surface and volume mappers
  if (surfaceActor_) {
    auto mapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
    if (mapper) {
      mapper->SetLookupTable(lut);
      mapper->SetScalarRange(minValue, maxValue); // ✅ Set explicit range
    }
  }

  if (volumeActor_) {
    auto volMapper = vtkDataSetMapper::SafeDownCast(volumeActor_->GetMapper());
    if (volMapper) {
      volMapper->SetLookupTable(lut);
      volMapper->SetScalarRange(minValue, maxValue); // ✅ Set explicit range
    }
  }

  // Create or update scalar bar (legend)
  if (!propertyLegendActor_) {
    propertyLegendActor_ = vtkSmartPointer<vtkScalarBarActor>::New();
    propertyLegendActor_->SetLookupTable(lut);
    propertyLegendActor_->SetNumberOfLabels(5);

    // Position at bottom-right corner of viewport
    propertyLegendActor_->SetWidth(0.12);
    propertyLegendActor_->SetHeight(0.5);
    propertyLegendActor_->SetPosition(0.87, 0.25);

    // Text properties
    propertyLegendActor_->GetLabelTextProperty()->SetFontSize(10);
    propertyLegendActor_->GetTitleTextProperty()->SetFontSize(12);
    propertyLegendActor_->GetTitleTextProperty()->SetBold(true);

    renderer_->AddViewProp(propertyLegendActor_);
  } else {
    propertyLegendActor_->SetLookupTable(lut);
  }

  propertyLegendActor_->SetVisibility(true);
}

void VTKView::onAssignBCToSelectionAllLayers(const int bcId, int minLayer, int maxLayer) {
  if (selectedNodes_.empty()) {
    qDebug() << "No nodes selected for BC assignment";
    return;
  }

  auto& pm = Module::ProjectManager::instance();

  if (!pm.stressData().getCurrentStress()) {
    qDebug() << "Error: No active stress period. Please create a stress first.";
    selectedNodes_.clear();
    updateNodeSelectionOverlay();
    return;
  }

  auto& gridData = pm.gridData();
  int nx = gridData.nx();
  int ny = gridData.ny();
  int nz = gridData.nz();

  // ✅ CRITICAL: Determine which axis direction based on current view
  Axis layerAxis;
  int maxCellLayers = 0;
  bool propagateIncreasing = false;

  switch (currentViewDirection_) {
    case ViewDirection::Top:
      layerAxis = Axis::Z;
      maxCellLayers = nz;
      propagateIncreasing = false;
      break;
    case ViewDirection::Bottom:
      layerAxis = Axis::Z;
      maxCellLayers = nz;
      propagateIncreasing = true;
      break;
    case ViewDirection::Front:
      layerAxis = Axis::Y;
      maxCellLayers = ny;
      propagateIncreasing = true;
      break;
    case ViewDirection::Back:
      layerAxis = Axis::Y;
      maxCellLayers = ny;
      propagateIncreasing = false;
      break;
    case ViewDirection::Left:
      layerAxis = Axis::X;
      maxCellLayers = nx;
      propagateIncreasing = true;
      break;
    case ViewDirection::Right:
      layerAxis = Axis::X;
      maxCellLayers = nx;
      propagateIncreasing = false;
      break;
  }

  // Validate CELL layer range
  if (minLayer < 1)
    minLayer = 1;
  if (maxLayer > maxCellLayers)
    maxLayer = maxCellLayers;
  if (minLayer > maxLayer)
    minLayer = maxLayer;

  qDebug() << "=== BC Assignment All Layers ===";
  qDebug() << "View direction:" << static_cast<int>(currentViewDirection_);
  qDebug() << "Layer axis:" << static_cast<int>(layerAxis);
  qDebug() << "Propagate increasing:" << propagateIncreasing;
  qDebug() << "Cell layer range:" << minLayer << "to" << maxLayer << "(max cell layers:" << maxCellLayers << ")";

  // Collect all nodes across layers
  std::unordered_set<vtkIdType> allLayerNodes;

  for (vtkIdType nodeId : selectedNodes_) {
    // Get the 3D grid indices (i, j, k) for this node
    int nodesPerLayer = (nx + 1) * (ny + 1);
    int k = nodeId / nodesPerLayer;
    int remainder = nodeId % nodesPerLayer;
    int j = remainder / (nx + 1);
    int i = remainder % (nx + 1);

    // Determine which NODE LAYER this selected node is in (1-based)
    int selectedNodeLayer = 0;
    switch (layerAxis) {
      case Axis::X:
        selectedNodeLayer = i + 1;
        break;
      case Axis::Y:
        selectedNodeLayer = j + 1;
        break;
      case Axis::Z:
        selectedNodeLayer = k + 1;
        break;
    }

    // Propagate from selected layer in the direction AWAY from viewer
    int startNodeLayer, endNodeLayer;

    if (propagateIncreasing) {
      startNodeLayer = selectedNodeLayer;
      endNodeLayer = maxCellLayers + 1;
    } else {
      startNodeLayer = 1;
      endNodeLayer = selectedNodeLayer;
    }

    // Add all nodes in the propagation range
    for (int targetNodeLayer = startNodeLayer; targetNodeLayer <= endNodeLayer; ++targetNodeLayer) {
      if (targetNodeLayer < 1 || targetNodeLayer > maxCellLayers + 1) {
        continue;
      }

      vtkIdType targetNodeId;

      switch (layerAxis) {
        case Axis::X:
          targetNodeId = (targetNodeLayer - 1) + j * (nx + 1) + k * (nx + 1) * (ny + 1);
          break;
        case Axis::Y:
          targetNodeId = i + (targetNodeLayer - 1) * (nx + 1) + k * (nx + 1) * (ny + 1);
          break;
        case Axis::Z:
          targetNodeId = i + j * (nx + 1) + (targetNodeLayer - 1) * (nx + 1) * (ny + 1);
          break;
      }

      if (targetNodeId >= 0 && targetNodeId < grid_->GetNumberOfPoints()) {
        allLayerNodes.insert(targetNodeId);
      }
    }
  }

  qDebug() << "Total propagated nodes:" << allLayerNodes.size();

  // Filter to only boundary nodes
  std::vector<vtkIdType> boundaryNodes = filterBoundaryNodes(allLayerNodes);

  qDebug() << "Boundary nodes after filtering:" << boundaryNodes.size();

  if (boundaryNodes.empty()) {
    qDebug() << "Warning: None of the propagated nodes are on the boundary";
    selectedNodes_.clear();
    updateNodeSelectionOverlay();
    return;
  }

  // ✅ FIXED: Use assignBCToNodes instead of assignBCToNodeInStress
  std::vector<long> boundaryNodesVTK(boundaryNodes.begin(), boundaryNodes.end());
  pm.assignBCToNodes(bcId, boundaryNodesVTK);

  qDebug() << "Assigned BC" << bcId << "to" << boundaryNodes.size() << "boundary nodes across layers";

  // Clear selection and update overlays
  selectedNodes_.clear();
  updateNodeSelectionOverlay();
  updateBCNodeOverlay();
}

void VTKView::onRemoveBCFromSelectionAllLayers(int minLayer, int maxLayer) {
  if (selectedNodes_.empty()) {
    qDebug() << "No nodes selected for BC removal";
    return;
  }

  auto& pm = Module::ProjectManager::instance();

  if (!pm.stressData().getCurrentStress()) {
    qDebug() << "Error: No active stress period";
    selectedNodes_.clear();
    updateNodeSelectionOverlay();
    return;
  }

  auto& gridData = pm.gridData();
  int nx = gridData.nx();
  int ny = gridData.ny();
  int nz = gridData.nz();

  // ✅ CRITICAL: Determine which axis direction based on current view
  Axis layerAxis;
  int maxCellLayers = 0;
  bool propagateIncreasing = false;

  switch (currentViewDirection_) {
    case ViewDirection::Top:
      layerAxis = Axis::Z;
      maxCellLayers = nz;
      propagateIncreasing = false;
      break;
    case ViewDirection::Bottom:
      layerAxis = Axis::Z;
      maxCellLayers = nz;
      propagateIncreasing = true;
      break;
    case ViewDirection::Front:
      layerAxis = Axis::Y;
      maxCellLayers = ny;
      propagateIncreasing = true;
      break;
    case ViewDirection::Back:
      layerAxis = Axis::Y;
      maxCellLayers = ny;
      propagateIncreasing = false;
      break;
    case ViewDirection::Left:
      layerAxis = Axis::X;
      maxCellLayers = nx;
      propagateIncreasing = true;
      break;
    case ViewDirection::Right:
      layerAxis = Axis::X;
      maxCellLayers = nx;
      propagateIncreasing = false;
      break;
  }

  // Validate CELL layer range
  if (minLayer < 1)
    minLayer = 1;
  if (maxLayer > maxCellLayers)
    maxLayer = maxCellLayers;
  if (minLayer > maxLayer)
    minLayer = maxLayer;

  // Collect all nodes across layers
  std::unordered_set<vtkIdType> allLayerNodes;

  for (vtkIdType nodeId : selectedNodes_) {
    int nodesPerLayer = (nx + 1) * (ny + 1);
    int k = nodeId / nodesPerLayer;
    int remainder = nodeId % nodesPerLayer;
    int j = remainder / (nx + 1);
    int i = remainder % (nx + 1);

    int selectedNodeLayer = 0;
    switch (layerAxis) {
      case Axis::X:
        selectedNodeLayer = i + 1;
        break;
      case Axis::Y:
        selectedNodeLayer = j + 1;
        break;
      case Axis::Z:
        selectedNodeLayer = k + 1;
        break;
    }

    int startNodeLayer, endNodeLayer;

    if (propagateIncreasing) {
      startNodeLayer = selectedNodeLayer;
      endNodeLayer = maxCellLayers + 1;
    } else {
      startNodeLayer = 1;
      endNodeLayer = selectedNodeLayer;
    }

    for (int targetNodeLayer = startNodeLayer; targetNodeLayer <= endNodeLayer; ++targetNodeLayer) {
      if (targetNodeLayer < 1 || targetNodeLayer > maxCellLayers + 1) {
        continue;
      }

      vtkIdType targetNodeId;

      switch (layerAxis) {
        case Axis::X:
          targetNodeId = (targetNodeLayer - 1) + j * (nx + 1) + k * (nx + 1) * (ny + 1);
          break;
        case Axis::Y:
          targetNodeId = i + (targetNodeLayer - 1) * (nx + 1) + k * (nx + 1) * (ny + 1);
          break;
        case Axis::Z:
          targetNodeId = i + j * (nx + 1) + (targetNodeLayer - 1) * (nx + 1) * (ny + 1);
          break;
      }

      if (targetNodeId >= 0 && targetNodeId < grid_->GetNumberOfPoints()) {
        allLayerNodes.insert(targetNodeId);
      }
    }
  }

  // Convert set to vector
  std::vector<long> nodeList(allLayerNodes.begin(), allLayerNodes.end());

  // ✅ FIXED: Use removeNodeAssignments instead of removeBCFromNodeInStress
  pm.removeNodeAssignments(nodeList);

  qDebug() << "Removed BC from" << nodeList.size() << "nodes across layers";

  // Clear selection and update overlays
  selectedNodes_.clear();
  updateNodeSelectionOverlay();
  updateBCNodeOverlay();
}

void VTKView::setMaterialVisible(const int materialId, const bool visible) {
  if (!grid_ || !volumeActor_ || !renderer_) {
    qDebug() << "Cannot set material visibility: grid or actors not ready";
    return;
  }

  // Track visibility state
  materialVisibility_[materialId] = visible;

  // Get cell data from grid
  auto* cellData = grid_->GetCellData();
  if (!cellData) {
    qDebug() << "Warning: No cell data";
    return;
  }

  auto* matIdArray = vtkIntArray::SafeDownCast(cellData->GetArray("MaterialId"));
  if (!matIdArray) {
    qDebug() << "Warning: MaterialId array not found";
    return;
  }

  // Create or update visibility array
  vtkSmartPointer<vtkUnsignedCharArray> visibilityArray =
      vtkUnsignedCharArray::SafeDownCast(cellData->GetArray("CellVisibility"));

  if (!visibilityArray) {
    visibilityArray = vtkSmartPointer<vtkUnsignedCharArray>::New();
    visibilityArray->SetName("CellVisibility");
    visibilityArray->SetNumberOfComponents(1);
    visibilityArray->SetNumberOfTuples(grid_->GetNumberOfCells());
    cellData->AddArray(visibilityArray);
  }

  // Update visibility for ALL cells
  for (vtkIdType cellId = 0; cellId < grid_->GetNumberOfCells(); ++cellId) {
    int cellMatId = matIdArray->GetValue(cellId);

    bool matVisible = true;
    auto it = materialVisibility_.find(cellMatId);
    if (it != materialVisibility_.end()) {
      matVisible = it->second;
    }

    visibilityArray->SetValue(cellId, matVisible ? 1 : 0);
  }

  visibilityArray->Modified();
  cellData->Modified();
  grid_->Modified();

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
  const auto& wells = pm.wellData().getAllWells();
  const auto* stress = pm.stressData().getCurrentStress();

  // ✅ Handle "NotAssigned" case (wells not in stress or inactive)
  if (wellType == "NotAssigned") {
    for (const auto& well : wells) {
      if (!stress) {
        // No stress - all wells are not assigned
        wellVisualizer_->setWellVisible(well.id(), visible);
      } else {
        const auto* assignment = stress->getWellAssignment(well.id());
        // Not assigned if: not in stress OR inactive
        if (!assignment || !assignment->isActive()) {
          wellVisualizer_->setWellVisible(well.id(), visible);
        }
      }
    }
    vtkWidget_->renderWindow()->Render();
    return;
  }

  // ✅ Handle assigned well types (requires active stress)
  if (!stress) {
    return; // No stress - no assigned wells to show/hide
  }

  for (const auto& well : wells) {
    const auto* assignment = stress->getWellAssignment(well.id());
    if (!assignment || !assignment->isActive()) {
      continue; // Skip not assigned wells
    }

    bool matches = false;
    if (wellType == "Pumping" && assignment->hasPumping() && !assignment->isMonitoring()) {
      matches = true;
    } else if (wellType == "Monitoring" && assignment->isMonitoring() && !assignment->hasPumping()) {
      matches = true;
    } else if (wellType == "Both" && assignment->hasPumping() && assignment->isMonitoring()) {
      matches = true;
    }

    if (matches) {
      wellVisualizer_->setWellVisible(well.id(), visible);
    }
  }

  vtkWidget_->renderWindow()->Render();
}

void VTKView::setBoundaryConditionVisible(const int bcId, const bool visible) {
  bcVisibility_[bcId] = visible;

  qDebug() << "BC" << bcId << (visible ? "shown" : "hidden");

  // ✅ Rebuild BC overlay with new visibility settings
  updateBCNodeOverlay();
}

void VTKView::setVisibleLayerRange(int minLayer, int maxLayer) {
  if (!grid_)
    return;

  // Get grid dimensions
  auto& gridData = Module::ProjectManager::instance().gridData();
  int nx = gridData.nx();
  int ny = gridData.ny();
  int nz = gridData.nz();

  // Store the layer range
  visibleMinLayer_ = minLayer;
  visibleMaxLayer_ = maxLayer;

  // Determine which axis to filter based on view direction
  int maxLayers = 0;
  Axis filterAxis;

  switch (currentViewDirection_) {
    case ViewDirection::Top:
    case ViewDirection::Bottom:
      maxLayers = nz;
      filterAxis = Axis::Z;
      break;

    case ViewDirection::Front:
    case ViewDirection::Back:
      maxLayers = ny;
      filterAxis = Axis::Y;
      break;

    case ViewDirection::Left:
    case ViewDirection::Right:
      maxLayers = nx;
      filterAxis = Axis::X;
      break;
  }

  // Validate layer range
  if (minLayer < 1)
    minLayer = 1;
  if (maxLayer > maxLayers)
    maxLayer = maxLayers;
  if (minLayer > maxLayer)
    minLayer = maxLayer;

  // If showing all layers, disable filtering
  if (minLayer == 1 && maxLayer == maxLayers) {
    // Clear visibility filtering - show all cells
    auto cd = grid_->GetCellData();
    if (cd->HasArray("LayerVisibility")) {
      cd->RemoveArray("LayerVisibility");
    }

    // Rebuild actors without threshold
    rebuildClipPipeline();
    renderer_->RemoveActor(surfaceActor_);
    renderer_->RemoveActor(volumeActor_);
    rebuildSurfaceAndVolumeActors();

    // ✅ FIX: Only update material arrays, don't apply coloring yet
    if (grid_) {
      auto cd = grid_->GetCellData();
      auto& materialData = Module::ProjectManager::instance();
      const auto& cellAssignments = materialData.materialData().getAllCellAssignments();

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
        if (it != cellAssignments.end()) {
          matId->SetValue(i, it->second);
        } else {
          matId->SetValue(i, 0);
        }
      }

      refreshMaterialIndexArray();
      grid_->Modified();
    }

    if (cellBoundariesVisible_) {
      if (surfaceActor_)
        surfaceActor_->GetProperty()->SetEdgeVisibility(true);
      if (volumeActor_)
        volumeActor_->GetProperty()->SetEdgeVisibility(true);
    }
    if (worldAxes_)
      renderer_->AddActor(worldAxes_);

    // ✅ CRITICAL: Restore current view mode
    if (currentViewMode_ == ViewMode::Property) {
      applyPropertyColoring(currentProperty_);
    } else {
      setMaterialColoring();
    }

    vtkWidget_->renderWindow()->Render();
    return;
  }

  // Create visibility array based on layer indices
  auto cd = grid_->GetCellData();
  auto visibility = vtkSmartPointer<vtkUnsignedCharArray>::New();
  visibility->SetName("LayerVisibility");
  visibility->SetNumberOfTuples(grid_->GetNumberOfCells());

  // Mark cells as visible based on their layer index in the viewing direction
  for (vtkIdType cellId = 0; cellId < grid_->GetNumberOfCells(); ++cellId) {
    int layerIndex = 0;

    switch (filterAxis) {
      case Axis::X: {
        int i = cellId % nx;
        layerIndex = i + 1;
        break;
      }
      case Axis::Y: {
        int j = (cellId % (nx * ny)) / nx;
        layerIndex = j + 1;
        break;
      }
      case Axis::Z: {
        int k = cellId / (nx * ny);
        layerIndex = k + 1;
        break;
      }
    }

    if (layerIndex >= minLayer && layerIndex <= maxLayer) {
      visibility->SetValue(cellId, 1);
    } else {
      visibility->SetValue(cellId, 0);
    }
  }

  cd->AddArray(visibility);

  // Use vtkThreshold to extract only visible cells
  auto threshold = vtkSmartPointer<vtkThreshold>::New();
  threshold->SetInputData(grid_);
  threshold->SetInputArrayToProcess(0, 0, 0, vtkDataObject::FIELD_ASSOCIATION_CELLS, "LayerVisibility");
  threshold->SetLowerThreshold(1);
  threshold->SetUpperThreshold(1);
  threshold->Update();

  // Update volume mapper with thresholded data
  auto volMapper = vtkSmartPointer<vtkDataSetMapper>::New();
  volMapper->SetInputConnection(threshold->GetOutputPort());
  volMapper->SetScalarModeToUseCellData();
  volMapper->SetScalarVisibility(false);

  if (volumeActor_) {
    renderer_->RemoveActor(volumeActor_);
  }
  volumeActor_ = vtkSmartPointer<vtkActor>::New();
  volumeActor_->SetMapper(volMapper);
  volumeActor_->GetProperty()->SetOpacity(1.0);
  renderer_->AddActor(volumeActor_);

  // Update surface with thresholded data
  auto surfFilter = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
  surfFilter->SetInputConnection(threshold->GetOutputPort());
  surfFilter->PassThroughCellIdsOn();
  surfFilter->PassThroughPointIdsOn();
  surfFilter->Update();

  surfFilter_ = surfFilter;

  auto surfMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  surfMapper->SetInputConnection(surfFilter->GetOutputPort());
  surfMapper->SetScalarModeToUseCellData();
  surfMapper->SetScalarVisibility(false);

  if (surfaceActor_) {
    renderer_->RemoveActor(surfaceActor_);
  }
  surfaceActor_ = vtkSmartPointer<vtkActor>::New();
  surfaceActor_->SetMapper(surfMapper);
  surfaceActor_->GetProperty()->SetOpacity(1.0);
  renderer_->AddActor(surfaceActor_);

  // ✅ FIX: Only update material arrays, don't apply coloring yet
  if (grid_) {
    auto cd = grid_->GetCellData();
    auto& materialData = Module::ProjectManager::instance();
    const auto& cellAssignments = materialData.materialData().getAllCellAssignments();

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
      if (it != cellAssignments.end()) {
        matId->SetValue(i, it->second);
      } else {
        matId->SetValue(i, 0);
      }
    }

    refreshMaterialIndexArray();
    grid_->Modified();
  }

  if (cellBoundariesVisible_) {
    if (surfaceActor_) {
      surfaceActor_->GetProperty()->SetEdgeVisibility(true);
      surfaceActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
    }
    if (volumeActor_) {
      volumeActor_->GetProperty()->SetEdgeVisibility(true);
      volumeActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
    }
  }

  if (worldAxes_) {
    renderer_->AddActor(worldAxes_);
  }

  // ✅ CRITICAL: Restore current view mode AFTER rebuilding actors
  if (currentViewMode_ == ViewMode::Property) {
    qDebug() << "Restoring property view mode after layer change";
    applyPropertyColoring(currentProperty_);
  } else {
    setMaterialColoring();
  }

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

  // Recalculate camera to maintain distance
  camera->OrthogonalizeViewUp();
  renderer_->ResetCameraClippingRange();

  vtkWidget_->renderWindow()->Render();
}

void VTKView::selectNodesInPolygon() {
  if (!grid_ || !surfFilter_ || polygonPoints_.empty()) {
    qDebug() << "Cannot select nodes: grid or surface filter not ready";
    return;
  }

  auto surfOutput = surfFilter_->GetOutput();
  if (!surfOutput) {
    qDebug() << "No surface output available";
    return;
  }

  // Get the original point IDs array to map surface nodes to volume nodes
  auto origPointIds = vtkIdTypeArray::SafeDownCast(surfOutput->GetPointData()->GetArray("vtkOriginalPointIds"));

  if (!origPointIds) {
    qDebug() << "Warning: No original point IDs found - selecting from grid directly";
    // Fallback: use grid points
    vtkIdType numPoints = grid_->GetNumberOfPoints();
    int selectedCount = 0;

    for (vtkIdType nodeId = 0; nodeId < numPoints; ++nodeId) {
      double worldPos[3];
      grid_->GetPoint(nodeId, worldPos);
      if (!renderer_) {
        qDebug() << "ERROR: Renderer is null";
        return;
      }
      renderer_->SetWorldPoint(worldPos[0], worldPos[1], worldPos[2], 1.0);
      renderer_->WorldToDisplay();

      double* displayPos = renderer_->GetDisplayPoint();
      int x = static_cast<int>(displayPos[0]);
      int y = static_cast<int>(displayPos[1]);

      if (isPointInPolygon(x, y)) {
        selectedNodes_.insert(nodeId);
        selectedCount++;
      }
    }

    updateNodeSelectionOverlay();
    qDebug() << "Polygon selected" << selectedCount << "nodes (from grid). Total:" << selectedNodes_.size();
    return;
  }
  // ✅ SELECT ONLY SURFACE NODES
  int selectedCount = 0;
  vtkIdType numSurfacePoints = surfOutput->GetNumberOfPoints();

  qDebug() << "Selecting from" << numSurfacePoints << "surface nodes...";

  for (vtkIdType surfPtId = 0; surfPtId < numSurfacePoints; ++surfPtId) {
    double worldPos[3];
    surfOutput->GetPoint(surfPtId, worldPos);

    // Convert world coordinates to display coordinates
    renderer_->SetWorldPoint(worldPos[0], worldPos[1], worldPos[2], 1.0);
    renderer_->WorldToDisplay();

    double* displayPos = renderer_->GetDisplayPoint();
    int x = static_cast<int>(displayPos[0]);
    int y = static_cast<int>(displayPos[1]);

    // Check if point is inside polygon
    if (isPointInPolygon(x, y)) {
      // Get the original volume grid node ID
      vtkIdType volumeNodeId = origPointIds->GetValue(surfPtId);
      selectedNodes_.insert(volumeNodeId);
      selectedCount++;
    }
  }

  updateNodeSelectionOverlay();

  qDebug() << "Polygon selected" << selectedCount << "surface nodes. Total:" << selectedNodes_.size();
}

void VTKView::selectCellsInPolygon() const {
  if (!grid_ || !selection_ || polygonPoints_.empty())
    return;

  int selectedCount = 0;

  // Get the number of cells
  vtkIdType numCells = grid_->GetNumberOfCells();

  for (vtkIdType cellId = 0; cellId < numCells; ++cellId) {
    // Get cell center
    double center[3] = {0, 0, 0};

    vtkCell* cell = grid_->GetCell(cellId);
    if (!cell)
      continue;

    // Calculate cell center (average of all points)
    vtkPoints* points = cell->GetPoints();
    int numPts = points->GetNumberOfPoints();

    for (int i = 0; i < numPts; ++i) {
      double pt[3];
      points->GetPoint(i, pt);
      center[0] += pt[0];
      center[1] += pt[1];
      center[2] += pt[2];
    }

    center[0] /= numPts;
    center[1] /= numPts;
    center[2] /= numPts;

    // Convert world coordinates to display coordinates
    renderer_->SetWorldPoint(center[0], center[1], center[2], 1.0);
    renderer_->WorldToDisplay();

    double* displayPos = renderer_->GetDisplayPoint();
    int x = static_cast<int>(displayPos[0]);
    int y = static_cast<int>(displayPos[1]);

    // Check if cell center is inside polygon
    if (isPointInPolygon(x, y)) {
      selection_->AddPickedCell(cellId);
      selectedCount++;
    }
  }

  selection_->UpdateCellOverlay(renderer_, grid_);
  vtkWidget_->renderWindow()->Render();

  qDebug() << "Polygon selected" << selectedCount << "cells. Total:" << selection_->GetPickedCells().size();
}

bool VTKView::isPointInPolygon(const int x, const int y) const {
  if (polygonPoints_.size() < 3)
    return false;

  // Ray casting algorithm
  int intersections = 0;
  int n = static_cast<int>(polygonPoints_.size());

  for (int i = 0; i < n; ++i) {
    int j = (i + 1) % n;

    int x1 = polygonPoints_[i].GetX();
    int y1 = polygonPoints_[i].GetY();
    int x2 = polygonPoints_[j].GetX();
    int y2 = polygonPoints_[j].GetY();

    // Check if the ray crosses this edge
    if (((y1 <= y && y < y2) || (y2 <= y && y < y1)) && (x < (x2 - x1) * (y - y1) / (y2 - y1) + x1)) {
      intersections++;
    }
  }

  // Odd number of intersections = inside polygon
  return (intersections % 2) == 1;
}

void VTKView::setupDefaultPipeline() {
  renderer_->SetBackground(0.1, 0.1, 0.15);

  // Small orientation marker widget (corner indicator)
  auto orientationAxes = vtkSmartPointer<vtkAxesActor>::New();
  auto omw = vtkSmartPointer<vtkOrientationMarkerWidget>::New();
  omw->SetOrientationMarker(orientationAxes);
  omw->SetInteractor(vtkWidget_->interactor());
  omw->SetViewport(0.0, 0.0, 0.2, 0.2); // Bottom-left corner, 20% size
  omw->SetEnabled(1);
  omw->SetInteractive(0);

  // CREATE and CONFIGURE the large world coordinate axes
  worldAxes_ = vtkSmartPointer<vtkAxesActor>::New();

  // Set initial length (will be updated when grid is created)
  worldAxes_->SetTotalLength(100.0, 100.0, 100.0);
  worldAxes_->SetShaftTypeToLine();
  worldAxes_->SetAxisLabels(1); // Show X, Y, Z labels
  worldAxes_->SetCylinderRadius(0.02);

  // Set axis colors - Red X, Green Y, Blue Z
  worldAxes_->GetXAxisCaptionActor2D()->GetCaptionTextProperty()->SetColor(1.0, 0.0, 0.0);
  worldAxes_->GetYAxisCaptionActor2D()->GetCaptionTextProperty()->SetColor(0.0, 1.0, 0.0);
  worldAxes_->GetZAxisCaptionActor2D()->GetCaptionTextProperty()->SetColor(0.0, 0.0, 1.0);

  // Control text size using FontSize AND FontFamilyAsString
  auto setupTextProperty = [](vtkCaptionActor2D* caption) {
    auto textProp = caption->GetCaptionTextProperty();
    textProp->SetFontSize(10); // Try smaller size
    textProp->BoldOn();
    textProp->ShadowOff(); // Remove shadow for cleaner look
    textProp->ItalicOff();
    // Set font family to ensure consistent sizing
    textProp->SetFontFamilyToArial();
  };

  setupTextProperty(worldAxes_->GetXAxisCaptionActor2D());
  setupTextProperty(worldAxes_->GetYAxisCaptionActor2D());
  setupTextProperty(worldAxes_->GetZAxisCaptionActor2D());

  // IMPORTANT: Adjust the caption scale to make text smaller
  worldAxes_->GetXAxisCaptionActor2D()->GetTextActor()->SetTextScaleModeToNone();
  worldAxes_->GetYAxisCaptionActor2D()->GetTextActor()->SetTextScaleModeToNone();
  worldAxes_->GetZAxisCaptionActor2D()->GetTextActor()->SetTextScaleModeToNone();

  // Alternative: Scale down the entire caption actor
  worldAxes_->GetXAxisCaptionActor2D()->SetHeight(0.05); // Height as fraction of viewport
  worldAxes_->GetYAxisCaptionActor2D()->SetHeight(0.05);
  worldAxes_->GetZAxisCaptionActor2D()->SetHeight(0.05);

  // ADD THE AXES TO THE RENDERER
  renderer_->AddActor(worldAxes_);
}

// ✅ NEW: Visualize BC-assigned nodes with colored spheres
void VTKView::updateBCNodeOverlay() {
  if (!grid_)
    return;

  // Remove old BC node visualization
  if (bcNodeActor_) {
    renderer_->RemoveActor(bcNodeActor_);
    bcNodeActor_ = nullptr;
  }

  // Get current stress
  auto& stressData = Module::ProjectManager::instance().stressData();
  const Model::Stress* currentStress = stressData.getCurrentStress();

  if (!currentStress) {
    vtkWidget_->renderWindow()->Render();
    return;
  }

  const auto& nodeBCAssignments = currentStress->nodeBCAssignments;

  if (nodeBCAssignments.empty()) {
    vtkWidget_->renderWindow()->Render();
    return;
  }

  // ✅ UPDATE BC COLORS from BC type definitions
  updateBCColors();

  // Calculate adaptive sphere size
  double bounds[6];
  grid_->GetBounds(bounds);
  double maxDim = std::max({bounds[1] - bounds[0], bounds[3] - bounds[2], bounds[5] - bounds[4]});
  double bcSphereRadius = maxDim * 0.012;
  std::unordered_map<int, std::array<unsigned char, 3>> bcColorCache;
  for (const auto& [bcId, qColor] : bcColors_) {
    bcColorCache[bcId] = {static_cast<unsigned char>(qColor.red()), static_cast<unsigned char>(qColor.green()),
                          static_cast<unsigned char>(qColor.blue())};
  }
  constexpr std::array<unsigned char, 3> defaultColor = {128, 128, 128};
  // Create points and colors for BC-assigned nodes
  auto points = vtkSmartPointer<vtkPoints>::New();
  auto colors = vtkSmartPointer<vtkUnsignedCharArray>::New();
  colors->SetNumberOfComponents(3);
  colors->SetName("Colors");

  int validNodeCount = 0;
  for (const auto& [nodeId, bcId] : nodeBCAssignments) {
    // ✅ CHECK VISIBILITY - skip hidden BCs
    auto visIt = bcVisibility_.find(bcId);
    if (visIt != bcVisibility_.end() && !visIt->second) {
      continue; // Skip this BC - it's hidden
    }

    if (nodeId >= grid_->GetNumberOfPoints()) {
      qDebug() << "Warning: Invalid node ID" << nodeId;
      continue;
    }

    double p[3];
    grid_->GetPoint(nodeId, p);
    points->InsertNextPoint(p);

    // ? PERFORMANCE: Use cached color array (no QColor allocation)
    auto colorIt = bcColorCache.find(bcId);
    if (colorIt != bcColorCache.end()) {
      colors->InsertNextTypedTuple(colorIt->second.data());
    } else {
      qDebug() << "Warning: No color found for BC ID" << bcId;
      colors->InsertNextTypedTuple(defaultColor.data());
    }
    validNodeCount++;
  }

  if (validNodeCount == 0) {
    vtkWidget_->renderWindow()->Render();
    return;
  }

  // Create polydata with points and colors
  auto polyData = vtkSmartPointer<vtkPolyData>::New();
  polyData->SetPoints(points);
  polyData->GetPointData()->SetScalars(colors);

  // Create spheres at each BC-assigned node
  auto sphereSource = vtkSmartPointer<vtkSphereSource>::New();
  sphereSource->SetRadius(bcSphereRadius);
  sphereSource->SetPhiResolution(10);
  sphereSource->SetThetaResolution(10);

  auto glyph = vtkSmartPointer<vtkGlyph3D>::New();
  glyph->SetInputData(polyData);
  glyph->SetSourceConnection(sphereSource->GetOutputPort());
  glyph->SetColorModeToColorByScalar();
  glyph->ScalingOff();
  glyph->Update();

  // Create mapper and actor
  auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  mapper->SetInputConnection(glyph->GetOutputPort());
  mapper->SetScalarModeToUsePointData();
  mapper->ScalarVisibilityOn();

  bcNodeActor_ = vtkSmartPointer<vtkActor>::New();
  bcNodeActor_->SetMapper(mapper);
  bcNodeActor_->GetProperty()->SetOpacity(0.85);

  renderer_->AddActor(bcNodeActor_);
  vtkWidget_->renderWindow()->Render();

  qDebug() << "Updated BC node overlay:" << validNodeCount
      << "visible nodes (total in stress:" << nodeBCAssignments.size() << ")";
}

std::vector<vtkIdType> VTKView::filterBoundaryNodes(const std::unordered_set<vtkIdType>& nodes) const {
  std::vector<vtkIdType> boundaryNodes;
  boundaryNodes.reserve(nodes.size());

  for (vtkIdType nodeId : nodes) {
    if (isNodeOnBoundary(nodeId)) {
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

  auto* cellData = grid_->GetCellData();
  if (!cellData) {
    qDebug() << "No cell data available";
    isRebuildingActors_ = false;
    return;
  }

  auto* visArray = vtkUnsignedCharArray::SafeDownCast(cellData->GetArray("CellVisibility"));

  // ✅ Save current camera position
  vtkCamera* camera = renderer_->GetActiveCamera();
  double camPos[3], camFocal[3], camViewUp[3];
  if (camera) {
    camera->GetPosition(camPos);
    camera->GetFocalPoint(camFocal);
    camera->GetViewUp(camViewUp);
  }

  // Remove old actors safely
  if (surfaceActor_) {
    renderer_->RemoveActor(surfaceActor_);
    surfaceActor_ = nullptr;
  }
  if (volumeActor_) {
    renderer_->RemoveActor(volumeActor_);
    volumeActor_ = nullptr;
  }

  // ✅ CRITICAL FIX: Always rebuild from scratch
  vtkSmartPointer<vtkUnstructuredGrid> workingGrid;

  // Start with clipped grid if clipping is enabled
  if (clipZ_) {
    clipZ_->Update();
    auto clipOutput = clipZ_->GetOutput();
    if (!clipOutput) {
      qDebug() << "ERROR: clipZ output is null";
      isRebuildingActors_ = false;
      return;
    }
    workingGrid = vtkSmartPointer<vtkUnstructuredGrid>::New();
    workingGrid->ShallowCopy(clipOutput);
  } else if (clipY_) {
    clipY_->Update();
    auto clipOutput = clipY_->GetOutput();
    if (!clipOutput) {
      qDebug() << "ERROR: clipY output is null";
      isRebuildingActors_ = false;
      return;
    }
    workingGrid = vtkSmartPointer<vtkUnstructuredGrid>::New();
    workingGrid->ShallowCopy(clipOutput);
  } else if (clipX_) {
    clipX_->Update();
    auto clipOutput = clipX_->GetOutput();
    if (!clipOutput) {
      qDebug() << "ERROR: clipX output is null";
      isRebuildingActors_ = false;
      return;
    }
    workingGrid = vtkSmartPointer<vtkUnstructuredGrid>::New();
    workingGrid->ShallowCopy(clipOutput);
  } else {
    workingGrid = grid_;
  }

  // ✅ Apply threshold for visibility if needed
  vtkSmartPointer<vtkDataSet> finalDataSet;

  if (visArray) {
    auto threshold = vtkSmartPointer<vtkThreshold>::New();
    threshold->SetInputData(workingGrid);
    threshold->SetInputArrayToProcess(0, 0, 0, vtkDataObject::FIELD_ASSOCIATION_CELLS, "CellVisibility");
    threshold->SetLowerThreshold(1);
    threshold->SetUpperThreshold(1);
    threshold->Update();

    auto thresholdOutput = threshold->GetOutput();
    if (!thresholdOutput) {
      qDebug() << "ERROR: Threshold output is null";
      isRebuildingActors_ = false;
      return;
    }

    if (thresholdOutput->GetNumberOfCells() == 0) {
      qDebug() << "WARNING: Threshold resulted in 0 cells (all materials hidden?)";
    }

    finalDataSet = thresholdOutput;
  } else {
    finalDataSet = workingGrid;
  }

  // ✅ CRITICAL: Rebuild surface actor with PassThroughPointIdsOn
  auto newSurfFilter = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
  newSurfFilter->SetInputData(finalDataSet);
  newSurfFilter->PassThroughCellIdsOn();
  newSurfFilter->PassThroughPointIdsOn(); // ✅ CRITICAL: This ensures vtkOriginalPointIds is created
  newSurfFilter->Update();

  surfFilter_ = newSurfFilter; // ✅ Update the member variable so node picking uses the new filter

  auto surfMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  surfMapper->SetInputConnection(surfFilter_->GetOutputPort());
  surfMapper->SetScalarModeToUseCellData();

  surfaceActor_ = vtkSmartPointer<vtkActor>::New();
  surfaceActor_->SetMapper(surfMapper);
  surfaceActor_->GetProperty()->SetOpacity(1.0);
  renderer_->AddActor(surfaceActor_);

  // ✅ Rebuild volume actor
  auto volMapper = vtkSmartPointer<vtkDataSetMapper>::New();
  volMapper->SetInputData(finalDataSet);
  volMapper->SetScalarModeToUseCellData();

  volumeActor_ = vtkSmartPointer<vtkActor>::New();
  volumeActor_->SetMapper(volMapper);
  volumeActor_->GetProperty()->SetOpacity(1.0);
  renderer_->AddActor(volumeActor_);

  // ✅ Restore camera position
  if (camera) {
    camera->SetPosition(camPos);
    camera->SetFocalPoint(camFocal);
    camera->SetViewUp(camViewUp);
    renderer_->ResetCameraClippingRange();
  }

  // Reapply material coloring
  if (volumeActor_ && surfaceActor_) {
    setMaterialColoring();
  }

  // Restore cell boundaries
  if (cellBoundariesVisible_) {
    if (surfaceActor_) {
      surfaceActor_->GetProperty()->SetEdgeVisibility(true);
      surfaceActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
    }
    if (volumeActor_) {
      volumeActor_->GetProperty()->SetEdgeVisibility(true);
      volumeActor_->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
    }
  }

  // Re-add axes
  if (worldAxes_) {
    renderer_->AddActor(worldAxes_);
  }

  // ✅ Render the changes
  if (vtkWidget_ && vtkWidget_->renderWindow()) {
    vtkWidget_->renderWindow()->Render();
  }

  isRebuildingActors_ = false;

  qDebug() << "Actors rebuilt with visibility filter";
}

bool VTKView::isNodeOnBoundary(const vtkIdType nodeId) const {
  if (!grid_)
    return false;

  // Get all cells that use this node
  auto cellIds = vtkSmartPointer<vtkIdList>::New();
  grid_->GetPointCells(nodeId, cellIds);

  bool hasActiveCell = false;
  bool hasNotUsedOrEmptyCell = false;

  // Check if node is on interface between active and Not_Used cells
  for (vtkIdType i = 0; i < cellIds->GetNumberOfIds(); ++i) {
    vtkIdType cellId = cellIds->GetId(i);

    // Get material ID for this cell
    auto& materialData = Module::ProjectManager::instance().materialData();
    int materialId = materialData.getCellMaterialId(cellId);

    if (materialId == 0) {
      // Not_Used material
      hasNotUsedOrEmptyCell = true;
    } else {
      // Active material
      hasActiveCell = true;
    }
  }

  // Node is on boundary if:
  // 1. It's on the model surface (has fewer cells than expected - checked via surface filter)
  // 2. It's on interface between active and Not_Used materials

  // Check if node is on surface using surface filter
  if (surfFilter_) {
    auto surfOutput = surfFilter_->GetOutput();
    auto origPointIds = vtkIdTypeArray::SafeDownCast(surfOutput->GetPointData()->GetArray("vtkOriginalPointIds"));

    if (origPointIds) {
      // If node appears in surface output, it's on the boundary
      for (vtkIdType i = 0; i < origPointIds->GetNumberOfTuples(); ++i) {
        if (origPointIds->GetValue(i) == nodeId) {
          return true; // Node is on model surface
        }
      }
    }
  }

  // Check if on material interface
  return (hasActiveCell && hasNotUsedOrEmptyCell);
}

void VTKView::ensurePropertyArrays() const {
  if (!grid_)
    return;

  auto cd = grid_->GetCellData();
  auto matId = vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"));
  if (!matId)
    return;

  auto& gridData = Module::ProjectManager::instance().gridData();

  // Create arrays for all 20 properties
  const char* propertyNames[] = {"Kx",
                                 "Ky",
                                 "Kz",
                                 "Porosity",
                                 "Ss",
                                 "AlphaX",
                                 "BetaX",
                                 "AlphaY",
                                 "BetaY",
                                 "AlphaZ",
                                 "BetaZ",
                                 "AlphaM",
                                 "BetaM",
                                 "SaturatedContent",
                                 "ResidualContent",
                                 "Longitudinal",
                                 "Transverse",
                                 "Diffusion",
                                 "BulkDensity",
                                 "DistributionCoef"};

  Model::HydroProperty properties[] = {Model::HydroProperty::Kx,
                                       Model::HydroProperty::Ky,
                                       Model::HydroProperty::Kz,
                                       Model::HydroProperty::Porosity,
                                       Model::HydroProperty::Ss,
                                       Model::HydroProperty::AlphaX,
                                       Model::HydroProperty::BetaX,
                                       Model::HydroProperty::AlphaY,
                                       Model::HydroProperty::BetaY,
                                       Model::HydroProperty::AlphaZ,
                                       Model::HydroProperty::BetaZ,
                                       Model::HydroProperty::AlphaM,
                                       Model::HydroProperty::BetaM,
                                       Model::HydroProperty::SaturatedContent,
                                       Model::HydroProperty::ResidualContent,
                                       Model::HydroProperty::Longitudinal,
                                       Model::HydroProperty::Transverse,
                                       Model::HydroProperty::Diffusion,
                                       Model::HydroProperty::BulkDensity,
                                       Model::HydroProperty::DistributionCoef};

  for (int i = 0; i < 20; ++i) {
    vtkSmartPointer<vtkFloatArray> propArray = vtkFloatArray::SafeDownCast(cd->GetArray(propertyNames[i]));

    if (!propArray) {
      propArray = vtkSmartPointer<vtkFloatArray>::New();
      propArray->SetName(propertyNames[i]);
      propArray->SetNumberOfComponents(1);
      propArray->SetNumberOfTuples(grid_->GetNumberOfCells());
      cd->AddArray(propArray);
    }

    // ✅ FIX: Get values from GridData instead of material definitions
    // GridData contains the actual values (including random fields)
    for (vtkIdType cellId = 0; cellId < grid_->GetNumberOfCells(); ++cellId) {
      double value = gridData.getCellProperty(cellId, properties[i]);
      propArray->SetValue(cellId, static_cast<float>(value));
    }

    propArray->Modified();
  }

  cd->Modified();
  grid_->Modified();
}

void VTKView::onLeftButtonDoubleClick(vtkObject*, unsigned long, void*) {
  int* pos = vtkWidget_->interactor()->GetEventPosition();

  // ✅ Check if double-clicking on property legend
  if (currentViewMode_ == ViewMode::Property && propertyLegendActor_ && propertyLegendActor_->GetVisibility()) {

    double* legendPos = propertyLegendActor_->GetPosition();
    double legendWidth = propertyLegendActor_->GetWidth();
    double legendHeight = propertyLegendActor_->GetHeight();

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

  // ✅ Existing polygon completion code
  if (mode_ == SelectionMode::Polygon && polygonPoints_.size() >= 3) {
    completePolygonSelection();
  }
}

void VTKView::setPropertyVisualizationRange(Model::HydroProperty property, const double minVal, const double maxVal,
                                            const bool logScale) {
  // ✅ Store custom settings
  hasCustomColorScale_ = true;
  customMinValue_ = minVal;
  customMaxValue_ = maxVal;
  useLogScale_ = logScale;

  // Update stored range
  currentPropertyMin_ = minVal;
  currentPropertyMax_ = maxVal;

  // Recreate lookup table with custom range
  createPropertyLookupTable(minVal, maxVal, logScale);

  // Reapply to mappers (arrays already exist)
  const char* propertyNames[] = {"Kx",
                                 "Ky",
                                 "Kz",
                                 "Porosity",
                                 "Ss",
                                 "AlphaX",
                                 "BetaX",
                                 "AlphaY",
                                 "BetaY",
                                 "AlphaZ",
                                 "BetaZ",
                                 "AlphaM",
                                 "BetaM",
                                 "SaturatedContent",
                                 "ResidualContent",
                                 "Longitudinal",
                                 "Transverse",
                                 "Diffusion",
                                 "BulkDensity",
                                 "DistributionCoef"};

  int propIndex = static_cast<int>(property);
  const char* arrayName = propertyNames[propIndex];

  if (surfaceActor_) {
    auto mapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
    if (mapper) {
      mapper->SetScalarModeToUseCellFieldData();
      mapper->SelectColorArray(arrayName);
      mapper->SetScalarVisibility(true);
      mapper->SetColorModeToMapScalars();
      mapper->SetScalarRange(minVal, maxVal); // ✅ Use custom range
    }
  }

  if (volumeActor_) {
    auto mapper = vtkDataSetMapper::SafeDownCast(volumeActor_->GetMapper());
    if (mapper) {
      mapper->SetScalarModeToUseCellFieldData();
      mapper->SelectColorArray(arrayName);
      mapper->SetScalarVisibility(true);
      mapper->SetColorModeToMapScalars();
      mapper->SetScalarRange(minVal, maxVal); // ✅ Use custom range
    }
  }

  if (propertyLegendActor_) {
    propertyLegendActor_->SetTitle(Model::getHydroPropertyDisplayName(property).c_str());
  }

  vtkWidget_->renderWindow()->Render();

  qDebug() << "✓ Custom color scale applied:" << minVal << "to" << maxVal << "(log:" << logScale << ")";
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
  if (!grid_) {
    return;
  }

  auto cd = grid_->GetCellData();
  auto matId = vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"));
  if (!matId) {
    return;
  }

  auto& gridData = Module::ProjectManager::instance().gridData();

  // ✅ CRITICAL: Reset custom color scale when underlying data changes
  // This ensures we recalculate range from the new random field data
  hasCustomColorScale_ = false;
  qDebug() << "Property arrays updated from GridData - custom color scale reset";

  // Update ALL property arrays from GridData
  const char* propertyNames[] = {"Kx",
                                 "Ky",
                                 "Kz",
                                 "Porosity",
                                 "Ss",
                                 "AlphaX",
                                 "BetaX",
                                 "AlphaY",
                                 "BetaY",
                                 "AlphaZ",
                                 "BetaZ",
                                 "AlphaM",
                                 "BetaM",
                                 "SaturatedContent",
                                 "ResidualContent",
                                 "Longitudinal",
                                 "Transverse",
                                 "Diffusion",
                                 "BulkDensity",
                                 "DistributionCoef"};

  Model::HydroProperty properties[] = {Model::HydroProperty::Kx,
                                       Model::HydroProperty::Ky,
                                       Model::HydroProperty::Kz,
                                       Model::HydroProperty::Porosity,
                                       Model::HydroProperty::Ss,
                                       Model::HydroProperty::AlphaX,
                                       Model::HydroProperty::BetaX,
                                       Model::HydroProperty::AlphaY,
                                       Model::HydroProperty::BetaY,
                                       Model::HydroProperty::AlphaZ,
                                       Model::HydroProperty::BetaZ,
                                       Model::HydroProperty::AlphaM,
                                       Model::HydroProperty::BetaM,
                                       Model::HydroProperty::SaturatedContent,
                                       Model::HydroProperty::ResidualContent,
                                       Model::HydroProperty::Longitudinal,
                                       Model::HydroProperty::Transverse,
                                       Model::HydroProperty::Diffusion,
                                       Model::HydroProperty::BulkDensity,
                                       Model::HydroProperty::DistributionCoef};

  for (int i = 0; i < 20; ++i) {
    auto propArray = vtkFloatArray::SafeDownCast(cd->GetArray(propertyNames[i]));
    if (!propArray) {
      continue;
    }

    // ✅ CRITICAL: Get values from GridData (which includes random fields)
    for (vtkIdType cellId = 0; cellId < grid_->GetNumberOfCells(); ++cellId) {
      double value = gridData.getCellProperty(cellId, properties[i]);
      propArray->SetValue(cellId, static_cast<float>(value));
    }

    propArray->Modified();
  }

  cd->Modified();
  grid_->Modified();

  qDebug() << "✓ Updated property arrays from GridData";
}