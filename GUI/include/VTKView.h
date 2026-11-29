#pragma once

#include <QWidget>
#include <QColor>
#include <QMap>
#include <map>
#include <memory>
#include <vtkSmartPointer.h>
#include "ModelSettings.h"
#include <vtkDataSet.h>
#include "SelectionController.h"
#include "Overlays.h"
#include "WorldAxes.h"
#include "GridLayers.h"
#include "PickingService.h"
#include "PointerTool.h"
#include "GridColoring.h"
#include "GridRenderer.h"
#include <vtkAxesActor.h>
#include "MaterialDefinition.h"
#include <vtkRenderedAreaPicker.h>
#include <vtkVector.h>  // ADD THIS - Defines vtkVector2i, vtkVector3d, etc.
#include <vtkScalarBarActor.h>
#include "ProjectManager.h"

namespace Model {
struct BoundaryConditionDefinition;
}

class QLabel;
class QVTKOpenGLNativeWidget;
class vtkRenderer;
class vtkGenericOpenGLRenderWindow;
class vtkUnstructuredGrid;
class vtkActor;
class vtkCellPicker;
class vtkPointPicker;
class vtkDataSetSurfaceFilter;
class vtkClipDataSet;
class vtkPlane;
class vtkObject;
class WellVisualizer;

class VTKView : public QWidget {
  Q_OBJECT

public:
  explicit VTKView(std::vector<Model::MaterialDefinition>* sharedMaterials, QWidget* parent = nullptr);
  ~VTKView() override;
  void buildGrid(int nx, int ny, int nz, double dx, double dy, double dz);
  void resetCamera() const;
  void setView(ViewDirection direction);

  // NEW: Layer-based visibility
  void setVisibleLayerRange(int minLayer, int maxLayer);
  /// Cell layers of the built (refined) grid along the current view axis: the full layer range is 1..this.
  int maxLayerCount() const;

  // Well visualizer access
  WellVisualizer& getWellVisualizer() const { return *wellVisualizer_; }

  /**
   * @brief Update the grid visualization after grid structure changes (e.g., refinement).
   *        This should refresh the VTK pipeline and redraw the grid.
   */
  void updateGrid(bool preservePropertyScale = false);

  /**
   * @brief Update wells visualization based on current stress assignments
   */
  void updateWellsVisualization(); // MOVED FROM PRIVATE TO PUBLIC

  void setHoverEnabled(const bool enabled) { hoverEnabled_ = enabled; }

  // NEW: Camera property access for save/load
  void getCameraProperties(QVector3D& position, QVector3D& focalPoint,
                           QVector3D& viewUp, double& distance) const;
  [[nodiscard]] bool cameraMatchesNamedView() const;
  void setCameraProperties(const QVector3D& position, const QVector3D& focalPoint,
                           const QVector3D& viewUp, double distance) const;

  // Get current view direction
  ViewDirection getCurrentViewDirection() const { return currentViewDirection_; }

  // NEW: Polygon selection
  bool enablePolygonSelection();  // false when no Node or Cell mode is active

  // Add to VTKView class:

  enum class ViewMode {
    Material, // Color by material assignment
    Property // Color by hydraulic property value
  };

  void setViewMode(ViewMode mode, Model::HydroProperty property = Model::HydroProperty::Kx);
  void setPropertyToVisualize(Model::HydroProperty property);
  void setPropertyVisualizationRange(Model::HydroProperty property, double minVal, double maxVal, bool logScale);

  double getCurrentPropertyMin() const { return coloring_.rangeMin(); }

  double getCurrentPropertyMax() const { return coloring_.rangeMax(); }

  // Add getters for current view state
  ViewMode getCurrentViewMode() const { return currentViewMode_; }
  SelectionMode getPickingMode() const;
  SelectionMode pickingTarget() const;

  Model::HydroProperty getCurrentProperty() const { return currentProperty_; }

private:
  ViewMode currentViewMode_{ViewMode::Material};
  Model::HydroProperty currentProperty_{Model::HydroProperty::Kx};

