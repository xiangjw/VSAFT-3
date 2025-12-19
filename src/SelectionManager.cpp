#include "SelectionManager.h"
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

    // Fix: Cast the output to vtkUnstructuredGrid* before passing to SetInputData
    auto subset = vtkUnstructuredGrid::SafeDownCast(extract->GetOutput());
    vtkNew<vtkDataSetMapper> mapper;
    mapper->SetInputData(subset);
    mapper->SetScalarVisibility(false);

    if (!cellOverlayActor_) cellOverlayActor_ = vtkSmartPointer<vtkActor>::New();
    cellOverlayActor_->SetMapper(mapper);
    cellOverlayActor_->GetProperty()->SetColor(1.0, 0.9, 0.2);
    cellOverlayActor_->GetProperty()->SetOpacity(0.6);
    cellOverlayActor_->GetProperty()->SetRepresentationToSurface();

    renderer->AddActor(cellOverlayActor_);
}

std::vector<FacePick> SelectionManager::SelectFaceGroup(FaceGroup group) {
    std::vector<FacePick> picks;
    if (!surfaceData_) return picks;
    const double xmin = bounds_[0], xmax = bounds_[1];
    const double ymin = bounds_[2], ymax = bounds_[3];
    const double zmin = bounds_[4], zmax = bounds_[5];
    const double eps = 1e-9;

    auto origPtIds = surfaceData_->GetPointData()->GetArray(kOrigPointIdsName);
    if (!origPtIds) return picks;

    const vtkIdType nCells = surfaceData_->GetNumberOfCells();
    for (vtkIdType cid = 0; cid < nCells; ++cid) {
        auto cell = surfaceData_->GetCell(cid);
        bool allOnPlane = true;
        double planeCoord = 0.0;
        switch (group) {
            case FaceGroup::Top:    planeCoord = zmax; break;
            case FaceGroup::Bottom: planeCoord = zmin; break;
            case FaceGroup::XMin:   planeCoord = xmin; break;
            case FaceGroup::XMax:   planeCoord = xmax; break;
            case FaceGroup::YMin:   planeCoord = ymin; break;
            case FaceGroup::YMax:   planeCoord = ymax; break;
        }
        for (vtkIdType pi = 0; pi < cell->GetNumberOfPoints(); ++pi) {
            auto surfPid = cell->GetPointId(pi);
            auto volPid = static_cast<vtkIdType>(origPtIds->GetComponent(surfPid, 0));
            double p[3]; grid_->GetPoint(volPid, p);
            bool onPlane = false;
            if (group == FaceGroup::Top || group == FaceGroup::Bottom) onPlane = (std::abs(p[2] - planeCoord) < eps);
            else if (group == FaceGroup::XMin || group == FaceGroup::XMax) onPlane = (std::abs(p[0] - planeCoord) < eps);
            else if (group == FaceGroup::YMin || group == FaceGroup::YMax) onPlane = (std::abs(p[1] - planeCoord) < eps);
            if (!onPlane) { allOnPlane = false; break; }
        }
        if (allOnPlane) {
            auto volCellId = MapSurfaceCellToVolumeCell(static_cast<long>(cid));
            picks.push_back({volCellId, static_cast<long>(cid)});
            pickedFaces_.push_back({volCellId, static_cast<long>(cid)});
        }
    }
    return picks;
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

void SelectionManager::ApplyMaterialPropertiesToCells(vtkUnstructuredGrid* grid, int materialId, const std::vector<MaterialDef>& defs) {
    auto it = std::find_if(defs.begin(), defs.end(), [materialId](const MaterialDef& m) { return m.id == materialId; });
    if (it == defs.end()) return;
    auto Kx = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Kx"));
    auto Ky = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Ky"));
    auto Kz = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Kz"));
    auto Ss = vtkFloatArray::SafeDownCast(grid->GetCellData()->GetArray("Ss"));
    if (!(Kx && Ky && Kz && Ss)) return;
    for (auto id : pickedCells_) {
        vtkIdType cid = static_cast<vtkIdType>(id);
        Kx->SetValue(cid, static_cast<float>(it->Kx));
        Ky->SetValue(cid, static_cast<float>(it->Ky));
        Kz->SetValue(cid, static_cast<float>(it->Kz));
        Ss->SetValue(cid, static_cast<float>(it->Ss));
    }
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
