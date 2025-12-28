#pragma once
#include <QWidget>
#include <QColor>
#include <map>
#include <memory>
#include <vtkSmartPointer.h>
#include "Types.h"
#include "SelectionManager.h"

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

class VTKView : public QWidget {
    Q_OBJECT
public:
    explicit VTKView(std::vector<MaterialDef>* sharedMaterials, QWidget* parent = nullptr);
    void buildGrid(int nx, int ny, int nz, double dx, double dy, double dz);
    void resetCamera();
    void setView(ViewDirection direction);

signals:
    void signalFacePicked(long volumeCellId, long surfaceCellId);
    void signalNodePicked(long pointId);
    void signalFacePickedWithPos(long volumeCellId, long surfaceCellId, double x, double y, double z);
    void signalNodePickedWithPos(long pointId, double x, double y, double z);
    void signalCellPicked(long cellId, double x, double y, double z);
    void signalCellHovered(long cellId, double x, double y, double z);

public slots:
    // Modes
    void enableFacePicking();
    void enableNodePicking();
    void enableCellPicking();

    // Panels
    void onMaterialChanged(double Kx, double Ky, double Kz, double porosity);
    void onShowScalar(const QString& name);
    void onModelSettingsChanged(bool transient, double dt);
    void onSelectFaceGroup(FaceGroup group);

    // Materials
    void onMaterialsModified();
    void onAssignMaterialToSelection(int materialId);
    void onClearCellSelection();
    void onSelectCellLayers(Axis axis, bool fromMin, int layers);
    void onToggleCellBoundaries(bool on);

    // Clipping
    void onClipEnabled(Axis axis, bool enabled);
    void onClipPosition(Axis axis, double normalized01);
    void onClipFromMin(Axis axis, bool fromMin);

    // Boundary Conditions - UPDATED
    void onBCColorChanged(int bcId, const QColor& color);
    void onBoundaryConditionsModified();

public:
    /**
     * @brief Update the grid visualization after grid structure changes (e.g., refinement).
     *        This should refresh the VTK pipeline and redraw the grid.
     */
    void updateGrid();
    void setHoverEnabled(bool enabled) { hoverEnabled_ = enabled; }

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

    SelectionMode mode_{SelectionMode::None};
    ModelSettings modelSettings_{};

    bool cellBoundariesVisible_{false};

    std::vector<MaterialDef>* materialDefs_;  // Pointer to shared materials from MainWindow
    std::map<int, QColor> materialColors_;

    int nx_{0}, ny_{0}, nz_{0};
    double bounds_[6]{0,0,0,0,0,0};

    // clipping
    bool clipEnabled_[3] = {false,false,false};
    double clipNorm01_[3] = {0.5,0.5,0.5};
    bool clipFromMin_[3]  = {true,true,true};
    vtkSmartPointer<vtkPlane> planeX_, planeY_, planeZ_;
    vtkSmartPointer<vtkClipDataSet> clipX_, clipY_, clipZ_;
    vtkSmartPointer<vtkDataSetSurfaceFilter> surfFilter_;

    // BC colors - UPDATED: Store by BC ID instead of BCType enum
    std::map<int, QColor> bcColors_;  // bcId -> color

    void setupDefaultPipeline();
    void installInteractorStyle();
    void rebuildClipPipeline();
    void rebuildSurfaceAndVolumeActors();
    void ensureHeadArray();
    void ensureMaterialArrays();
    void refreshMaterialIndexArray();
    void updateMaterialColors();
    void applyMaterialLUTColors();
    void applyBCOverlayColors();
    void updateMaterialsLegend();
    void updateBCColors();  // NEW: Update BC colors from model

    void setMaterialColoring();
    void setHeadColoring();

    // VTK callback
    void onLeftButtonPress(vtkObject* caller, unsigned long eventId, void* callData);
    void onMouseMove(vtkObject* caller, unsigned long eventId, void* callData);
    bool hoverEnabled_ = true;
};
