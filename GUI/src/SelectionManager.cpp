#include "SelectionManager.h"
#include "MaterialDefinition.h"
#include <vtkUnstructuredGrid.h>
#include <vtkActor.h>
#include <vtkRenderer.h>
#include <vtkPolyData.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkSelection.h>
#include <vtkSelectionNode.h>
#include <vtkIdTypeArray.h>
#include <vtkExtractSelection.h>
#include <vtkPolyDataMapper.h>
#include <vtkVertexGlyphFilter.h>
#include <vtkPoints.h>
#include <vtkProperty.h>
#include <vtkPointData.h>
#include <vtkCellData.h>
#include <vtkDataArray.h>
#include <vtkDataSetMapper.h>
#include <vtkIntArray.h>
#include <vtkFloatArray.h>
#include <vtkNew.h>

static const char* kOrigCellIdsName = "vtkOriginalCellIds";
static const char* kOrigPointIdsName = "vtkOriginalPointIds";

void SelectionManager::Init(vtkUnstructuredGrid* grid, vtkActor* surfaceActor, int nx, int ny, int nz) {
    grid_ = grid;
    surfaceActor_ = surfaceActor;
    
    // Handle case where surface actor might be null or not have a mapper
    if (surfaceActor_) {
        auto mapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
        if (mapper) {
            surfaceData_ = vtkPolyData::SafeDownCast(mapper->GetInput());
        }
    }
    
    computeBounds();
    nx_ = nx; ny_ = ny; nz_ = nz;
}

void SelectionManager::computeBounds() { if (grid_) grid_->GetBounds(bounds_); }

long SelectionManager::MapSurfaceCellToVolumeCell(long surfaceCellId) const {
    if (!surfaceData_) return surfaceCellId;
    auto a = surfaceData_->GetCellData()->GetArray(kOrigCellIdsName);
    if (!a) return surfaceCellId;
    return static_cast<long>(a->GetComponent(surfaceCellId, 0));
}
long SelectionManager::MapSurfacePointToVolumePoint(long surfacePointId) const {
    if (!surfaceData_) return surfacePointId;
    auto a = surfaceData_->GetPointData()->GetArray(kOrigPointIdsName);
    if (!a) return surfacePointId;
    return static_cast<long>(a->GetComponent(surfacePointId, 0));
}

void SelectionManager::AddPickedFace(long volCellId, long surfaceCellId) { pickedFaces_.push_back({volCellId, surfaceCellId}); }
void SelectionManager::ClearPickedFaces() { pickedFaces_.clear(); }
void SelectionManager::RemovePickedFace(long volCellId, long surfaceCellId) {
    pickedFaces_.erase(std::remove_if(pickedFaces_.begin(), pickedFaces_.end(),
        [volCellId, surfaceCellId](const FacePick& f) { return f.volCellId == volCellId && f.surfCellId == surfaceCellId; }), pickedFaces_.end());
}

void SelectionManager::AddPickedNode(long pointId) { pickedNodes_.insert(pointId); }
void SelectionManager::ClearPickedNodes() { pickedNodes_.clear(); }
void SelectionManager::RemovePickedNode(long pointId) { pickedNodes_.erase(pointId); }

void SelectionManager::AddPickedCell(long cellId) { pickedCells_.insert(cellId); }
void SelectionManager::ClearCellSelection() { pickedCells_.clear(); }
void SelectionManager::RemovePickedCell(long cellId) { pickedCells_.erase(cellId); }

void SelectionManager::UpdateFaceOverlay(vtkRenderer* renderer) {
    vtkNew<vtkIdTypeArray> ids;
    for (auto& f : pickedFaces_) ids->InsertNextValue(f.surfCellId);

    vtkNew<vtkSelectionNode> selNode;
    selNode->SetFieldType(vtkSelectionNode::CELL);
    selNode->SetContentType(vtkSelectionNode::INDICES);
    selNode->SetSelectionList(ids);

    vtkNew<vtkSelection> sel;
    sel->AddNode(selNode);

    auto mapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
    auto surfInput = vtkPolyData::SafeDownCast(mapper->GetInput());
    vtkNew<vtkExtractSelection> extract;
    extract->SetInputData(0, surfInput);
    extract->SetInputData(1, sel);
    extract->Update();

    auto pd = vtkPolyData::SafeDownCast(extract->GetOutput());
    vtkNew<vtkPolyDataMapper> ovMapper;
    ovMapper->SetInputData(pd);

    if (!faceOverlayActor_) faceOverlayActor_ = vtkSmartPointer<vtkActor>::New();
    faceOverlayActor_->SetMapper(ovMapper);
    faceOverlayActor_->GetProperty()->SetColor(faceColor_);
    faceOverlayActor_->GetProperty()->SetOpacity(0.85);
    renderer->AddActor(faceOverlayActor_);
}

