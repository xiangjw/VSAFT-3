#include "VTKView.h"
#include "SelectionManager.h"
#include "GridBuilder.h"  
#include <QVBoxLayout>
#include <QApplication>
#include <QVTKOpenGLNativeWidget.h>
#include <vtkUnsignedIntArray.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <vtkOrientationMarkerWidget.h>
#include <vtkAxesActor.h>
#include <vtkOutlineFilter.h>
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
#include <vtkCamera.h>          // ADD THIS LINE
#include <algorithm>
#include "ProjectManager.h" // Add this at the top of the file, after other includes

VTKView::VTKView(std::vector<MaterialDef>* sharedMaterials, QWidget* parent) 
    : QWidget(parent), materialDefs_(sharedMaterials) {
    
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

    setupDefaultPipeline();
    installInteractorStyle();
}

void VTKView::setupDefaultPipeline() {
    renderer_->SetBackground(0.1, 0.1, 0.15);
    auto axes = vtkSmartPointer<vtkAxesActor>::New();
    auto omw = vtkSmartPointer<vtkOrientationMarkerWidget>::New();
    omw->SetOrientationMarker(axes);
    omw->SetInteractor(vtkWidget_->interactor());
    omw->SetEnabled(1);
    omw->SetInteractive(0);
}

void VTKView::installInteractorStyle() {
    auto style = vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
    vtkWidget_->interactor()->SetInteractorStyle(style);

    vtkWidget_->interactor()->AddObserver(vtkCommand::LeftButtonPressEvent, this, &VTKView::onLeftButtonPress);
    vtkWidget_->interactor()->AddObserver(vtkCommand::MouseMoveEvent, this, &VTKView::onMouseMove);
}

void VTKView::onLeftButtonPress(vtkObject*, unsigned long, void*) {
    int* pos = vtkWidget_->interactor()->GetEventPosition();
    auto mods = QApplication::keyboardModifiers();
    const bool append = mods.testFlag(Qt::ShiftModifier);
    const bool remove = mods.testFlag(Qt::ControlModifier);

    auto replaceIfNone = [&](auto clearFn) {
        if (!append && !remove) clearFn();
    };

    if (mode_ == SelectionMode::Face) {
        cellPicker_->InitializePickList();
        cellPicker_->AddPickList(surfaceActor_);
        cellPicker_->PickFromListOn();
        if (cellPicker_->Pick(pos[0], pos[1], 0, renderer_) && cellPicker_->GetActor() == surfaceActor_) {
            auto surfCellId = cellPicker_->GetCellId();
            auto volCellId  = selection_->MapSurfaceCellToVolumeCell(surfCellId);
            double p[3]; cellPicker_->GetPickPosition(p);
            if (remove) selection_->RemovePickedFace(volCellId, surfCellId);
            else { replaceIfNone([&]{ selection_->ClearPickedFaces(); }); selection_->AddPickedFace(volCellId, surfCellId); }
            emit signalFacePicked(volCellId, surfCellId);
            emit signalFacePickedWithPos(volCellId, surfCellId, p[0], p[1], p[2]);
            selection_->UpdateFaceOverlay(renderer_);
            vtkWidget_->renderWindow()->Render();
        }
    } else if (mode_ == SelectionMode::Node) {
        if (pointPicker_->Pick(pos[0], pos[1], 0, renderer_)) {
            auto pid = pointPicker_->GetPointId();
            double p[3]; grid_->GetPoint(pid, p);
            if (remove) selection_->RemovePickedNode(pid);
            else { replaceIfNone([&]{ selection_->ClearPickedNodes(); }); selection_->AddPickedNode(pid); }
            emit signalNodePicked(pid);
            emit signalNodePickedWithPos(pid, p[0], p[1], p[2]);

            selection_->UpdateNodeOverlay(renderer_);
            vtkWidget_->renderWindow()->Render();
        }
    } else if (mode_ == SelectionMode::Cell) {
        cellPicker_->InitializePickList();
        cellPicker_->AddPickList(volumeActor_);
        cellPicker_->PickFromListOn();
        if (cellPicker_->Pick(pos[0], pos[1], 0, renderer_) && cellPicker_->GetActor() == volumeActor_) {
            auto cid = cellPicker_->GetCellId();
            double p[3]; cellPicker_->GetPickPosition(p);
            if (remove) selection_->RemovePickedCell(cid);
            else { replaceIfNone([&]{ selection_->ClearCellSelection(); }); selection_->AddPickedCell(cid); }
            emit signalCellPicked(cid, p[0], p[1], p[2]);
            selection_->UpdateCellOverlay(renderer_, grid_);
            vtkWidget_->renderWindow()->Render();
        }
    }
}

