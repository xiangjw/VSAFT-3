#include "GridRenderer.h"

#include <QDebug>
#include <vtkCamera.h>
#include <vtkCellData.h>
#include <vtkIntArray.h>
#include <vtkThreshold.h>
#include <vtkUnsignedCharArray.h>
#include <vtkUnstructuredGrid.h>
#include <vtkDataSetMapper.h>
#include <vtkPointData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>

void GridRenderer::rebuildClipChain(vtkDataSet* grid) {
  double bounds[6];
  grid->GetBounds(bounds);

  vtkSmartPointer<vtkPlane>* planes[3] = {&planeX_, &planeY_, &planeZ_};
  for (int axis = 0; axis < 3; ++axis) {
    *planes[axis] = vtkSmartPointer<vtkPlane>::New();
    double origin[3] = {0, 0, 0}, normal[3] = {0, 0, 0};
    const double lo = bounds[2 * axis], hi = bounds[2 * axis + 1];
    origin[axis] = lo + clip.norm01[axis] * (hi - lo);
    normal[axis] = clip.fromMin[axis] ? 1 : -1;
    (*planes[axis])->SetOrigin(origin);
    (*planes[axis])->SetNormal(normal);
  }

  clipX_ = nullptr;
  clipY_ = nullptr;
  clipZ_ = nullptr;

  // Each enabled clip reads the previous one, or the grid for the first.
  vtkSmartPointer<vtkClipDataSet>* clips[3] = {&clipX_, &clipY_, &clipZ_};
  vtkAlgorithmOutput* out = nullptr;
  for (int axis = 0; axis < 3; ++axis) {
    if (!clip.enabled[axis]) continue;
    auto filter = vtkSmartPointer<vtkClipDataSet>::New();
    if (out) {
      filter->SetInputConnection(out);
    } else {
      filter->SetInputData(grid);
    }
    filter->SetClipFunction(*planes[axis]);
    filter->InsideOutOff();
    filter->Update();
    out = filter->GetOutputPort();
    *clips[axis] = filter;
  }

  surfFilter_ = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
  if (out) {
    surfFilter_->SetInputConnection(out);
  } else {
    surfFilter_->SetInputData(grid);
  }
  surfFilter_->PassThroughCellIdsOn();
  surfFilter_->PassThroughPointIdsOn();
  surfFilter_->SetNonlinearSubdivisionLevel(0);

  // Force an update so the original-id arrays exist.
  surfFilter_->Update();

  if (auto surfOutput = surfFilter_->GetOutput()) {
    if (auto origPointIds = surfOutput->GetPointData()->GetArray("vtkOriginalPointIds")) {
      qDebug() << "✓ vtkOriginalPointIds array created with" << origPointIds->GetNumberOfTuples() << "entries";
    } else {
      qDebug() << "✗ WARNING: vtkOriginalPointIds array NOT created!";
    }
  }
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
  rebuildClipChain(grid);
  removeActors(renderer);

  auto surface = vtkSmartPointer<vtkPolyDataMapper>::New();
  surface->SetInputConnection(surfFilter_->GetOutputPort());
  surface->SetScalarVisibility(false);  // the caller turns colouring on

  auto volume = vtkSmartPointer<vtkDataSetMapper>::New();
  if (lastClip()) {
    volume->SetInputConnection(lastClip()->GetOutputPort());
  } else {
    volume->SetInputData(grid);
  }
  volume->SetScalarVisibility(false);

  installActors(renderer, surface, volume);
}

void GridRenderer::showFiltered(vtkRenderer* renderer, vtkAlgorithmOutput* output) {
  removeActors(renderer);

  surfFilter_ = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
  surfFilter_->SetInputConnection(output);
  surfFilter_->PassThroughCellIdsOn();
  surfFilter_->PassThroughPointIdsOn();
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

  // PassThroughPointIdsOn makes vtkOriginalPointIds, which node picking needs.
  surfFilter_ = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
  surfFilter_->SetInputData(data);
  surfFilter_->PassThroughCellIdsOn();
  surfFilter_->PassThroughPointIdsOn();
  surfFilter_->Update();

  auto surface = vtkSmartPointer<vtkPolyDataMapper>::New();
  surface->SetInputConnection(surfFilter_->GetOutputPort());

  auto volume = vtkSmartPointer<vtkDataSetMapper>::New();
  volume->SetInputData(data);

  installActors(renderer, surface, volume);
}

bool GridRenderer::rebuildWithVisibility(vtkRenderer* renderer, vtkDataSet* grid) {
  auto* visArray = vtkUnsignedCharArray::SafeDownCast(grid->GetCellData()->GetArray("CellVisibility"));

  vtkCamera* camera = renderer->GetActiveCamera();
  double camPos[3], camFocal[3], camViewUp[3];
  if (camera) {
    camera->GetPosition(camPos);
    camera->GetFocalPoint(camFocal);
    camera->GetViewUp(camViewUp);
  }

  removeActors(renderer);

  // Always rebuild from scratch, starting from the clipped grid when clipping is on
  vtkSmartPointer<vtkDataSet> workingGrid;
  if (vtkClipDataSet* last = lastClip()) {
    last->Update();
    auto clipOutput = last->GetOutput();
    if (!clipOutput) {
      qDebug() << "ERROR: clip output is null";
      return false;
    }
    auto clipped = vtkSmartPointer<vtkUnstructuredGrid>::New();
    clipped->ShallowCopy(clipOutput);
    workingGrid = clipped;
  } else {
    workingGrid = grid;
  }

  vtkSmartPointer<vtkDataSet> finalDataSet = workingGrid;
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
      return false;
    }
    if (thresholdOutput->GetNumberOfCells() == 0) {
      qDebug() << "WARNING: Threshold resulted in 0 cells (all materials hidden?)";
    }
    finalDataSet = thresholdOutput;
  }

  // Surface filter keeps the original point ids, which node picking needs
  showDataSet(renderer, finalDataSet);

  if (camera) {
    camera->SetPosition(camPos);
    camera->SetFocalPoint(camFocal);
    camera->SetViewUp(camViewUp);
    renderer->ResetCameraClippingRange();
  }
  return true;
}

bool GridRenderer::setMaterialVisibility(vtkDataSet* grid, const std::unordered_map<int, bool>& visible) {
  auto* cellData = grid->GetCellData();
  if (!cellData) return false;

  auto* matIdArray = vtkIntArray::SafeDownCast(cellData->GetArray("MaterialId"));
  if (!matIdArray) return false;

  auto visibilityArray = vtkUnsignedCharArray::SafeDownCast(cellData->GetArray("CellVisibility"));
  if (!visibilityArray) {
    visibilityArray = vtkUnsignedCharArray::New();  // owned by the cell data once added
    visibilityArray->SetName("CellVisibility");
    visibilityArray->SetNumberOfComponents(1);
    visibilityArray->SetNumberOfTuples(grid->GetNumberOfCells());
    cellData->AddArray(visibilityArray);
    visibilityArray->Delete();
  }

  for (vtkIdType cellId = 0; cellId < grid->GetNumberOfCells(); ++cellId) {
    const auto it = visible.find(matIdArray->GetValue(cellId));
    visibilityArray->SetValue(cellId, it == visible.end() || it->second ? 1 : 0);
  }

  visibilityArray->Modified();
  cellData->Modified();
  grid->Modified();
  return true;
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