void SelectionManager::UpdateNodeOverlay(vtkRenderer* renderer) {
    vtkNew<vtkPoints> pts;
    for (auto pid : pickedNodes_) {
        double p[3]; grid_->GetPoint(pid, p);
        pts->InsertNextPoint(p);
    }
    vtkNew<vtkPolyData> pd;
    pd->SetPoints(pts);
    vtkNew<vtkVertexGlyphFilter> glyph;
    glyph->SetInputData(pd);
    glyph->Update();

    vtkNew<vtkPolyDataMapper> mapper;
    mapper->SetInputConnection(glyph->GetOutputPort());

    if (!nodeOverlayActor_) nodeOverlayActor_ = vtkSmartPointer<vtkActor>::New();
    nodeOverlayActor_->SetMapper(mapper);
    nodeOverlayActor_->GetProperty()->SetColor(nodeWellColor_);
    nodeOverlayActor_->GetProperty()->SetPointSize(9);
    renderer->AddActor(nodeOverlayActor_);
}

vtkSmartPointer<vtkIdTypeArray> SelectionManager::ToIdArray(const std::unordered_set<long>& ids) {
    vtkNew<vtkIdTypeArray> arr;
    for (auto id : ids) arr->InsertNextValue(static_cast<vtkIdType>(id));
    return arr;
}

void SelectionManager::UpdateCellOverlay(vtkRenderer* renderer, vtkUnstructuredGrid* grid) {
  // Remove old overlay
  if (cellOverlayActor_) {
    renderer->RemoveActor(cellOverlayActor_);
    cellOverlayActor_ = nullptr;
  }

  if (pickedCells_.empty() || !grid) {
    return;
  }

  // Create ID array for selected cells
  auto ids = ToIdArray(pickedCells_);

  vtkNew<vtkSelectionNode> selNode;
  selNode->SetFieldType(vtkSelectionNode::CELL);
  selNode->SetContentType(vtkSelectionNode::INDICES);
  selNode->SetSelectionList(ids);

  vtkNew<vtkSelection> sel;
  sel->AddNode(selNode);

  vtkNew<vtkExtractSelection> extract;
  extract->SetInputData(0, grid);
  extract->SetInputData(1, sel);
  extract->Update();

  // Extract the selected cells
  auto subset = vtkUnstructuredGrid::SafeDownCast(extract->GetOutput());

  // Extract surface of selected cells (shows all exterior faces)
  vtkNew<vtkDataSetSurfaceFilter> surfaceFilter;
  surfaceFilter->SetInputData(subset);
  surfaceFilter->Update();

  // Create mapper
  vtkNew<vtkPolyDataMapper> mapper;
  mapper->SetInputConnection(surfaceFilter->GetOutputPort());
  mapper->SetScalarVisibility(false);

  // ✅ CRITICAL: Polygon offset to render on top
  mapper->SetResolveCoincidentTopologyToPolygonOffset();
  mapper->SetRelativeCoincidentTopologyPolygonOffsetParameters(-1.0, -1.0);

  cellOverlayActor_ = vtkSmartPointer<vtkActor>::New();
  cellOverlayActor_->SetMapper(mapper);

  // ✅ CLEANER WIREFRAME: Thin, crisp lines without tubes
  cellOverlayActor_->GetProperty()->SetRepresentationToSurface();  // Solid faces
  cellOverlayActor_->GetProperty()->SetColor(1.0, 0.9, 0.2);       // Yellow
  cellOverlayActor_->GetProperty()->SetOpacity(0.4);               // 40% transparent
  cellOverlayActor_->GetProperty()->SetEdgeVisibility(true);       // Show edges
  cellOverlayActor_->GetProperty()->SetEdgeColor(1.0, 0.5, 0.0);   // Orange edges
  cellOverlayActor_->GetProperty()->SetLineWidth(2.5);             // Edge thickness
  cellOverlayActor_->GetProperty()->SetAmbient(0.8);               // Fully opaque

  // ✅ OPTIONAL: Anti-aliasing for smoother lines
  cellOverlayActor_->GetProperty()->SetLineStipplePattern(0xFFFF);  // Solid line (no stipple)

  renderer->AddActor(cellOverlayActor_);
}


