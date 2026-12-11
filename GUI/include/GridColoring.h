#pragma once

#include <vector>
#include <vtkActor.h>
#include <vtkDataSet.h>
#include <vtkDataSetSurfaceFilter.h>
#include <vtkRenderer.h>
#include <vtkScalarBarActor.h>
#include <vtkSmartPointer.h>
#include "HydroProperties.h"
#include "MaterialDefinition.h"

namespace Model {
class GridData;
class MaterialData;
}  // namespace Model

/**
 * @brief Colours the grid, by material or by a hydraulic property.
 *
 * Owns the property colour scale (custom or automatic range) and the legend bar. What it
 * colours (arrays, mappers) comes in on each call as a `Scene`, because the view replaces
 * the actors and filters whenever it rebuilds the pipeline. It never renders: the caller does.
 */
class GridColoring {
public:
  /** Everything colouring touches. Pointers are borrowed; null actors and filters are skipped. */
  struct Scene {
    vtkRenderer* renderer = nullptr;
    vtkDataSet* grid = nullptr;
    vtkActor* surfaceActor = nullptr;
    vtkActor* volumeActor = nullptr;
    vtkDataSetSurfaceFilter* surfaceFilter = nullptr;
  };

  // ----- material colouring -----
  /** The only writer of the grid's MaterialId array: creates it if missing, 0 for unassigned cells. */
  static void syncMaterialIds(vtkDataSet* grid, const Model::MaterialData& assignments);
  /** Copies cell material assignments into the grid and surface arrays, then colours by material. */
  void syncMaterials(const Scene& scene, const Model::MaterialData& assignments,
                     const std::vector<Model::MaterialDefinition>& materials) const;
  /** Rebuilds the MaterialIndex array (material id -> palette index) on the grid. */
  static void refreshMaterialIndex(vtkDataSet* grid, const std::vector<Model::MaterialDefinition>& materials);
  /** Points both mappers at MaterialIndex with the material palette. */
  static void showMaterials(const Scene& scene, const std::vector<Model::MaterialDefinition>& materials);
  /** Only swaps the palette, for when material colours change. */
  static void applyMaterialPalette(const Scene& scene, const std::vector<Model::MaterialDefinition>& materials);

  // ----- property colouring -----
  /** Creates any missing property array and fills all of them from the grid data. Needs MaterialId. */
  static void ensurePropertyArrays(vtkDataSet* grid, const Model::GridData& data);
  /** Refills the existing property arrays, retaining the custom colour scale. Needs MaterialId. */
  void refreshPropertyArrays(vtkDataSet* grid, const Model::GridData& data);
  /**
   * Colours by `property`. Selecting another property expires the custom scale.
   * Returns false, and changes nothing visible, when the property array cannot be had.
   */
  bool applyProperty(const Scene& scene, const Model::GridData& data, Model::HydroProperty property);
  /** Fixes the colour scale and recolours with it. */
  void setCustomRange(const Scene& scene, Model::HydroProperty property, double minVal, double maxVal, bool logScale);
  void resetCustomScale() { hasCustom_ = false; }

  double rangeMin() const { return rangeMin_; }
  double rangeMax() const { return rangeMax_; }

  vtkScalarBarActor* legend() const { return legend_; }
  void showLegend(bool visible) const {
    if (legend_) legend_->SetVisibility(visible);
  }

  /** Array name of a property on the grid. */
  static const char* arrayName(Model::HydroProperty property);

private:
  void buildLookupTable(const Scene& scene, double minValue, double maxValue, bool logScale);
  static void pointMappersAt(const Scene& scene, const char* array, double minValue, double maxValue);

  vtkSmartPointer<vtkScalarBarActor> legend_;
  bool hasCustom_ = false;
  Model::HydroProperty customProperty_ = Model::HydroProperty::Kx;
  bool customLog_ = false;
  double customMin_ = 0.0;
  double customMax_ = 1.0;
  double rangeMin_ = 0.0;  ///< Range currently shown, for the colour-scale dialog.
  double rangeMax_ = 1.0;
};