  void applyPropertyColoring(Model::HydroProperty property);
  GridColoring coloring_;  // material/property colouring, colour scale and legend
  GridColoring::Scene scene() const;

signals:
  void signalViewRotated(); // the camera no longer looks along the named view direction
  void signalCellPicked(long cellId, double x, double y, double z);
  void signalCellHovered(long cellId, double x, double y, double z);
  void signalNodePicked(vtkIdType nodeId, double x, double y, double z);
  void signalPickingModeChanged(SelectionMode mode, const QString& modeDescription);
  void signalNodeHovered(vtkIdType nodeId, int bcId, const QString& bcType, double x, double y, double z);
  void signalWellHovered(int wellId, const QString& wellName, const QString& wellType, double x, double y,
                         double z);
  void viewModeChanged(ViewMode mode);
  void propertyLegendDoubleClicked();

public slots:
  void enableNodePicking();
  void enableCellPicking();
  void disablePickingMode();

  void onClearCellSelection();
  void onSelectCellLayers(Axis axis, bool fromMin, int layers);
  void onToggleCellBoundaries(bool on);

  // Clipping
  void onClipEnabled(Axis axis, bool enabled);
  void onClipPosition(Axis axis, double normalized01);
  void onClipFromMin(Axis axis, bool fromMin);

  // Boundary Conditions
  void onBCColorChanged(int bcId, const QColor& color);
  void onBoundaryConditionsModified();

  // Materials
  void onMaterialsModified();
  // Cell assignments changed outside the picking flow (undo/redo): recolour from the model.
  void onMaterialAssignmentsModified();
  bool onAssignMaterialToSelection(int materialId);
  bool onAssignMaterialToSelectionAllLayers(int materialId, int minLayer, int maxLayer);

  // Well
  void onWellsModified();

  // NEW: BC assignment methods
  void onAssignBCToSelection(int bcId);
  void onRemoveBCFromSelection();
  void onAssignBCToSelectionAllLayers(int bcId, int minLayer, int maxLayer); // NEW
  void onRemoveBCFromSelectionAllLayers(int minLayer, int maxLayer); // NEW
  // NEW: Update visualization when current stress changes
  void onCurrentStressChanged();
  // NEW: Visibility control
  void setMaterialVisible(int materialId, bool visible);
  /// Replace the whole visibility map from the legend (new project, load, material add/remove) and reapply the mask.
  void setMaterialVisibilityStates(const QMap<int, bool>& states);
  void setBoundaryConditionVisible(int bcId, bool visible);
  void setBoundaryConditionVisibilityStates(const QMap<int, bool>& states); // replaces the cached map
  void setWellVisible(int wellId, bool visible) const;
  void setWellTypeVisible(const QString& wellType, bool visible) const; // "Pumping", "Monitoring", "Both"
  void updatePropertyVisualization();

private:
  QVTKOpenGLNativeWidget* vtkWidget_{};
  vtkSmartPointer<vtkGenericOpenGLRenderWindow> glWindow_;
  vtkSmartPointer<vtkRenderer> renderer_;

  vtkSmartPointer<vtkUnstructuredGrid> grid_;
  vtkSmartPointer<vtkActor> volumeOutlineActor_;
  GridRenderer display_;  // clip chain, surface filter and the two grid actors
  std::unique_ptr<PickingService> picking_;
  std::unique_ptr<WellVisualizer> wellVisualizer_;
  std::unique_ptr<PointerTool> pointer_;  // picking mode, polygon target and press rules
  WorldAxes axes_; // corner marker and model axes
  QLabel* emptyHint_ = nullptr; // centered message until a grid exists

  Model::ModelSettings modelSettings_{};

  bool cellBoundariesVisible_{false};

  //std::vector<Model::MaterialDefinition>* materialDefs_;
  static const std::vector<Model::MaterialDefinition>& getMaterials() {
    return Module::ProjectManager::instance().materialData().getAllMaterials();
  }

  std::map<int, QColor> materialColors_;

  int nx_{0}, ny_{0}, nz_{0};
  double bounds_[6]{0, 0, 0, 0, 0, 0};


  // BC colors
  std::map<int, QColor> bcColors_;

