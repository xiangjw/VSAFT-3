#include "GridRenderer.h"
#include "VisibleGridIdentity.h"

#include <QDebug>
#include <algorithm>
#include <vtkCamera.h>
#include <vtkIdTypeArray.h>
#include <vtkCellData.h>
#include <vtkIntArray.h>
#include <vtkThreshold.h>
#include <vtkUnsignedCharArray.h>
#include <vtkUnstructuredGrid.h>
#include <vtkDataSetMapper.h>
#include <vtkPointData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkIdList.h>
#include <vtkNew.h>
#include <vtkObjectFactory.h>
#include <vtkPolyData.h>

namespace {
constexpr char kCombinedVisibility[] = "CombinedVisibility";

// A visibility array only counts when it matches the grid (a stale one after a refinement is ignored).
bool filtered(vtkDataSet* grid) {
  return VisibleGridIdentity::hasVisibility(grid, "CellVisibility") ||
         VisibleGridIdentity::hasVisibility(grid, "LayerVisibility");
}
// Combine the two native byte masks before thresholding, so only the final subset is copied.
// Keep the threshold connected to the original grid so coloring can still update its arrays.
bool combineVisibilityMasks(vtkDataSet* grid) {
  auto* data = grid->GetCellData();
  auto* materials = vtkUnsignedCharArray::SafeDownCast(data->GetArray("CellVisibility"));
  auto* layers = vtkUnsignedCharArray::SafeDownCast(data->GetArray("LayerVisibility"));
  const auto count = grid->GetNumberOfCells();
  const auto isMask = [count](vtkUnsignedCharArray* mask) {
    return mask && mask->GetNumberOfComponents() == 1 && mask->GetNumberOfTuples() == count;
  };
  if (count == 0 || !isMask(materials) || !isMask(layers)) {
    data->RemoveArray(kCombinedVisibility);
    return false;
  }

  vtkNew<vtkUnsignedCharArray> combined;
  combined->SetName(kCombinedVisibility);
  auto* values = combined->WritePointer(0, count);
  const auto* material = materials->GetPointer(0);
  const auto* layer = layers->GetPointer(0);
  for (vtkIdType i = 0; i < count; ++i) values[i] = (material[i] == 1) & (layer[i] == 1);
  data->AddArray(combined);
  return true;
}

// A Layer change modifies the grid's arrays, not its mesh. Keep only the full hexahedral
// surface geometry and its ID maps; forward fresh attributes on every pipeline update.
class FullGridSurfaceFilter : public vtkDataSetSurfaceFilter {
public:
  static FullGridSurfaceFilter* New();
  vtkTypeMacro(FullGridSurfaceFilter, vtkDataSetSurfaceFilter);

protected:
  int RequestData(vtkInformation* request, vtkInformationVector** inputs, vtkInformationVector* outputs) override {
    auto* grid = vtkUnstructuredGrid::GetData(inputs[0]);
    auto* surface = vtkPolyData::GetData(outputs);
    const bool cacheable = grid && grid->GetNumberOfCells() > 0 && !grid->GetCellData()->GetGhostArray() &&
                           !grid->GetPointData()->GetGhostArray();
    if (cacheable && meshTime_ == grid->GetMeshMTime() && typesTime_ == grid->GetCellTypes()->GetMTime() &&
        cellIds_ && pointIds_ && !grid->CheckAttributes()) {
      surface->CopyStructure(geometry_);
      copyAttributes(grid->GetCellData(), surface->GetCellData(), cellIds_);
      copyAttributes(grid->GetPointData(), surface->GetPointData(), pointIds_);
      surface->GetFieldData()->ShallowCopy(grid->GetFieldData());
      return 1;
    }

    geometry_->Initialize();
    cellIds_ = nullptr;
    pointIds_ = nullptr;
    const int result = Superclass::RequestData(request, inputs, outputs);
    if (result && cacheable && grid->GetCellType(0) == VTK_HEXAHEDRON && grid->IsHomogeneous()) {
      meshTime_ = grid->GetMeshMTime();
      typesTime_ = grid->GetCellTypes()->GetMTime();
      cellIds_ = vtkIdTypeArray::SafeDownCast(surface->GetCellData()->GetArray(GetOriginalCellIdsName()));
      pointIds_ = vtkIdTypeArray::SafeDownCast(surface->GetPointData()->GetArray(GetOriginalPointIdsName()));
      if (cellIds_ && pointIds_) geometry_->CopyStructure(surface);
    }
    return result;
  }

private:
  static void copyAttributes(vtkDataSetAttributes* source, vtkDataSetAttributes* target, vtkIdTypeArray* ids) {
    vtkNew<vtkIdList> mapping;
    const auto count = ids->GetNumberOfValues();
    std::copy_n(ids->GetPointer(0), count, mapping->WritePointer(0, count));
    target->CopyGlobalIdsOn();
    target->CopyAllocate(source, mapping->GetNumberOfIds());
    target->CopyData(source, mapping);
    target->AddArray(ids);
  }

