#include "PickingService.h"
#include "VisibleGridIdentity.h"

#include <QDebug>
#include <cmath>
#include <vtkCell.h>
#include <vtkCellData.h>
#include <vtkIdList.h>
#include <vtkIdTypeArray.h>
#include <vtkPointData.h>
#include <vtkPoints.h>
#include "MaterialData.h"
#include "SelectionController.h"

PickingService::PickingService(vtkRenderer* renderer) : renderer_(renderer) {
  cellPicker_ = vtkSmartPointer<vtkCellPicker>::New();
  cellPicker_->SetTolerance(0.0005);
  pointPicker_ = vtkSmartPointer<vtkPointPicker>::New();
  pointPicker_->SetTolerance(0.005);
}

std::array<int, 2> PickingService::toDisplay(const double x, const double y, const double z) const {
  renderer_->SetWorldPoint(x, y, z, 1.0);
  renderer_->WorldToDisplay();
  const double* d = renderer_->GetDisplayPoint();
  return {static_cast<int>(d[0]), static_cast<int>(d[1])};
}

std::optional<PickingService::Hit> PickingService::pickCell(const int x, const int y, vtkActor* actor) {
  cellPicker_->InitializePickList();
  cellPicker_->AddPickList(actor);
  cellPicker_->PickFromListOn();

  if (!cellPicker_->Pick(x, y, 0, renderer_) || cellPicker_->GetActor() != actor) return std::nullopt;

  double p[3];
  cellPicker_->GetPickPosition(p);
  return Hit{cellPicker_->GetCellId(), {p[0], p[1], p[2]}};
}

std::optional<PickingService::Hit> PickingService::pickSurfaceNode(const int x, const int y, vtkActor* surfaceActor,
                                                                   vtkDataSet* surfaceOutput, vtkDataSet* grid) {
  cellPicker_->InitializePickList();
  cellPicker_->AddPickList(surfaceActor);
  cellPicker_->PickFromListOn();

  if (!cellPicker_->Pick(x, y, 0, renderer_)) return std::nullopt;

  double pickPos[3];
  cellPicker_->GetPickPosition(pickPos);

  if (!surfaceOutput) {
    qDebug() << "Warning: No surface output available";
    return std::nullopt;
  }

  vtkIdType closest = -1;
  double minDist = VTK_DOUBLE_MAX;
  for (vtkIdType i = 0; i < surfaceOutput->GetNumberOfPoints(); ++i) {
    double p[3];
    surfaceOutput->GetPoint(i, p);
    const double dx = p[0] - pickPos[0], dy = p[1] - pickPos[1], dz = p[2] - pickPos[2];
    const double dist = dx * dx + dy * dy + dz * dz;
    if (dist < minDist) {
      minDist = dist;
      closest = i;
    }
  }
  if (closest < 0) return std::nullopt;

  const auto origPointIds = VisibleGridIdentity::pointIds(surfaceOutput);
  if (!origPointIds) {
    qDebug() << "ERROR: vtkOriginalPointIds not found";
    return std::nullopt;
  }

  const vtkIdType volumeNodeId = origPointIds->GetValue(closest);
  if (volumeNodeId < 0 || volumeNodeId >= grid->GetNumberOfPoints()) {
    qDebug() << "ERROR: Invalid volume node ID" << volumeNodeId;
    return std::nullopt;
  }

  qDebug() << "Picked surface node" << closest << "→ Volume node" << volumeNodeId
           << "(closest to pick position, dist:" << std::sqrt(minDist) << ")";
  return Hit{volumeNodeId, {pickPos[0], pickPos[1], pickPos[2]}};
}

vtkActor* PickingService::pickAnyActor(const int x, const int y) {
  cellPicker_->InitializePickList();
  cellPicker_->PickFromListOff();  // allow picking from all actors
  return cellPicker_->Pick(x, y, 0, renderer_) ? cellPicker_->GetActor() : nullptr;
}

std::optional<std::array<double, 3>> PickingService::pickPoint(const int x, const int y, vtkActor* actor) {
  pointPicker_->InitializePickList();
  pointPicker_->AddPickList(actor);
  pointPicker_->PickFromListOn();

  if (!pointPicker_->Pick(x, y, 0, renderer_)) return std::nullopt;
  const double* p = pointPicker_->GetPickPosition();
  return std::array<double, 3>{p[0], p[1], p[2]};
}

