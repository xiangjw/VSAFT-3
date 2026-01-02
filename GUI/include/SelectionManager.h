#pragma once
#include <unordered_set>
#include <vector>
#include <algorithm>
#include <QColor>
#include <vtkSmartPointer.h>
#include "Types.h"
#include "MaterialDefinition.h"

class vtkUnstructuredGrid; class vtkPolyData; class vtkActor; class vtkRenderer; class vtkIdTypeArray;

struct FacePick { long volCellId; long surfCellId; };

class SelectionManager {
public:
    void Init(vtkUnstructuredGrid* grid, vtkActor* surfaceActor, int nx, int ny, int nz);

    long MapSurfaceCellToVolumeCell(long surfaceCellId) const;
    long MapSurfacePointToVolumePoint(long surfacePointId) const;

    // Faces & Nodes
    void AddPickedFace(long volCellId, long surfaceCellId);
    void ClearPickedFaces();
    void RemovePickedFace(long volCellId, long surfCellId);
    void AddPickedNode(long pointId);
    void ClearPickedNodes();
    void RemovePickedNode(long pointId);

    // Cells
    void AddPickedCell(long cellId);
    void ClearCellSelection();
    void RemovePickedCell(long cellId);

    // Overlays
    void UpdateFaceOverlay(vtkRenderer* renderer);
    void UpdateNodeOverlay(vtkRenderer* renderer);
    void UpdateCellOverlay(vtkRenderer* renderer, vtkUnstructuredGrid* grid);


    // Layer selection
    void SelectCellLayers(Axis axis, bool fromMin, int layers);

    // Materials application
    void ApplyMaterialToPickedCells(vtkUnstructuredGrid* grid, int materialId);
    void ApplyMaterialPropertiesToCells(vtkUnstructuredGrid* grid, int materialId,
                                        const std::vector<Model::MaterialDefinition>& defs);
    void ApplyMaterialPropertiesToCell(vtkUnstructuredGrid* grid, long cellId, int materialId,
                                       const std::vector<Model::MaterialDefinition>& defs);
    void ApplyMaterialToCell(vtkUnstructuredGrid* grid, long cellId, int materialId);
    // Colors
    void SetFaceOverlayColor(const QColor& c);
    void SetNodeOverlayColor(const QColor& wellColor, const QColor& headColor);

    bool IsNodeSelected(long nodeId) const;
    bool IsCellSelected(long cellId) const;

    const std::unordered_set<long>& GetPickedCells() const;
private:
    vtkSmartPointer<vtkUnstructuredGrid> grid_;
    vtkSmartPointer<vtkActor> surfaceActor_;
    vtkSmartPointer<vtkPolyData> surfaceData_;

    std::vector<FacePick> pickedFaces_;
    std::unordered_set<long> pickedNodes_;
    std::unordered_set<long> pickedCells_;

    vtkSmartPointer<vtkActor> faceOverlayActor_;
    vtkSmartPointer<vtkActor> nodeOverlayActor_;
    vtkSmartPointer<vtkActor> cellOverlayActor_;

    double bounds_[6]{0,0,0,0,0,0};
    int nx_{0}, ny_{0}, nz_{0};

    double faceColor_[3]{1.0, 0.3, 0.3};
    double nodeWellColor_[3]{0.2, 1.0, 0.2};
    double nodeHeadColor_[3]{0.3, 0.6, 1.0};
    std::unordered_set<long> selectedNodes_;
    void computeBounds();
    static vtkSmartPointer<vtkIdTypeArray> ToIdArray(const std::unordered_set<long>& ids);
};
