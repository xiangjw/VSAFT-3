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
    if (!renderer) return;

    // Clear existing wells
    clearWells(renderer);

    // Reset counts
    notAssignedCount_ = 0;
    pumpingCount_ = 0;
    monitoringCount_ = 0;
    bothCount_ = 0;

    // Create actor for each well
    for (const auto& well : wells) {
        // Find assignment for this well (may not exist)
        const Model::WellStressAssignment* assignment = nullptr;
        auto it = wellAssignments.find(well.id);
        if (it != wellAssignments.end()) {
            assignment = &(it->second);
        }

        // Determine well type based on assignment
        WellType wellType = determineWellType(assignment);

        // Create actor using well position and type
        WellActor wellActor = createWellActor(well.x, well.y, well.bottomZ,
                                              wellType, gridBounds);
        wellActor.wellType = wellType;

        // Add to renderer
        renderer->AddActor(wellActor.actor);

        // Store actor
        wellActors_[well.id] = wellActor;

        // Update counts
        switch (wellType) {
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
    // No assignment = not assigned in current stress
    if (!assignment || !assignment->isActive()) {
        return WellType::NotAssigned;
    }

    // Check flags to determine type
    bool isPumping = assignment->isPumping;
    bool isMonitoring = assignment->isMonitoring;

    if (isPumping && isMonitoring) {
        return WellType::Both;
    } else if (isPumping) {
        return WellType::Pumping;
    } else if (isMonitoring) {
        return WellType::Monitoring;
    } else {
        // Assignment exists but neither flag is set
        return WellType::NotAssigned;
    }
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