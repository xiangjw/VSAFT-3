#pragma once

#include <QWidget>
#include <QColor>
#include <map>
#include <memory>
#include <vtkSmartPointer.h>
#include "ModelSettings.h"
#include "SelectionManager.h"
#include <vtkAxesActor.h>
#include "MaterialDefinition.h"
#include <vtkRenderedAreaPicker.h>
#include <vtkVector.h>  // ADD THIS - Defines vtkVector2i, vtkVector3d, etc.
#include <vtkScalarBarActor.h>
#include "ProjectManager.h"

namespace Model {
struct BoundaryConditionDefinition;
}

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

  // Well visualizer access
  WellVisualizer& getWellVisualizer() const { return *wellVisualizer_; }

  /**
   * @brief Update the grid visualization after grid structure changes (e.g., refinement).
   *        This should refresh the VTK pipeline and redraw the grid.
   */
  void updateGrid();

  /**
   * @brief Update wells visualization based on current stress assignments
   */
  void updateWellsVisualization(); // MOVED FROM PRIVATE TO PUBLIC

  void setHoverEnabled(const bool enabled) { hoverEnabled_ = enabled; }

  // NEW: Camera property access for save/load
  void getCameraProperties(QVector3D& position, QVector3D& focalPoint,
                           QVector3D& viewUp, double& distance) const;
  void setCameraProperties(const QVector3D& position, const QVector3D& focalPoint,
                           const QVector3D& viewUp, double distance) const;

  // Get current view direction
  ViewDirection getCurrentViewDirection() const { return currentViewDirection_; }

  // NEW: Polygon selection
  void enablePolygonSelection();

  // Add to VTKView class:

  enum class ViewMode {
    Material, // Color by material assignment
    Property // Color by hydraulic property value
  };

  void setViewMode(ViewMode mode, Model::HydroProperty property = Model::HydroProperty::Kx);
  void setPropertyToVisualize(Model::HydroProperty property);
  void setPropertyVisualizationRange(Model::HydroProperty property, double minVal, double maxVal, bool logScale);

  double getCurrentPropertyMin() const { return currentPropertyMin_; }

  double getCurrentPropertyMax() const { return currentPropertyMax_; }

  // Add getters for current view state
  ViewMode getCurrentViewMode() const { return currentViewMode_; }

  Model::HydroProperty getCurrentProperty() const { return currentProperty_; }

private:
  ViewMode currentViewMode_{ViewMode::Material};
  Model::HydroProperty currentProperty_{Model::HydroProperty::Kx};

  // Property visualization helpers
  void applyPropertyColoring(Model::HydroProperty property);
  void createPropertyLookupTable(double minValue, double maxValue, bool logScale = false);
  vtkSmartPointer<vtkScalarBarActor> propertyLegendActor_;

  // NEW: Track custom color scale settings
  bool hasCustomColorScale_{false};
  bool useLogScale_{false};
  double customMinValue_{0.0};
  double customMaxValue_{1.0};

signals:
  void signalCellPicked(long cellId, double x, double y, double z);
  void signalCellHovered(long cellId, double x, double y, double z);
  void signalNodePicked(vtkIdType nodeId, double x, double y, double z);
  void signalPickingModeChanged(const QString& modeDescription); // ✅ NEW: Status bar message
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
  void onSelectCellLayers(Axis axis, bool fromMin, int layers) const;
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
  void onAssignMaterialToSelection(int materialId);
  void onAssignMaterialToSelectionAllLayers(int materialId, int minLayer, int maxLayer); // NEW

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
  void setBoundaryConditionVisible(int bcId, bool visible);
  void setWellVisible(int wellId, bool visible) const;
  void setWellTypeVisible(const QString& wellType, bool visible) const; // "Pumping", "Monitoring", "Both"
  void updatePropertyVisualization();