  void installInteractorStyle();
  bool eventFilter(QObject* watched, QEvent* event) override;
  double viewportFramingScale_{1.0};
  void ensureHeadArray() const;
  /// Material ids, CellVisibility (from the legend's hidden set), actors and colours follow the project. The one
  /// place that runs after assignments change and after the grid is rebuilt or replaced.
  void ensureMaterialArrays();
  void ensurePropertyArrays() const;
  void updatePropertyArraysFromGridData();
  void refreshMaterialIndexArray() const;
  void updateMaterialColors();
  /// Re-applies whichever colouring is active (material or the current property). Material-array refreshes switch the
  /// mappers to MaterialIndex, so each one ends here.
  void restoreColoring();
  void applyMaterialLUTColors() const;
  void applyBCOverlayColors();

  void updateBCColors();
  // updateWellsVisualization() MOVED TO PUBLIC

  void setMaterialColoring() const;


  // VTK callbacks
  void onLeftButtonPress(vtkObject* caller, unsigned long eventId, void* callData);
  void onLeftButtonDoubleClick(vtkObject* caller, unsigned long eventId, void* callData); // ✅ NEW
  void onMouseMove(vtkObject* caller, unsigned long eventId, void* callData);
  void onEndInteraction(vtkObject* caller, unsigned long eventId, void* callData); // emits signalViewRotated
  void onRightButtonPress(vtkObject* caller, unsigned long eventId, void* callData); // NEW

  // Polygon selection helpers
  void finishPolygonSelection(); // NEW
  void drawPolygonFeedback(); // NEW
  void clearPolygonFeedback(); // NEW

  bool hoverEnabled_ = true;

  // NEW: Track current view direction for layer filtering
  ViewDirection currentViewDirection_{ViewDirection::Top};
  int visibleMinLayer_{1};
  int visibleMaxLayer_{1};

  // NEW: Polygon selection members

  // Node selection visualization
  SelectionController picks_; // picked nodes, cells and the polygon being drawn
  Overlays overlays_;  // picked cells and nodes, BC nodes, polygon outline

  void updateCellOverlay();
  GridLayers::Dims layerDims() const; // grid size from the project
  void syncMaterialIdsFromProject() const; // MaterialId array from the project's cell assignments
  void updateNodeSelectionOverlay(); // ADD: Method to visualize selected nodes

  // Pointer events: what the tool picked from the scene, and the redraw and signals for the result
  PointerTool::Scene pickScene() const;
  void applyPointerResult(const PointerTool::Result& result);

  // Simple flag for polygon target

  // Polygon mode tracking
  enum class PolygonTargetMode {
    None,
    Nodes,
    Cells
  };

  PolygonTargetMode polygonTargetMode_{PolygonTargetMode::None}; // NEW
  std::vector<vtkIdType> filterBoundaryNodes(const std::unordered_set<vtkIdType>& nodes) const;
  // Nodes on the surface of the whole model, whatever layers or materials are shown. Cached until the grid is rebuilt.
  const std::unordered_set<vtkIdType>& modelSurfaceNodes() const;
  mutable std::unordered_set<vtkIdType> modelSurfaceNodes_;
  mutable bool modelSurfaceNodesValid_{false};

  // BC node visualization
  std::map<int, bool> bcVisibility_; // tracks which BCs are visible
  void updateBCNodeOverlay(); // NEW: Visualize BC-assigned nodes
  /** Ends a BC assign or remove: clears the node picks and redraws the node and BC overlays. */
  void finishBCEdit();
  /** Picked nodes propagated across layers; empty (and the picks cleared when no stress) if there is nothing to edit. */
  std::unordered_set<long long> pickedNodesAllLayers(const char* noStressMessage);
  //ADD: Track material visibility state
  std::unordered_map<int, bool> materialVisibility_;
  bool isRebuildingActors_{false};
  bool rebuildScheduled_{false}; // ✅ ADD THIS
  //ADD: Rebuild actors with visibility filtering
  void rebuildActorsWithVisibilityFilter();
  // ✅ PERFORMANCE: Cache well names to avoid QString allocation on every mouse move

};