void VTKView::onMouseMove([[maybe_unused]] vtkObject* caller, [[maybe_unused]] unsigned long eventId,
                          [[maybe_unused]] void* callData) {
    if (!hoverEnabled_ || !grid_) return;
    
    int* pos = vtkWidget_->interactor()->GetEventPosition();
    
    // Try to pick volume cells first (for clipped interior)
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
    
    // No cell under mouse - emit -1 to clear info
    emit signalCellHovered(-1, 0, 0, 0);
}

void VTKView::buildGrid(int nx, int ny, int nz, double dx, double dy, double dz) {
    nx_ = nx; ny_ = ny; nz_ = nz;
    selection_ = std::make_unique<SelectionManager>();
    grid_ = Model::GridBuilder::BuildStructuredHexGrid(nx, ny, nz, dx, dy, dz);
    grid_->GetBounds(bounds_);

    renderer_->RemoveAllViewProps();
    rebuildClipPipeline();
    rebuildSurfaceAndVolumeActors();

    selection_->Init(grid_, surfaceActor_, nx_, ny_, nz_);

    // Setup materials BEFORE camera reset
    ensureHeadArray();
    ensureMaterialArrays();  // This creates the arrays and sets up coloring
    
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
    
    resetCamera();
    vtkWidget_->renderWindow()->Render();
}

void VTKView::rebuildClipPipeline() {
    planeX_ = vtkSmartPointer<vtkPlane>::New();
    planeY_ = vtkSmartPointer<vtkPlane>::New();
    planeZ_ = vtkSmartPointer<vtkPlane>::New();

    auto setPlane = [&](Axis ax, vtkPlane* p) {
        double origin[3] = {0,0,0}, normal[3] = {0,0,0};
        double min = 0, max = 0;
        if (ax == Axis::X) { min=bounds_[0]; max=bounds_[1]; origin[0] = min + clipNorm01_[0]*(max-min); normal[0] = clipFromMin_[0] ? 1 : -1; }
        if (ax == Axis::Y) { min=bounds_[2]; max=bounds_[3]; origin[1] = min + clipNorm01_[1]*(max-min); normal[1] = clipFromMin_[1] ? 1 : -1; }
        if (ax == Axis::Z) { min=bounds_[4]; max=bounds_[5]; origin[2] = min + clipNorm01_[2]*(max-min); normal[2] = clipFromMin_[2] ? 1 : -1; }
        p->SetOrigin(origin);
        p->SetNormal(normal);
    };
    setPlane(Axis::X, planeX_.GetPointer());
    setPlane(Axis::Y, planeY_.GetPointer());
    setPlane(Axis::Z, planeZ_.GetPointer());

    clipX_ = nullptr; clipY_ = nullptr; clipZ_ = nullptr;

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
        if (out) clipY_->SetInputConnection(out); else clipY_->SetInputData(grid_);
        clipY_->SetClipFunction(planeY_);
        clipY_->InsideOutOff();
        clipY_->Update();
        out = clipY_->GetOutputPort();
    }
    if (clipEnabled_[2]) {
        clipZ_ = vtkSmartPointer<vtkClipDataSet>::New();
        if (out) clipZ_->SetInputConnection(out); else clipZ_->SetInputData(grid_);
        clipZ_->SetClipFunction(planeZ_);
        clipZ_->InsideOutOff();
        clipZ_->Update();
        out = clipZ_->GetOutputPort();
    }

    surfFilter_ = vtkSmartPointer<vtkDataSetSurfaceFilter>::New();
    if (out) surfFilter_->SetInputConnection(out);
    else     surfFilter_->SetInputData(grid_);
    surfFilter_->PassThroughCellIdsOn();
    surfFilter_->PassThroughPointIdsOn();
    // IMPORTANT: Make sure cell data is passed through
    surfFilter_->SetNonlinearSubdivisionLevel(0);
    surfFilter_->Update();
}

