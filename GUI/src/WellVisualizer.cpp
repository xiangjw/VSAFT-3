#include "WellVisualizer.h"
#include "WellDefinition.h"
#include <vtkCylinderSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkTransform.h>
#include <algorithm>
#include "stress.h"

WellVisualizer::WellVisualizer() = default;

WellVisualizer::~WellVisualizer() = default;

QColor WellVisualizer::getWellColor(WellType wellType) {
    switch (wellType) {
        case WellType::NotAssigned:
            return QColor(128, 128, 128);  // Gray
        case WellType::Pumping:
            return QColor(220, 50, 50);    // Red
        case WellType::Monitoring:
            return QColor(50, 100, 220);   // Blue
        case WellType::Both:
            return QColor(50, 200, 50);    // Green
        default:
            return QColor(128, 128, 128);  // Gray fallback
    }
}

WellType WellVisualizer::determineWellType(const Model::WellDefinition& well,
                                           const Model::WellStressAssignment* assignment) {
    // If no assignment exists for this stress, well is not assigned
    if (!assignment) {
        return WellType::NotAssigned;
    }
    
    // Check both pumping and monitoring flags from the stress assignment
    bool hasPumping = assignment->isPumping;
    bool hasMonitoring = assignment->isMonitoring;
    
    if (hasPumping && hasMonitoring) {
        return WellType::Both;
    } else if (hasPumping) {
        return WellType::Pumping;
    } else if (hasMonitoring) {
        return WellType::Monitoring;
    } else {
        return WellType::NotAssigned;
    }
}

void WellVisualizer::calculateDimensions(const double gridBounds[6],
                                        double& radius, double& length) {
    // Calculate grid extents
    double dx = gridBounds[1] - gridBounds[0];
    double dy = gridBounds[3] - gridBounds[2];
    double dz = gridBounds[5] - gridBounds[4];
    
    // Calculate space (average cell size)
    double space = std::min({dx, dy, dz}) / 10.0;  // Rough estimate
    
    // Match old VSAFT3: radius = space * 0.12, length = radius / 0.618
    radius = space * 0.12;
    length = radius / 0.618;
    
    // Ensure minimum visibility
    radius = std::max(radius, 0.5);
    length = std::max(length, 1.0);
}

WellVisualizer::WellActor WellVisualizer::createWellActor(
    const Model::WellDefinition& well,
    const Model::WellStressAssignment* assignment,
    const double gridBounds[6]) {
    
    WellActor wellActor;
    wellActor.wellType = determineWellType(well, assignment);
    
    // Calculate dimensions
    double radius, length;
    calculateDimensions(gridBounds, radius, length);
    
    // Create cylinder
    wellActor.cylinder = vtkSmartPointer<vtkCylinderSource>::New();
    wellActor.cylinder->SetRadius(radius);
    wellActor.cylinder->SetHeight(length);
    wellActor.cylinder->SetResolution(20);  // Smooth cylinder
    
    // Create mapper
    wellActor.mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    wellActor.mapper->SetInputConnection(wellActor.cylinder->GetOutputPort());
    
    // Create actor
    wellActor.actor = vtkSmartPointer<vtkActor>::New();
    wellActor.actor->SetMapper(wellActor.mapper);
    
    // Set color based on well type
    QColor color = getWellColor(wellActor.wellType);
    wellActor.actor->GetProperty()->SetColor(
        color.redF(), color.greenF(), color.blueF());
    wellActor.actor->GetProperty()->SetOpacity(0.7);
    
    // Position the cylinder
    // Match old VSAFT3: cylinder center at (x, y, z + length/2 + radius)
    auto transform = vtkSmartPointer<vtkTransform>::New();
    
    // Rotate 90 degrees around X axis to align cylinder with Z
    transform->RotateX(90.0);
    
    // Translate to well position
    // Old code: QVector3D(x, y, length * 0.5 + z + radius)
    double centerZ = well.bottomZ + length * 0.5 + radius;
    transform->Translate(well.x, well.y, centerZ);
    
    wellActor.actor->SetUserTransform(transform);
    
    return wellActor;
}

void WellVisualizer::updateWells(
    const std::vector<Model::WellDefinition>& wells,
    const std::map<int, Model::WellStressAssignment>& wellAssignments,
    vtkRenderer* renderer,
    const double gridBounds[6]) {
    
    // Clear existing wells
    clearWells(renderer);
    
    // Reset counts
    notAssignedCount_ = 0;
    pumpingCount_ = 0;
    monitoringCount_ = 0;
    bothCount_ = 0;
    
    // Create new well actors
    for (const auto& well : wells) {
        // Find assignment for this well in current stress
        const Model::WellStressAssignment* assignment = nullptr;
        auto it = wellAssignments.find(well.id);
        if (it != wellAssignments.end()) {
            assignment = &it->second;
        }
        
        WellActor wellActor = createWellActor(well, assignment, gridBounds);
        renderer->AddActor(wellActor.actor);
        wellActors_[well.id] = wellActor;
        
        // Update counts
        switch (wellActor.wellType) {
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
    }
}

void WellVisualizer::clearWells(vtkRenderer* renderer) {
    for (auto& [id, wellActor] : wellActors_) {
        renderer->RemoveActor(wellActor.actor);
    }
    wellActors_.clear();
    notAssignedCount_ = 0;
    pumpingCount_ = 0;
    monitoringCount_ = 0;
    bothCount_ = 0;
}

void WellVisualizer::setVisibility(bool visible) {
    for (auto& [id, wellActor] : wellActors_) {
        wellActor.actor->SetVisibility(visible);
    }
}