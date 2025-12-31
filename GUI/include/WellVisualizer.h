#pragma once

#include <vtkSmartPointer.h>
#include <QColor>
#include <map>
#include <vector>

class vtkRenderer;
class vtkActor;
class vtkCylinderSource;
class vtkPolyDataMapper;

namespace Model {
    struct WellDefinition;
    struct WellStressAssignment;
}

/**
 * @brief Well type enumeration matching old VSAFT3
 */
enum class WellType {
    NotAssigned = 0,  // Gray - well exists but not assigned in this stress
    Pumping = 1,      // Red - pumping only
    Monitoring = 2,   // Blue - monitoring/observation only
    Both = 3          // Green - both pumping and monitoring
};

/**
 * @brief Manages visualization of wells as cylinders in VTK scene
 * 
 * Well types and colors (matching old VSAFT3):
 * - Not Assigned: Gray cylinders (well exists but not used in current stress)
 * - Pumping: Red cylinders
 * - Monitoring: Blue cylinders
 * - Both (Pumping & Monitoring): Green cylinders
 */
class WellVisualizer {
public:
    WellVisualizer();
    ~WellVisualizer();

    /**
     * @brief Add or update wells in the 3D scene
     * @param wells Vector of well definitions
     * @param wellAssignments Well assignments for current stress (wellId -> assignment)
     * @param renderer VTK renderer to add actors to
     * @param gridBounds Grid bounds [xmin, xmax, ymin, ymax, zmin, zmax]
     */
    void updateWells(const std::vector<Model::WellDefinition>& wells,
                     const std::map<int, Model::WellStressAssignment>& wellAssignments,
                     vtkRenderer* renderer,
                     const double gridBounds[6]);

    /**
     * @brief Remove all well visualizations from scene
     * @param renderer VTK renderer to remove actors from
     */
    void clearWells(vtkRenderer* renderer);

    /**
     * @brief Get color for a well type
     * @param wellType Type of well (0-3)
     * @return QColor for the well type
     */
    static QColor getWellColor(WellType wellType);

    /**
     * @brief Set visibility of all wells
     */
    void setVisibility(bool visible);

    /**
     * @brief Get well count by type
     */
    int getNotAssignedCount() const { return notAssignedCount_; }
    int getPumpingCount() const { return pumpingCount_; }
    int getMonitoringCount() const { return monitoringCount_; }
    int getBothCount() const { return bothCount_; }

private:
    struct WellActor {
        vtkSmartPointer<vtkActor> actor;
        vtkSmartPointer<vtkCylinderSource> cylinder;
        vtkSmartPointer<vtkPolyDataMapper> mapper;
        WellType wellType{WellType::NotAssigned};
    };

    std::map<int, WellActor> wellActors_;  // wellId -> actor
    
    // Well counts by type
    int notAssignedCount_{0};
    int pumpingCount_{0};
    int monitoringCount_{0};
    int bothCount_{0};

    /**
     * @brief Create a cylinder actor for a well
     * @param well Well definition
     * @param assignment Well assignment in current stress (or nullptr if not assigned)
     * @param gridBounds Grid bounds for scaling
     * @return WellActor structure
     */
    WellActor createWellActor(const Model::WellDefinition& well,
                               const Model::WellStressAssignment* assignment,
                               const double gridBounds[6]);

    /**
     * @brief Calculate appropriate cylinder dimensions
     */
    void calculateDimensions(const double gridBounds[6],
                            double& radius, double& length);
    
    /**
     * @brief Determine well type from well definition and stress assignment
     * @param well Well definition
     * @param assignment Well assignment in current stress (or nullptr if not assigned)
     * @return WellType based on assignment flags
     */
    WellType determineWellType(const Model::WellDefinition& well,
                               const Model::WellStressAssignment* assignment);
};