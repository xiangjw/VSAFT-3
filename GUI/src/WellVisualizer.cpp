#include "WellVisualizer.h"
#include "WellDefinition.h"
#include "Stress.h"

#include <vtkRenderer.h>
#include <vtkActor.h>
#include <vtkCylinderSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkTransform.h>

WellVisualizer::WellVisualizer() = default;

WellVisualizer::~WellVisualizer() = default;

void WellVisualizer::updateWells(const std::vector<Model::WellDefinition>& wells,
                                 const std::map<int, Model::WellStressAssignment>& wellAssignments,
                                 vtkRenderer* renderer,
                                 const double gridBounds[6]) {
  // Reset counts
  notAssignedCount_ = 0;
  pumpingCount_ = 0;
  monitoringCount_ = 0;
  bothCount_ = 0;

  wellNames_.clear();
  for (const auto& well : wells) wellNames_[well.id()] = QString::fromStdString(well.name());

  // Remove old actors
  clearWells(renderer);

  // Create actor for each well
  for (const auto& well : wells) {
    // ✅ Check if well is in current stress assignments
    auto it = wellAssignments.find(well.id());
    const Model::WellStressAssignment* assignment =
        it != wellAssignments.end() ? &it->second : nullptr;

    // Determine type and create actor
    WellType type = determineWellType(assignment);
    WellActor wellActor = createWellActor(
        well.x(), well.y(), well.z(), type, gridBounds);

    wellActors_[well.id()] = wellActor;
    renderer->AddActor(wellActor.actor);

    // Update counts
    switch (type) {
      case WellType::NotAssigned:
        notAssignedCount_++;
        break;
      case WellType::Pumping:
        pumpingCount_++;
        break;
      case WellType::Monitoring:
        monitoringCount_++;
        break;
      case WellType::Both:
        bothCount_++;
        break;
    }

    // ✅ Apply visibility state
    bool isVisible = true;
    auto visIt = wellVisibility_.find(well.id());
    if (visIt != wellVisibility_.end()) {
      isVisible = visIt->second;
    }
    wellActor.actor->SetVisibility(isVisible ? 1 : 0);
  }
}

void WellVisualizer::clearWells(vtkRenderer* renderer) {
  if (!renderer)
    return;

  // Remove all actors from renderer
  for (auto& [wellId, wellActor] : wellActors_) {
    renderer->RemoveActor(wellActor.actor);
  }

  wellActors_.clear();

  // Reset counts
  notAssignedCount_ = 0;
  pumpingCount_ = 0;
  monitoringCount_ = 0;
  bothCount_ = 0;
}

WellVisualizer::WellActor WellVisualizer::createWellActor(const double x, const double y, const double bottomZ,
                                                          const WellType wellType,
                                                          const double gridBounds[6]) {
  WellActor wellActor;

  // Calculate cylinder dimensions based on grid size
  double radius, length;
  calculateDimensions(gridBounds, radius, length);

  // Create cylinder
  wellActor.cylinder = vtkSmartPointer<vtkCylinderSource>::New();
  wellActor.cylinder->SetRadius(radius);
  wellActor.cylinder->SetHeight(length);
  wellActor.cylinder->SetResolution(20);
  wellActor.cylinder->Update();
  // Create mapper
  wellActor.mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
  wellActor.mapper->SetInputConnection(wellActor.cylinder->GetOutputPort());
  wellActor.cylinder->Update();
  // Create actor
  wellActor.actor = vtkSmartPointer<vtkActor>::New();
  wellActor.actor->SetMapper(wellActor.mapper);

  // Get color for well type
  QColor color = getWellColor(wellType);
  wellActor.actor->GetProperty()->SetColor(color.redF(), color.greenF(), color.blueF());
  wellActor.actor->GetProperty()->SetOpacity(0.8);

  // ✅ Position cylinder with bottom at bottomZ
  // Cylinder center should be at bottomZ + length/2
  auto transform = vtkSmartPointer<vtkTransform>::New();
  transform->Translate(x, y, bottomZ + length / 2.0); // ✅ Correct - bottom at bottomZ
  transform->RotateX(90.0); // Rotate to align with Z-axis
  wellActor.actor->SetUserTransform(transform);

  return wellActor;
}