void VTKView::rebuildSurfaceAndVolumeActors() {
    // Surface
    auto surfMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    surfMapper->SetInputConnection(surfFilter_->GetOutputPort());
    surfMapper->SetScalarModeToUseCellData();
    surfMapper->SetScalarVisibility(false);  // Will be enabled by setMaterialColoring
    surfaceActor_ = vtkSmartPointer<vtkActor>::New();
    surfaceActor_->SetMapper(surfMapper);
    surfaceActor_->GetProperty()->SetOpacity(1.0);
    // DON'T set a solid color - let scalar coloring work
    renderer_->AddActor(surfaceActor_);  // RE-ENABLE THIS

    // Volume
    auto volMapper = vtkSmartPointer<vtkDataSetMapper>::New();
    if (clipZ_) volMapper->SetInputConnection(clipZ_->GetOutputPort());
    else if (clipY_) volMapper->SetInputConnection(clipY_->GetOutputPort());
    else if (clipX_) volMapper->SetInputConnection(clipX_->GetOutputPort());
    else            volMapper->SetInputData(grid_);
    volMapper->SetScalarModeToUseCellData();
    volMapper->SetScalarVisibility(false);  // Will be enabled by setMaterialColoring
    volumeActor_ = vtkSmartPointer<vtkActor>::New();
    volumeActor_->SetMapper(volMapper);
    volumeActor_->GetProperty()->SetOpacity(1.0);
    // DON'T set a solid color here either!
    renderer_->AddActor(volumeActor_);
}

void VTKView::resetCamera() { 
    renderer_->ResetCamera();
    vtkWidget_->renderWindow()->Render();
}

void VTKView::enableFacePicking() { mode_ = SelectionMode::Face; }
void VTKView::enableNodePicking() { mode_ = SelectionMode::Node; }
void VTKView::enableCellPicking() { mode_ = SelectionMode::Cell; }

void VTKView::ensureHeadArray() {
    if (!grid_) return;
    auto pd = grid_->GetPointData();
    if (!pd) return;  // Add null check for point data
    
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
        head = newHead;  // Update head pointer to the newly created array
    }
    pd->SetActiveScalars("Head");
}