std::vector<long long> PickingService::nodesInPolygon(const SelectionController& polygon, vtkDataSet* surfaceOutput,
                                                      const ViewDirection view, const GridLayers::Dims dims) {
  std::vector<long long> inside;
  if (polygon.polygon().empty()) return inside;

  // Only drawn nodes are selectable. No id array means nothing is drawn (an empty surface has none): never
  // fall back to the full grid, that would select hidden nodes.
  const auto ids = VisibleGridIdentity::pointIds(surfaceOutput);
  if (!ids) return inside;

  // Only the node layer nearest the viewer is pickable
  const auto axis = GridLayers::forView(view, dims).axis;
  const int front = GridLayers::frontNodeLayer(view, dims);
  for (vtkIdType i = 0; i < surfaceOutput->GetNumberOfPoints() && i < ids->GetNumberOfTuples(); ++i) {
    if (GridLayers::nodeLayer(ids->GetValue(i), axis, dims) != front) continue;
    double p[3];
    surfaceOutput->GetPoint(i, p);
    const auto [x, y] = toDisplay(p[0], p[1], p[2]);
    if (polygon.contains(x, y)) inside.push_back(ids->GetValue(i));
  }
  return inside;
}

std::vector<long> PickingService::cellsInPolygon(const SelectionController& polygon, vtkDataSet* grid,
                                                 const ViewDirection view, const GridLayers::Dims dims) {
  std::vector<long> inside;
  if (!grid || polygon.polygon().empty()) return inside;

  // Only the cell layer nearest the viewer is pickable
  const auto axis = GridLayers::forView(view, dims).axis;
  const int front = GridLayers::frontCellLayer(view, dims);
  const vtkIdType numCells = grid->GetNumberOfCells();
  const VisibleGridIdentity::CellVisibility visibility(grid);
  for (vtkIdType cellId = 0; cellId < numCells; ++cellId) {
    if (!visibility.contains(cellId)) continue;
    if (GridLayers::cellLayer(static_cast<long>(cellId), axis, dims) != front) continue;
    vtkCell* cell = grid->GetCell(cellId);
    if (!cell) continue;

    // Cell centre: average of the cell's points
    double center[3] = {0, 0, 0};
    vtkPoints* points = cell->GetPoints();
    const int numPts = points->GetNumberOfPoints();
    for (int i = 0; i < numPts; ++i) {
      double pt[3];
      points->GetPoint(i, pt);
      center[0] += pt[0];
      center[1] += pt[1];
      center[2] += pt[2];
    }

    const auto [x, y] = toDisplay(center[0] / numPts, center[1] / numPts, center[2] / numPts);
    if (polygon.contains(x, y)) inside.push_back(static_cast<long>(cellId));
  }
  return inside;
}

std::unordered_set<vtkIdType> PickingService::surfaceNodeIds(vtkDataSet* surfaceOutput) {
  std::unordered_set<vtkIdType> ids;
  if (!surfaceOutput) return ids;
  if (auto origPointIds = VisibleGridIdentity::pointIds(surfaceOutput)) {
    for (vtkIdType i = 0; i < origPointIds->GetNumberOfTuples(); ++i) ids.insert(origPointIds->GetValue(i));
  }
  return ids;
}

bool PickingService::isNodeOnBoundary(const vtkIdType nodeId, vtkDataSet* grid,
                                      const std::unordered_set<vtkIdType>& surfaceNodes,
                                      const Model::MaterialData& materials) {
  if (!grid) return false;

  auto cellIds = vtkSmartPointer<vtkIdList>::New();
  grid->GetPointCells(nodeId, cellIds);

  bool hasActiveCell = false;
  bool hasNotUsedCell = false;
  for (vtkIdType i = 0; i < cellIds->GetNumberOfIds(); ++i) {
    if (materials.getCellMaterialId(cellIds->GetId(i)) == 0) {
      hasNotUsedCell = true;  // Not_Used material
    } else {
      hasActiveCell = true;
    }
  }

  // On the model surface: the node appears in the surface output.
  if (surfaceNodes.count(nodeId)) return true;

  // Or on the interface between active and Not_Used cells.
  return hasActiveCell && hasNotUsedCell;
}

long PickingService::volumeCellOf(vtkDataSet* surfaceOutput, const long surfaceCellId) {
  return VisibleGridIdentity::cellId(surfaceOutput, surfaceCellId);
}