void WellVisualizer::calculateDimensions(const double gridBounds[6],
                                         double& radius, double& length) {
  // Calculate grid dimensions
  double dx = gridBounds[1] - gridBounds[0];
  double dy = gridBounds[3] - gridBounds[2];
  // double dz = gridBounds[5] - gridBounds[4];  // ❌ No longer needed

  // Radius: 1.5% of horizontal dimension
  double horizontalSize = std::min(dx, dy);
  radius = horizontalSize * 0.015;

  // ✅ NEW: Length is 2× radius (proportional cylinder)
  length = 2.0 * radius;
}

WellType WellVisualizer::determineWellType(const Model::WellStressAssignment* assignment) {
  if (!assignment) {
    return WellType::NotAssigned; // Well not in stress
  }

  // ✅ CRITICAL: Check if active BEFORE checking pumping/monitoring
  if (!assignment->isActive()) {
    return WellType::NotAssigned; // Inactive = gray (same as not assigned)
  }

  // ✅ Active assignment - determine type based on flags
  bool hasPumping = assignment->hasPumping();
  bool hasMonitoring = assignment->isMonitoring();

  if (hasPumping && hasMonitoring) {
    return WellType::Both;
  }
  if (hasPumping) {
    return WellType::Pumping;
  }
  if (hasMonitoring) {
    return WellType::Monitoring;
  }

  // ✅ Edge case: Active but no pumping/monitoring data
  return WellType::NotAssigned; // Treat as unassigned
}

QColor WellVisualizer::getWellColor(const WellType wellType) {
  switch (wellType) {
    case WellType::Pumping:
      return {255, 0, 0}; // Red
    case WellType::Monitoring:
      return {0, 0, 255}; // Blue
    case WellType::Both:
      return {255, 128, 0}; // Orange
    case WellType::NotAssigned:
    default:
      return {128, 128, 128}; // Gray
  }
}

void WellVisualizer::setVisibility(const bool visible) {
  for (auto& [wellId, wellActor] : wellActors_) {
    wellActor.actor->SetVisibility(visible);
  }
}

void WellVisualizer::setWellVisible(const int wellId, const bool visible) {
  wellVisibility_[wellId] = visible;

  auto it = wellActors_.find(wellId);
  if (it != wellActors_.end() && it->second.actor) {
    it->second.actor->SetVisibility(visible);
  }
}

// NEW: Find well ID from picked actor
int WellVisualizer::getWellIdFromActor(vtkActor* actor) const {
  if (!actor)
    return -1;

  for (const auto& [wellId, wellActor] : wellActors_) {
    if (wellActor.actor == actor) {
      return wellId;
    }
  }

  return -1; // Not found
}

QString WellVisualizer::wellName(const int wellId) const {
  const auto it = wellNames_.find(wellId);
  return it != wellNames_.end() ? it->second : QString();
}

void WellVisualizer::setWellTypeVisible(const QString& wellType, const bool visible,
                                        const std::vector<Model::WellDefinition>& wells, const Model::Stress* stress) {
  for (const auto& well : wells) {
    const auto* assignment = stress ? stress->getWellAssignment(well.id()) : nullptr;
    const bool assigned = assignment && assignment->isActive();

    bool matches = false;
    if (wellType == "NotAssigned") {
      matches = !assigned;
    } else if (assigned) {
      if (wellType == "Pumping") matches = assignment->hasPumping() && !assignment->isMonitoring();
      else if (wellType == "Monitoring") matches = assignment->isMonitoring() && !assignment->hasPumping();
      else if (wellType == "Both") matches = assignment->hasPumping() && assignment->isMonitoring();
    }
    if (matches) setWellVisible(well.id(), visible);
  }
}
