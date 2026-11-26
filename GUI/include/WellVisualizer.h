#pragma once

#include <vtkSmartPointer.h>
#include <QColor>
#include <QString>
#include <map>
#include <vector>
#include <unordered_map>

class vtkRenderer;
class vtkActor;
class vtkCylinderSource;
class vtkPolyDataMapper;

namespace Model {
class WellDefinition;
class WellStressAssignment;
struct Stress;
}

/**
 * @brief Well visualization type based on assignment in current stress
 * 
 * Determined by presence in stress's wellAssignments map:
 * - NotAssigned: Well NOT in map (gray)
 * - Pumping: In map, has pumping rate, not monitoring (red)
 * - Monitoring: In map, monitoring only, no pumping (blue)
 * - Both: In map, has both pumping and monitoring (green)
 */
enum class WellType {
  NotAssigned = 0, // Gray - well NOT in current stress assignments
  Pumping = 1, // Red - hasPumping() && !isMonitoring()
  Monitoring = 2, // Blue - isMonitoring() && !hasPumping()
  Both = 3 // Green - hasPumping() && isMonitoring()
};

class WellVisualizer {
public:
  WellVisualizer();
  ~WellVisualizer();

  /**
   * @brief Update well visualizations based on current stress
   * @param wells All well definitions (physical locations)
   * @param wellAssignments Assignments for current stress (wellId -> assignment)
   *        Wells NOT in this map will be shown as NotAssigned (gray)
   * @param renderer VTK renderer
   * @param gridBounds Grid bounds [xmin, xmax, ymin, ymax, zmin, zmax]
   */
  void updateWells(const std::vector<Model::WellDefinition>& wells,
                   const std::map<int, Model::WellStressAssignment>& wellAssignments,
                   vtkRenderer* renderer,
                   const double gridBounds[6]);

  void clearWells(vtkRenderer* renderer);
  static QColor getWellColor(WellType wellType);
  void setVisibility(bool visible);

  // Well counts by type in current stress
  int getNotAssignedCount() const { return notAssignedCount_; }
  int getPumpingCount() const { return pumpingCount_; }
  int getMonitoringCount() const { return monitoringCount_; }
  int getBothCount() const { return bothCount_; }

  // Control individual well visibility
  void setWellVisible(int wellId, bool visible);

  /** Shows or hides every well of a type ("NotAssigned", "Pumping", "Monitoring", "Both") in `stress` (may be null). */
  void setWellTypeVisible(const QString& wellType, bool visible, const std::vector<Model::WellDefinition>& wells,
                          const Model::Stress* stress);

  /** Name of a well as of the last `updateWells`; empty if unknown. */
  QString wellName(int wellId) const;

  // NEW: Get well ID from picked actor (for hover detection)
  int getWellIdFromActor(vtkActor* actor) const;

private:
  struct WellActor {
    vtkSmartPointer<vtkActor> actor;
    vtkSmartPointer<vtkCylinderSource> cylinder;
    vtkSmartPointer<vtkPolyDataMapper> mapper;
    WellType wellType{WellType::NotAssigned};
  };

  std::map<int, WellActor> wellActors_;
  std::unordered_map<int, bool> wellVisibility_;
  std::unordered_map<int, QString> wellNames_;
  int notAssignedCount_{0};
  int pumpingCount_{0};
  int monitoringCount_{0};
  int bothCount_{0};

  static WellActor createWellActor(double x, double y, double z,
                                   WellType wellType,
                                   const double gridBounds[6]);

  static void calculateDimensions(const double gridBounds[6],
                                  double& radius, double& length);

  /**
   * @brief Determine well type from stress assignment
   * @param assignment Pointer to assignment (nullptr = NotAssigned)
   * @return WellType based on assignment presence and flags
   */
  static WellType determineWellType(const Model::WellStressAssignment* assignment);
};