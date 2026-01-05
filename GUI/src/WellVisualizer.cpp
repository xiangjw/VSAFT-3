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
    
    // Remove old actors
    clearWells(renderer);
    
    // Create actor for each well
    for (const auto& well : wells) {
        // ✅ Check if well is in current stress assignments
        auto it = wellAssignments.find(well.id());
        const Model::WellStressAssignment* assignment = 
            (it != wellAssignments.end()) ? &it->second : nullptr;
        
        // Determine type and create actor
        WellType type = determineWellType(assignment);
        WellActor wellActor = createWellActor(
            well.x(), well.y(), well.z(), type, gridBounds);
        
        wellActors_[well.id()] = wellActor;
        renderer->AddActor(wellActor.actor);
        
        // Update counts
        switch (type) {
            case WellType::NotAssigned: notAssignedCount_++; break;
            case WellType::Pumping: pumpingCount_++; break;
            case WellType::Monitoring: monitoringCount_++; break;
            case WellType::Both: bothCount_++; break;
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
    if (!renderer) return;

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

WellVisualizer::WellActor WellVisualizer::createWellActor(double x, double y, double bottomZ,
                                                          WellType wellType,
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

    // Create mapper
    wellActor.mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    wellActor.mapper->SetInputConnection(wellActor.cylinder->GetOutputPort());

    // Create actor
    wellActor.actor = vtkSmartPointer<vtkActor>::New();
    wellActor.actor->SetMapper(wellActor.mapper);

    // Get color for well type
    QColor color = getWellColor(wellType);
    wellActor.actor->GetProperty()->SetColor(
        color.redF(), color.greenF(), color.blueF()
    );
    wellActor.actor->GetProperty()->SetOpacity(0.8);

    // Position the cylinder
    // VTK cylinder is along Y-axis by default, we need it vertical (Z-axis)
    auto transform = vtkSmartPointer<vtkTransform>::New();
    transform->Translate(x, y, bottomZ + length / 2.0);  // Center of cylinder
    transform->RotateX(90.0);  // Rotate to align with Z-axis
    wellActor.actor->SetUserTransform(transform);

    return wellActor;
}

void WellVisualizer::calculateDimensions(const double gridBounds[6],
                                        double& radius, double& length) {
    // Calculate grid dimensions
    double dx = gridBounds[1] - gridBounds[0];
    double dy = gridBounds[3] - gridBounds[2];
    double dz = gridBounds[5] - gridBounds[4];

    // Radius: 1-2% of horizontal dimension
    double horizontalSize = std::min(dx, dy);
    radius = horizontalSize * 0.015;

    // Length: full vertical extent
    length = dz;
}

WellType WellVisualizer::determineWellType(const Model::WellStressAssignment* assignment) {
    // ✅ If not in stress assignments map = NotAssigned
    if (!assignment) {
        return WellType::NotAssigned;
    }
    
    bool hasPump = assignment->hasPumping();
    bool hasMonitor = assignment->isMonitoring();
    
    // ✅ Both pumping and monitoring
    if (hasPump && hasMonitor) {
        return WellType::Both;
    }
    
    // ✅ Pumping only
    if (hasPump) {
        return WellType::Pumping;
    }
    
    // ✅ Monitoring only
    if (hasMonitor) {
        return WellType::Monitoring;
    }
    
    // Should not happen if validation is correct
    return WellType::NotAssigned;
}

QColor WellVisualizer::getWellColor(WellType wellType) {
    switch (wellType) {
        case WellType::Pumping:
            return QColor(255, 0, 0);      // Red
        case WellType::Monitoring:
            return QColor(0, 0, 255);      // Blue
        case WellType::Both:
            return QColor(255, 128, 0);    // Orange
        case WellType::NotAssigned:
        default:
            return QColor(128, 128, 128);  // Gray
    }
}

void WellVisualizer::setVisibility(bool visible) {
    for (auto& [wellId, wellActor] : wellActors_) {
        wellActor.actor->SetVisibility(visible);
    }
}

void WellVisualizer::setWellVisible(int wellId, bool visible) {
    wellVisibility_[wellId] = visible;
    
    // Find and update the actor for this well
    auto it = wellActors_.find(wellId);
    if (it != wellActors_.end()) {
        it->second.actor->SetVisibility(visible ? 1 : 0);
    }
}