void VTKView::applyMaterialLUTColors() {
    auto lut = vtkSmartPointer<vtkLookupTable>::New();
    int n = static_cast<int>(materialDefs_->size());
    lut->SetNumberOfTableValues(n);
    lut->SetTableRange(0, n - 1);
    lut->Build();
    
    for (int i = 0; i < n; ++i) {
        const MaterialDef& mat = (*materialDefs_)[i];
        QColor c = mat.color;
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

void VTKView::onAssignMaterialToSelection(int materialId) {
    selection_->ApplyMaterialToPickedCells(grid_, materialId);
    selection_->ApplyMaterialPropertiesToCells(grid_, materialId, *materialDefs_);
    updateMaterialColors();
    vtkWidget_->renderWindow()->Render();
}
void VTKView::onClearCellSelection() { selection_->ClearCellSelection(); selection_->UpdateCellOverlay(renderer_, grid_); vtkWidget_->renderWindow()->Render(); }
void VTKView::onSelectCellLayers(Axis axis, bool fromMin, int layers) { selection_->SelectCellLayers(axis, fromMin, layers); selection_->UpdateCellOverlay(renderer_, grid_); vtkWidget_->renderWindow()->Render(); }

void VTKView::onMaterialChanged(double, double, double, double) { updateMaterialsLegend(); vtkWidget_->renderWindow()->Render(); }

void VTKView::onShowScalar(const QString& name) {
  if (name == "Head") {
    setHeadColoring();
  }
  else {
    // Any other selection → show materials
    setMaterialColoring();
  }
  vtkWidget_->renderWindow()->Render();
}

void VTKView::onModelSettingsChanged(bool transient, double dt) { modelSettings_.transient = transient; modelSettings_.dt = dt; }

void VTKView::onSelectFaceGroup(FaceGroup group) {
    auto picks = selection_->SelectFaceGroup(group);
    for (const auto& p : picks) emit signalFacePicked(p.volCellId, p.surfCellId);
    selection_->UpdateFaceOverlay(renderer_);
    vtkWidget_->renderWindow()->Render();
}

void VTKView::onClipEnabled(Axis axis, bool enabled) {
    int idx = (axis==Axis::X?0:axis==Axis::Y?1:2);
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

void VTKView::onClipPosition(Axis axis, double normalized01) {
    int idx = (axis==Axis::X?0:axis==Axis::Y?1:2);
    clipNorm01_[idx] = (normalized01 < 0.0) ? 0.0 : (normalized01 > 1.0) ? 1.0 : normalized01;
    onClipEnabled(axis, clipEnabled_[idx]);
}

void VTKView::onClipFromMin(Axis axis, bool fromMin) {
    int idx = (axis==Axis::X?0:axis==Axis::Y?1:2);
    clipFromMin_[idx] = fromMin;
    onClipEnabled(axis, clipEnabled_[idx]);
}

void VTKView::onBCColorChanged(int bcId, const QColor& color) {
    bcColors_[bcId] = color;
    applyBCOverlayColors();
    vtkWidget_->renderWindow()->Render();
}

void VTKView::onBoundaryConditionsModified() {
    updateBCColors();
    applyBCOverlayColors();
    vtkWidget_->renderWindow()->Render();
}

void VTKView::updateBCColors() {
    // Get all BC definitions from ProjectManager
    auto& bcData = Module::ProjectManager::instance().bcData();  // ✅ Changed from boundaryConditionData()
    const auto& allBCs = bcData.getAllBCDefinitions();
    
    // Update color map
    bcColors_.clear();
    for (const auto& bc : allBCs) {
        bcColors_[bc.id] = bc.color;
    }
}

void VTKView::applyBCOverlayColors() {
    // Get BC assignments from ProjectManager
    auto& bcData = Module::ProjectManager::instance().bcData();  // ✅ Changed from boundaryConditionData()
    const auto& faceAssignments = bcData.getAllFaceAssignments();
    
    // Apply colors based on actual BC assignments
    for (const auto& [faceId, bcId] : faceAssignments) {
        auto colorIt = bcColors_.find(bcId);
        if (colorIt != bcColors_.end()) {
            // TODO: Apply color to face in VTK grid
            // This would involve creating/updating a color array on surface cells
        }
    }
}

/* void VTKView::onMaterialColorChanged(int materialId, const QColor& color) {
    // Update the color in materialDefs_ by finding the material with matching ID
    for (auto& mat : materialDefs_) {
        if (mat.id == materialId) {
            mat.color = color;
            break;
        }
    }
    
    // Only update visualization if grid exists
    if (!grid_ || !surfaceActor_) return;
    
    applyMaterialLUTColors();
    vtkWidget_->renderWindow()->Render();
}
*/

void VTKView::updateMaterialsLegend() { /* TODO: viewport annotation */ }



void VTKView::refreshMaterialIndexArray() {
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

  std::unordered_map<int, unsigned int> idToIndex;
  for (unsigned int i = 0; i < materialDefs_->size(); ++i)
    idToIndex[(*materialDefs_)[i].id] = i;

  for (vtkIdType cid = 0; cid < grid_->GetNumberOfCells(); ++cid) {
    int id = matId->GetValue(cid);
    unsigned int idx = 0;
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

  // Work with volume mapper - VTK 9.5 compatible
  auto volMapper = vtkDataSetMapper::SafeDownCast(volumeActor_->GetMapper());
  if (volMapper) {
      volMapper->SetScalarModeToUseCellFieldData();
      volMapper->SelectColorArray("MaterialIndex");
      volMapper->SetScalarVisibility(true);
      volMapper->SetColorModeToMapScalars();
      volMapper->SetScalarRange(0, materialDefs_->size() - 1);
  }

  // Work with surface mapper - VTK 9.5 compatible
  if (surfaceActor_) {
      auto surfMapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
      if (surfMapper) {
          surfMapper->SetScalarModeToUseCellFieldData();
          surfMapper->SelectColorArray("MaterialIndex");
          surfMapper->SetScalarVisibility(true);
          surfMapper->SetColorModeToMapScalars();
          surfMapper->SetScalarRange(0, materialDefs_->size() - 1);
      }
  }

  applyMaterialLUTColors();
  vtkWidget_->renderWindow()->Render();
}

void VTKView::setHeadColoring() {
  if (!surfaceActor_)
    return;
  ensureHeadArray();
  auto surfMapper = vtkPolyDataMapper::SafeDownCast(surfaceActor_->GetMapper());
  if (!surfMapper)
    return;
  surfMapper->SetScalarModeToUsePointData();
  surfMapper->SelectColorArray("Head");
  surfMapper->SetScalarVisibility(true);
  // Volume remains colored by material to keep interior context
}


void VTKView::ensureMaterialArrays() {
  if (!grid_) return;
  
  auto cd = grid_->GetCellData();
  
  // Create MaterialId array
  auto matId = vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"));
  if (!matId) {
    auto arr = vtkSmartPointer<vtkIntArray>::New();
    arr->SetName("MaterialId");
    arr->SetNumberOfComponents(1);
    arr->SetNumberOfTuples(grid_->GetNumberOfCells());
    for (vtkIdType i = 0; i < grid_->GetNumberOfCells(); ++i)
      arr->SetValue(i, 0);
    cd->AddArray(arr);
  }
  
  // Create property arrays
  auto ensureProp = [cd](const char* name) {
    auto a = vtkFloatArray::SafeDownCast(cd->GetArray(name));
    if (!a) {
      auto arr = vtkSmartPointer<vtkFloatArray>::New();
      arr->SetName(name);
      arr->SetNumberOfComponents(1);
      arr->SetNumberOfTuples(cd->GetArray("MaterialId")->GetNumberOfTuples());
      arr->FillComponent(0, 0.0f);
      cd->AddArray(arr);
    }
  };
  ensureProp("Kx");
  ensureProp("Ky");
  ensureProp("Kz");
  ensureProp("Ss");
  
  // Create/update MaterialIndex array
  refreshMaterialIndexArray();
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

void VTKView::updateMaterialColors() {
  if (!grid_) return;
  
  refreshMaterialIndexArray();
  grid_->Modified();  // Mark grid as modified
  setMaterialColoring();
  vtkWidget_->renderWindow()->Render();
}


void VTKView::onToggleCellBoundaries(bool on) {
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
    
    // Get the updated VTK grid
    grid_ = gridData.grid();
    if (!grid_) {
        return;
    }
    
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

void VTKView::setView(ViewDirection direction) {
    if (!renderer_ || !renderer_->GetActiveCamera()) return;
    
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
            camera->SetViewUp(0, 1, 0);  // Y is up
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
            camera->SetViewUp(0, 0, 1);  // Z is up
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