  vtkNew<vtkPolyData> geometry_;
  vtkSmartPointer<vtkIdTypeArray> cellIds_, pointIds_;
  vtkMTimeType meshTime_ = 0, typesTime_ = 0;
};
vtkStandardNewMacro(FullGridSurfaceFilter);
}  // namespace

void GridRenderer::useFullSurface(vtkDataSet* grid) {
  if (!fullSurfaceFilter_ || fullSurfaceFilter_->GetInput() != grid) {
    fullSurfaceFilter_ = vtkSmartPointer<FullGridSurfaceFilter>::New();
    fullSurfaceFilter_->SetInputData(grid);
    fullSurfaceFilter_->PassThroughCellIdsOn();
    fullSurfaceFilter_->PassThroughPointIdsOn();
    fullSurfaceFilter_->SetNonlinearSubdivisionLevel(0);
  }
  surfFilter_ = fullSurfaceFilter_;
  surfFilter_->Update();  // Picking needs the original IDs even before the first render.
}

void GridRenderer::installActors(vtkRenderer* renderer, vtkPolyDataMapper* surface, vtkDataSetMapper* volume) {
  // No solid colour: scalar colouring decides, and the caller enables it.
  surface->SetScalarModeToUseCellData();
  surfaceActor_ = vtkSmartPointer<vtkActor>::New();
  surfaceActor_->SetMapper(surface);
  surfaceActor_->GetProperty()->SetOpacity(1.0);
  renderer->AddActor(surfaceActor_);

  volume->SetScalarModeToUseCellData();
  volumeActor_ = vtkSmartPointer<vtkActor>::New();
  volumeActor_->SetMapper(volume);
  volumeActor_->GetProperty()->SetOpacity(1.0);
  renderer->AddActor(volumeActor_);
}

void GridRenderer::rebuild(vtkRenderer* renderer, vtkDataSet* grid) {
  if (fullSurfaceFilter_ && fullSurfaceFilter_->GetInput() != grid) fullSurfaceFilter_ = nullptr;
  if (filtered(grid)) {
    rebuildWithVisibility(renderer, grid);
    return;
  }
  grid->GetCellData()->RemoveArray(kCombinedVisibility);
  VisibleGridIdentity::untag(grid);
  showDataSet(renderer, grid);
}

void GridRenderer::showFiltered(vtkRenderer* renderer, vtkAlgorithmOutput* output) {
  removeActors(renderer);

  surfFilter_ = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
  surfFilter_->DelegationOn();  // Use threaded surface extraction for linear cells.
  surfFilter_->SetInputConnection(output);
  surfFilter_->PassThroughCellIdsOn();
  surfFilter_->PassThroughPointIdsOn();
  surfFilter_->SetNonlinearSubdivisionLevel(0);
  surfFilter_->Update();

  auto surface = vtkSmartPointer<vtkPolyDataMapper>::New();
  surface->SetInputConnection(surfFilter_->GetOutputPort());
  surface->SetScalarVisibility(false);

  auto volume = vtkSmartPointer<vtkDataSetMapper>::New();
  volume->SetInputConnection(output);
  volume->SetScalarVisibility(false);

  installActors(renderer, surface, volume);
}

void GridRenderer::showDataSet(vtkRenderer* renderer, vtkDataSet* data) {
  removeActors(renderer);

  useFullSurface(data);

  auto surface = vtkSmartPointer<vtkPolyDataMapper>::New();
  surface->SetInputConnection(surfFilter_->GetOutputPort());

  auto volume = vtkSmartPointer<vtkDataSetMapper>::New();
  volume->SetInputData(data);

  installActors(renderer, surface, volume);
}