void SelectionManager::SelectCellLayers(Axis axis, bool fromMin, int layers) {
    for (int k = 0; k < nz_; ++k)
        for (int j = 0; j < ny_; ++j)
            for (int i = 0; i < nx_; ++i) {
                int layerIndex = 0;
                if (axis == Axis::X) layerIndex = (fromMin ? i : (nx_-1 - i));
                else if (axis == Axis::Y) layerIndex = (fromMin ? j : (ny_-1 - j));
                else layerIndex = (fromMin ? k : (nz_-1 - k));
                if (layerIndex < layers) {
                    long cellId = static_cast<long>(k*nx_*ny_ + j*nx_ + i);
                    pickedCells_.insert(cellId);
                }
            }
}

void SelectionManager::ApplyMaterialToPickedCells(vtkUnstructuredGrid* grid, int materialId) {
    auto matId = vtkIntArray::SafeDownCast(grid->GetCellData()->GetArray("MaterialId"));
    if (!matId) return;
    for (auto id : pickedCells_) matId->SetValue(static_cast<vtkIdType>(id), materialId);
}

void SelectionManager::ApplyMaterialPropertiesToCells(vtkUnstructuredGrid* grid, int materialId,
                                                      const std::vector<Model::MaterialDefinition>& defs) {
  auto it = std::find_if(defs.begin(), defs.end(),
                         [materialId](const Model::MaterialDefinition& m) { return m.id() == materialId; });
    if (it == defs.end()) return;
    auto Kx = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Kx"));
    auto Ky = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Ky"));
    auto Kz = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Kz"));
    auto Ss = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Ss"));
    if (!(Kx && Ky && Kz && Ss)) return;
    for (auto id : pickedCells_) {
        vtkIdType cid = static_cast<vtkIdType>(id);
        Kx->SetValue(cid, static_cast<float>(it->Kx()));
        Ky->SetValue(cid, static_cast<float>(it->Ky()));
        Kz->SetValue(cid, static_cast<float>(it->Kz()));
        Ss->SetValue(cid, static_cast<float>(it->specificStorage()));
    }
}


void SelectionManager::ApplyMaterialPropertiesToCell(
    vtkUnstructuredGrid* grid,
    long cellId,
    int materialId,
    const std::vector<Model::MaterialDefinition>& defs
) {
    auto it = std::find_if(defs.begin(), defs.end(),
                         [materialId](const Model::MaterialDefinition& m) { return m.id() == materialId; });
    if (it == defs.end()) return;

    auto Kx = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Kx"));
    auto Ky = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Ky"));
    auto Kz = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Kz"));
    auto Ss = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Ss"));
    if (!(Kx && Ky && Kz && Ss)) return;

    vtkIdType cid = static_cast<vtkIdType>(cellId);
    Kx->SetValue(cid, static_cast<float>(it->Kx()));
    Ky->SetValue(cid, static_cast<float>(it->Ky()));
    Kz->SetValue(cid, static_cast<float>(it->Kz()));
    Ss->SetValue(cid, static_cast<float>(it->specificStorage()));
}

void SelectionManager::SetFaceOverlayColor(const QColor& c) {
    faceColor_[0]=c.redF(); faceColor_[1]=c.greenF(); faceColor_[2]=c.blueF();
    if (faceOverlayActor_) faceOverlayActor_->GetProperty()->SetColor(faceColor_);
}
void SelectionManager::SetNodeOverlayColor(const QColor& wellColor, const QColor& headColor) {
    nodeWellColor_[0]=wellColor.redF(); nodeWellColor_[1]=wellColor.greenF(); nodeWellColor_[2]=wellColor.blueF();
    nodeHeadColor_[0]=headColor.redF(); nodeHeadColor_[1]=headColor.greenF(); nodeHeadColor_[2]=headColor.blueF();
    if (nodeOverlayActor_) nodeOverlayActor_->GetProperty()->SetColor(nodeWellColor_);
}

bool SelectionManager::IsNodeSelected(long nodeId) const {
    return selectedNodes_.find(nodeId) != selectedNodes_.end();
}

bool SelectionManager::IsCellSelected(long cellId) const {
  return pickedCells_.find(cellId) != pickedCells_.end();
}

const std::unordered_set<long>& SelectionManager::GetPickedCells() const {
  return pickedCells_;
}

void SelectionManager::ApplyMaterialToCell(vtkUnstructuredGrid* grid, long cellId, int materialId) {
  auto matId = vtkIntArray::SafeDownCast(grid->GetCellData()->GetArray("MaterialId"));
  if (!matId)
    return;
  matId->SetValue(static_cast<vtkIdType>(cellId), materialId);
}