private:
  QVTKOpenGLNativeWidget* vtkWidget_{};
  vtkSmartPointer<vtkGenericOpenGLRenderWindow> glWindow_;
  vtkSmartPointer<vtkRenderer> renderer_;

  vtkSmartPointer<vtkUnstructuredGrid> grid_;
  vtkSmartPointer<vtkActor> volumeOutlineActor_;
  vtkSmartPointer<vtkActor> surfaceActor_;
  vtkSmartPointer<vtkActor> volumeActor_;
  vtkSmartPointer<vtkCellPicker> cellPicker_;
  vtkSmartPointer<vtkPointPicker> pointPicker_;
  std::unique_ptr<SelectionManager> selection_;
  std::unique_ptr<WellVisualizer> wellVisualizer_;
  vtkSmartPointer<vtkAxesActor> worldAxes_; // Main coordinate system axes

  SelectionMode mode_{SelectionMode::None};
  Model::ModelSettings modelSettings_{};

  bool cellBoundariesVisible_{false};

  //std::vector<Model::MaterialDefinition>* materialDefs_;
  static const std::vector<Model::MaterialDefinition>& getMaterials() {
    return Module::ProjectManager::instance().materialData().getAllMaterials();
  }

  std::map<int, QColor> materialColors_;

  int nx_{0}, ny_{0}, nz_{0};
  double bounds_[6]{0, 0, 0, 0, 0, 0};

  // clipping
  bool clipEnabled_[3] = {false, false, false};
  double clipNorm01_[3] = {0.5, 0.5, 0.5};
  bool clipFromMin_[3] = {true, true, true};
  vtkSmartPointer<vtkPlane> planeX_, planeY_, planeZ_;
  vtkSmartPointer<vtkClipDataSet> clipX_, clipY_, clipZ_;
  vtkSmartPointer<vtkDataSetSurfaceFilter> surfFilter_;

  // BC colors
  std::map<int, QColor> bcColors_;
  // Store current property range for dialog
  double currentPropertyMin_{0.0};
  double currentPropertyMax_{1.0};

  void setupDefaultPipeline();
  void installInteractorStyle();
  void rebuildClipPipeline();
  void rebuildSurfaceAndVolumeActors();
  void ensureHeadArray() const;
  void ensureMaterialArrays() const;
  void ensurePropertyArrays() const;
  void updatePropertyArraysFromGridData();
  void refreshMaterialIndexArray() const;
  void updateMaterialColors() const;
  void applyMaterialLUTColors() const;
  void applyBCOverlayColors();

  void updateBCColors();
  // updateWellsVisualization() MOVED TO PUBLIC

  void setMaterialColoring() const;


  // VTK callbacks
  void onLeftButtonPress(vtkObject* caller, unsigned long eventId, void* callData);
  void onLeftButtonDoubleClick(vtkObject* caller, unsigned long eventId, void* callData); // ✅ NEW
  void onMouseMove(vtkObject* caller, unsigned long eventId, void* callData);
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
  vtkSmartPointer<vtkRenderedAreaPicker> areaPicker_;
  std::vector<vtkVector2i> polygonPoints_;
  vtkSmartPointer<vtkActor2D> polygonActor_;
  bool isDrawingPolygon_{false};

  // Node selection visualization
  vtkSmartPointer<vtkActor> nodeSelectionActor_;
  std::unordered_set<vtkIdType> selectedNodes_; // ADD: Track selected nodes

  void updateNodeSelectionOverlay(); // ADD: Method to visualize selected nodes

  // Helper methods
  void toggleNodeSelection(vtkIdType nodeId);
  void toggleCellSelection(long cellId) const;
  void addPolygonPoint(int x, int y);
  void removeLastPolygonPoint();
  void completePolygonSelection();
  bool isFirstPolygonPoint(int x, int y) const;

  // Simple flag for polygon target
  bool polygonSelectsNodes_{false}; // true=nodes, false=cells

  // Polygon mode tracking
  enum class PolygonTargetMode {
    None,
    Nodes,
    Cells
  };

  PolygonTargetMode polygonTargetMode_{PolygonTargetMode::None}; // NEW
  void selectNodesInPolygon(); // ADD
  void selectCellsInPolygon() const; // ADD
  bool isPointInPolygon(int x, int y) const; // ADD
  bool isNodeOnBoundary(vtkIdType nodeId) const;
  std::vector<vtkIdType> filterBoundaryNodes(const std::unordered_set<vtkIdType>& nodes) const;

  // BC node visualization
  vtkSmartPointer<vtkActor> bcNodeActor_; // Colored spheres for BC-assigned nodes
  std::map<int, bool> bcVisibility_; // tracks which BCs are visible
  void updateBCNodeOverlay(); // NEW: Visualize BC-assigned nodes
  //ADD: Track material visibility state
  std::unordered_map<int, bool> materialVisibility_;
  bool isRebuildingActors_{false};
  bool rebuildScheduled_{false}; // ✅ ADD THIS
  //ADD: Rebuild actors with visibility filtering
  void rebuildActorsWithVisibilityFilter();
  // ✅ PERFORMANCE: Cache well names to avoid QString allocation on every mouse move
  std::unordered_map<int, QString> wellNameCache_;

};