bool GridRenderer::rebuildWithVisibility(vtkRenderer* renderer, vtkDataSet* grid) {
  vtkCamera* camera = renderer->GetActiveCamera();
  double camPos[3], camFocal[3], camViewUp[3];
  if (camera) {
    camera->GetPosition(camPos);
    camera->GetFocalPoint(camFocal);
    camera->GetViewUp(camViewUp);
  }

  vtkAlgorithmOutput* out = nullptr;
  vtkSmartPointer<vtkThreshold> last;
  if (filtered(grid)) VisibleGridIdentity::tag(grid);
  else VisibleGridIdentity::untag(grid);
  const bool combined = combineVisibilityMasks(grid);
  for (const char* name : {combined ? kCombinedVisibility : "CellVisibility", combined ? nullptr : "LayerVisibility"}) {
    if (!name || !VisibleGridIdentity::hasVisibility(grid, name)) continue;
    auto threshold = vtkSmartPointer<vtkThreshold>::New();
    if (out) {
      threshold->SetInputConnection(out);
    } else {
      threshold->SetInputData(grid);
    }
    threshold->SetInputArrayToProcess(0, 0, 0, vtkDataObject::FIELD_ASSOCIATION_CELLS, name);
    threshold->SetLowerThreshold(1);
    threshold->SetUpperThreshold(1);
    threshold->Update();
    out = threshold->GetOutputPort();
    last = threshold;
  }

  if (last) {
    if (!last->GetOutput()) {
      removeActors(renderer);
      qDebug() << "ERROR: Threshold output is null";
      return false;
    }
    if (last->GetOutput()->GetNumberOfCells() == 0) {
      qDebug() << "WARNING: Threshold resulted in 0 cells (all materials or layers hidden?)";
    }
    showFiltered(renderer, out);
  } else {
    showDataSet(renderer, grid);
  }

  if (camera) {
    camera->SetPosition(camPos);
    camera->SetFocalPoint(camFocal);
    camera->SetViewUp(camViewUp);
    renderer->ResetCameraClippingRange();
  }
  return true;
}

bool GridRenderer::setMaterialVisibility(vtkDataSet* grid, const std::unordered_map<int, bool>& visible,
                                         bool* changed) {
  auto* cellData = grid->GetCellData();
  if (!cellData) return false;

  auto* matIdArray = vtkIntArray::SafeDownCast(cellData->GetArray("MaterialId"));
  if (!matIdArray) return false;

  if (changed) *changed = false;
  auto visibilityArray = vtkUnsignedCharArray::SafeDownCast(cellData->GetArray("CellVisibility"));
  if (visibilityArray && visibilityArray->GetNumberOfTuples() != grid->GetNumberOfCells()) {
    cellData->RemoveArray("CellVisibility");  // stale after a refinement: start over
    visibilityArray = nullptr;
  }
  if (!visibilityArray) {
    if (changed) *changed = true;
    visibilityArray = vtkUnsignedCharArray::New();  // owned by the cell data once added
    visibilityArray->SetName("CellVisibility");
    visibilityArray->SetNumberOfComponents(1);
    visibilityArray->SetNumberOfTuples(grid->GetNumberOfCells());
    cellData->AddArray(visibilityArray);
    visibilityArray->Delete();
  }

  for (vtkIdType cellId = 0; cellId < grid->GetNumberOfCells(); ++cellId) {
    const auto it = visible.find(matIdArray->GetValue(cellId));
    const unsigned char now = it == visible.end() || it->second ? 1 : 0;
    // A new array holds uninitialised bytes and already reported changed; only compare an existing one.
    if (changed && !*changed && visibilityArray->GetValue(cellId) != now) *changed = true;
    visibilityArray->SetValue(cellId, now);
  }

  visibilityArray->Modified();
  cellData->Modified();
  grid->Modified();
  return true;
}

void GridRenderer::setLayerVisibility(vtkDataSet* grid, GridLayers::Dims dims, GridLayers::Propagation layers,
                                      GridLayers::LayerRange range) {
  auto* cellData = grid->GetCellData();
  if (range.min == 1 && range.max == layers.maxCellLayers) {
    cellData->RemoveArray("LayerVisibility");
  } else {
    auto visibility = vtkSmartPointer<vtkUnsignedCharArray>::New();
    visibility->SetName("LayerVisibility");
    visibility->SetNumberOfTuples(grid->GetNumberOfCells());
    for (vtkIdType cellId = 0; cellId < grid->GetNumberOfCells(); ++cellId) {
      const int layer = GridLayers::cellLayer(cellId, layers.axis, dims);
      visibility->SetValue(cellId, layer >= range.min && layer <= range.max ? 1 : 0);
    }
    cellData->AddArray(visibility);
  }
  grid->Modified();
}

void GridRenderer::removeActors(vtkRenderer* renderer) {
  if (surfaceActor_) renderer->RemoveActor(surfaceActor_);
  if (volumeActor_) renderer->RemoveActor(volumeActor_);
  surfaceActor_ = nullptr;
  volumeActor_ = nullptr;
}

void GridRenderer::setEdges(const bool visible) const {
  for (vtkActor* actor : {surfaceActor_.GetPointer(), volumeActor_.GetPointer()}) {
    if (!actor) continue;
    actor->GetProperty()->SetRepresentationToSurface();
    actor->GetProperty()->SetEdgeVisibility(visible);
    actor->GetProperty()->SetLineWidth(1.4f);
    actor->GetProperty()->SetEdgeColor(0.1, 0.1, 0.1);
  }
}
