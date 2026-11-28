#include "GridColoring.h"

#include "Types.h"
#include <QDebug>
#include <cmath>
#include <unordered_map>
#include <vtkCellData.h>
#include <vtkDataSetMapper.h>
#include <vtkFloatArray.h>
#include <vtkIdTypeArray.h>
#include <vtkIntArray.h>
#include <vtkLookupTable.h>
#include <vtkPolyDataMapper.h>
#include <vtkTextProperty.h>
#include <vtkUnsignedIntArray.h>
#include "GridData.h"
#include "MaterialData.h"

namespace {
// One name per HydroProperty, in enum order.
constexpr const char* kPropertyNames[] = {"Kx",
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
constexpr int kPropertyCount = static_cast<int>(std::size(kPropertyNames));

vtkPolyDataMapper* surfaceMapper(vtkActor* actor) {
  return actor ? vtkPolyDataMapper::SafeDownCast(actor->GetMapper()) : nullptr;
}
vtkDataSetMapper* volumeMapper(vtkActor* actor) {
  return actor ? vtkDataSetMapper::SafeDownCast(actor->GetMapper()) : nullptr;
}

template <class Mapper>
void colourByCellArray(Mapper* mapper, const char* array, const double lo, const double hi) {
  mapper->SetScalarModeToUseCellFieldData();
  mapper->SelectColorArray(array);
  mapper->SetScalarVisibility(true);
  mapper->SetColorModeToMapScalars();
  mapper->SetScalarRange(lo, hi);
}

void fillPropertyArray(vtkDataSet* grid, vtkFloatArray* array, const Model::GridData& data,
                       const Model::HydroProperty property) {
  for (vtkIdType cellId = 0; cellId < grid->GetNumberOfCells(); ++cellId) {
    array->SetValue(cellId, static_cast<float>(data.getCellProperty(cellId, property)));
  }
  array->Modified();
}
}  // namespace

const char* GridColoring::arrayName(const Model::HydroProperty property) {
  return kPropertyNames[static_cast<int>(property)];
}

// ===================== material colouring =====================

void GridColoring::applyMaterialPalette(const Scene& scene, const std::vector<Model::MaterialDefinition>& materials) {
  auto lut = vtkSmartPointer<vtkLookupTable>::New();

  const int n = static_cast<int>(materials.size());
  lut->SetNumberOfTableValues(n);
  lut->SetTableRange(0, n - 1);
  lut->Build();

  for (int i = 0; i < n; ++i) {
    const QColor c = ColorUtils::materialDisplayColor(materials[i].id(), materials[i].color());
    lut->SetTableValue(i, c.redF(), c.greenF(), c.blueF(), 1.0);
  }

  if (auto mapper = volumeMapper(scene.volumeActor)) {
    mapper->SetLookupTable(lut);
    mapper->SetScalarRange(0, n - 1);
  }
  if (auto mapper = surfaceMapper(scene.surfaceActor)) {
    mapper->SetLookupTable(lut);
    mapper->SetScalarRange(0, n - 1);
  }
}

void GridColoring::refreshMaterialIndex(vtkDataSet* grid, const std::vector<Model::MaterialDefinition>& materials) {
  if (!grid) return;
  auto cd = grid->GetCellData();
  auto matId = vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"));
  if (!matId) return;

  vtkSmartPointer<vtkUnsignedIntArray> matIdx = vtkUnsignedIntArray::SafeDownCast(cd->GetArray("MaterialIndex"));
  if (!matIdx) {
    matIdx = vtkSmartPointer<vtkUnsignedIntArray>::New();
    matIdx->SetName("MaterialIndex");
    matIdx->SetNumberOfComponents(1);
    matIdx->SetNumberOfTuples(grid->GetNumberOfCells());
    cd->AddArray(matIdx);
  }

  std::unordered_map<int, unsigned int> idToIndex;
  unsigned int lutIndex = 0;
  for (const auto& mat : materials) idToIndex[mat.id()] = lutIndex++;

  for (vtkIdType cid = 0; cid < grid->GetNumberOfCells(); ++cid) {
    const auto it = idToIndex.find(matId->GetValue(cid));
    matIdx->SetValue(cid, it != idToIndex.end() ? it->second : 0);  // first material if not found
  }
  matIdx->Modified();
}

void GridColoring::showMaterials(const Scene& scene, const std::vector<Model::MaterialDefinition>& materials) {
  if (!scene.volumeActor || !scene.grid) return;

  const int maxIndex = static_cast<int>(materials.size()) - 1;
  if (auto mapper = volumeMapper(scene.volumeActor)) colourByCellArray(mapper, "MaterialIndex", 0, maxIndex);
  if (auto mapper = surfaceMapper(scene.surfaceActor)) colourByCellArray(mapper, "MaterialIndex", 0, maxIndex);

  applyMaterialPalette(scene, materials);
}

void GridColoring::syncMaterials(const Scene& scene, const Model::MaterialData& assignments,
                                 const std::vector<Model::MaterialDefinition>& materials) const {
  vtkDataSet* grid = scene.grid;
  if (!grid) return;

  auto cd = grid->GetCellData();
  const auto& cellAssignments = assignments.getAllCellAssignments();

  auto matId = vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"));
  if (!matId) {
    auto arr = vtkSmartPointer<vtkIntArray>::New();
    arr->SetName("MaterialId");
    arr->SetNumberOfComponents(1);
    arr->SetNumberOfTuples(grid->GetNumberOfCells());
    cd->AddArray(arr);
    matId = arr;
  }

  for (vtkIdType i = 0; i < grid->GetNumberOfCells(); ++i) {
    const auto it = cellAssignments.find(i);
    matId->SetValue(i, it != cellAssignments.end() ? it->second : 0);  // 0 = Not_Used
  }

  // Property arrays are not created here: only when switching to the property view.
  refreshMaterialIndex(grid, materials);
  grid->Modified();

  // Copy MaterialIndex to the surface filter output
  if (auto surfaceFilter = scene.surfaceFilter) {
    surfaceFilter->Modified();
    surfaceFilter->Update();

    auto surfOutput = surfaceFilter->GetOutput();
    auto surfCd = surfOutput->GetCellData();
    // vtkOriginalCellIds index the filter's own input: the compacted, filtered grid when a legend/layer filter
    // is on. FullGridCellIds (carried through the filters) index the full grid, which gridMatIdx is.
    auto origCellIds = vtkIdTypeArray::SafeDownCast(surfCd->GetArray("FullGridCellIds"));
    if (!origCellIds) origCellIds = vtkIdTypeArray::SafeDownCast(surfCd->GetArray("vtkOriginalCellIds"));
    auto gridMatIdx = vtkUnsignedIntArray::SafeDownCast(cd->GetArray("MaterialIndex"));

    if (origCellIds && gridMatIdx) {
      if (surfCd->GetArray("MaterialIndex")) surfCd->RemoveArray("MaterialIndex");

      auto surfMatIdx = vtkSmartPointer<vtkUnsignedIntArray>::New();
      surfMatIdx->SetName("MaterialIndex");
      surfMatIdx->SetNumberOfTuples(surfOutput->GetNumberOfCells());
      for (vtkIdType i = 0; i < surfOutput->GetNumberOfCells(); ++i) {
        surfMatIdx->SetValue(i, gridMatIdx->GetValue(origCellIds->GetValue(i)));
      }

      surfCd->AddArray(surfMatIdx);
      surfCd->Modified();
      surfOutput->Modified();
    }
  }

  showMaterials(scene, materials);
}

// ===================== property colouring =====================

void GridColoring::ensurePropertyArrays(vtkDataSet* grid, const Model::GridData& data) {
  if (!grid) return;
  auto cd = grid->GetCellData();
  if (!vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"))) return;

  for (int i = 0; i < kPropertyCount; ++i) {
    // Smart pointer, not auto: a raw pointer would let the new array die at the end of the statement.
    vtkSmartPointer<vtkFloatArray> propArray = vtkFloatArray::SafeDownCast(cd->GetArray(kPropertyNames[i]));
    if (!propArray) {
      propArray = vtkSmartPointer<vtkFloatArray>::New();
      propArray->SetName(kPropertyNames[i]);
      propArray->SetNumberOfComponents(1);
      propArray->SetNumberOfTuples(grid->GetNumberOfCells());
      cd->AddArray(propArray);
    }
    // Values come from GridData, which holds the random fields too.
    fillPropertyArray(grid, propArray, data, static_cast<Model::HydroProperty>(i));
  }

  cd->Modified();
  grid->Modified();
}

void GridColoring::refreshPropertyArrays(vtkDataSet* grid, const Model::GridData& data) {
  if (!grid) return;
  auto cd = grid->GetCellData();
  if (!vtkIntArray::SafeDownCast(cd->GetArray("MaterialId"))) return;

  // The data changed under the colour scale, so the range is recalculated.
  hasCustom_ = false;

  for (int i = 0; i < kPropertyCount; ++i) {
    if (auto propArray = vtkFloatArray::SafeDownCast(cd->GetArray(kPropertyNames[i]))) {
      fillPropertyArray(grid, propArray, data, static_cast<Model::HydroProperty>(i));
    }
  }

  cd->Modified();
  grid->Modified();
  qDebug() << "✓ Updated property arrays from GridData";
}

void GridColoring::pointMappersAt(const Scene& scene, const char* array, const double minValue, const double maxValue) {
  if (auto mapper = surfaceMapper(scene.surfaceActor)) colourByCellArray(mapper, array, minValue, maxValue);
  if (auto mapper = volumeMapper(scene.volumeActor)) colourByCellArray(mapper, array, minValue, maxValue);
}

bool GridColoring::applyProperty(const Scene& scene, const Model::GridData& data, const Model::HydroProperty property,
                                 const Model::HydroProperty current) {
  vtkDataSet* grid = scene.grid;
  if (!grid) return false;

  const char* name = arrayName(property);

  auto propertyArray = grid->GetCellData()->GetArray(name);
  if (!propertyArray) {
    qDebug() << "Property array not found on grid:" << name;
    ensurePropertyArrays(grid, data);
    propertyArray = grid->GetCellData()->GetArray(name);
    if (!propertyArray) {
      qDebug() << "Failed to create property array:" << name;
      return false;
    }
  }

  // Mark modified and push the array through every filter the mappers read from.
  propertyArray->Modified();
  grid->GetCellData()->Modified();
  grid->Modified();
  for (vtkClipDataSet* clip : {scene.clipX, scene.clipY, scene.clipZ}) {
    if (clip) {
      clip->Modified();
      clip->Update();
    }
  }
  if (scene.surfaceFilter) {
    scene.surfaceFilter->Modified();
    scene.surfaceFilter->Update();
  }

  double minValue, maxValue;
  bool logScale;
  if (hasCustom_ && current == property) {
    minValue = customMin_;
    maxValue = customMax_;
    logScale = customLog_;
  } else {
    double range[2];
    propertyArray->GetRange(range);
    minValue = range[0];
    maxValue = range[1];
    logScale = false;
  }

  if (std::abs(minValue - maxValue) < 1e-10) {
    qDebug() << "WARNING: Property array has constant value:" << minValue;
    maxValue = minValue + 1.0;
  }

  rangeMin_ = minValue;
  rangeMax_ = maxValue;
  buildLookupTable(scene, minValue, maxValue, logScale);

  // The data sets the mappers actually read: the last clip in the chain, else the grid.
  vtkDataSet* surfaceData = scene.surfaceFilter ? scene.surfaceFilter->GetOutput() : nullptr;
  vtkDataSet* volumeData = scene.clipZ   ? scene.clipZ->GetOutput()
                           : scene.clipY ? scene.clipY->GetOutput()
                           : scene.clipX ? scene.clipX->GetOutput()
                                         : grid;

  if (surfaceData && surfaceData->GetCellData()->GetArray(name)) {
    if (auto mapper = surfaceMapper(scene.surfaceActor)) {
      colourByCellArray(mapper, name, minValue, maxValue);
      mapper->Modified();
    }
  }
  if (volumeData && volumeData->GetCellData()->GetArray(name)) {
    if (auto mapper = volumeMapper(scene.volumeActor)) {
      colourByCellArray(mapper, name, minValue, maxValue);
      mapper->Modified();
    }
  }

  if (legend_) {
    if (auto mapper = surfaceMapper(scene.surfaceActor)) legend_->SetLookupTable(mapper->GetLookupTable());
    legend_->SetTitle(Model::getHydroPropertyDisplayName(property).c_str());
  }
  return true;
}

void GridColoring::setCustomRange(const Scene& scene, const Model::HydroProperty property, const double minVal,
                                  const double maxVal, const bool logScale) {
  hasCustom_ = true;
  customMin_ = minVal;
  customMax_ = maxVal;
  customLog_ = logScale;
  rangeMin_ = minVal;
  rangeMax_ = maxVal;

  buildLookupTable(scene, minVal, maxVal, logScale);
  pointMappersAt(scene, arrayName(property), minVal, maxVal);

  if (legend_) legend_->SetTitle(Model::getHydroPropertyDisplayName(property).c_str());
}

void GridColoring::buildLookupTable(const Scene& scene, const double minValue, const double maxValue,
                                    const bool logScale) {
  auto lut = vtkSmartPointer<vtkLookupTable>::New();

  if (logScale && minValue > 0) {
    lut->SetScaleToLog10();
  } else {
    lut->SetScaleToLinear();
  }

  // Rainbow: blue -> cyan -> green -> yellow -> red
  lut->SetHueRange(0.667, 0.0);
  lut->SetSaturationRange(1.0, 1.0);
  lut->SetValueRange(1.0, 1.0);
  lut->SetTableRange(minValue, maxValue);
  lut->SetNumberOfTableValues(256);
  lut->Build();

  if (auto mapper = surfaceMapper(scene.surfaceActor)) {
    mapper->SetLookupTable(lut);
    mapper->SetScalarRange(minValue, maxValue);
  }
  if (auto mapper = volumeMapper(scene.volumeActor)) {
    mapper->SetLookupTable(lut);
    mapper->SetScalarRange(minValue, maxValue);
  }

  if (!legend_) {
    legend_ = vtkSmartPointer<vtkScalarBarActor>::New();
    legend_->SetLookupTable(lut);
    legend_->SetNumberOfLabels(5);

    // Bottom-right corner of the viewport
    legend_->SetWidth(0.12);
    legend_->SetHeight(0.5);
    legend_->SetPosition(0.87, 0.25);

    legend_->GetLabelTextProperty()->SetFontSize(10);
    legend_->GetTitleTextProperty()->SetFontSize(12);
    legend_->GetTitleTextProperty()->SetBold(true);

  } else {
    legend_->SetLookupTable(lut);
  }
  // A rebuild (RemoveAllViewProps) drops the bar from the renderer: put it back whenever it is missing.
  if (scene.renderer && !scene.renderer->HasViewProp(legend_)) scene.renderer->AddViewProp(legend_);

  legend_->SetVisibility(true);
}
