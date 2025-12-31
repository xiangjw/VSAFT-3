#pragma once

#include <QWidget>
#include "Types.h"
#include "BoundaryConditionData.h"
#include <vector>

class MaterialLegendPanel;
class BoundaryLegendPanel;
class WellLegendPanel;

/**
 * @brief Main legend panel container
 * Contains sub-panels for materials, boundary conditions, and wells
 */
class LegendPanel : public QWidget {
    Q_OBJECT

public:
    explicit LegendPanel(QWidget* parent = nullptr);
    ~LegendPanel() override = default;

    void setMaterials(const std::vector<MaterialDef>& materials);
    void setBoundaryConditions(const std::vector<Model::BoundaryConditionDefinition>& bcs);
    
    /**
     * @brief Update well counts based on current stress assignments
     * @param notUsed Wells defined but not assigned in current stress
     * @param pumpingOnly Wells used only for pumping
     * @param monitoringOnly Wells used only for monitoring  
     * @param both Wells used for both pumping and monitoring
     */
    void updateWellCounts(int notUsed, int pumpingOnly, int monitoringOnly, int both);

signals:
    void signalMaterialColorChanged(int materialId, QColor color);
    void signalMaterialVisibilityChanged(int materialId, bool visible);
    
    void signalBCColorChanged(int bcId, QColor color);
    void signalBCVisibilityChanged(int bcId, bool visible);
    
    void signalWellCategoryVisibilityChanged(int category, bool visible);

private:
    MaterialLegendPanel* materialLegend_{nullptr};
    BoundaryLegendPanel* bcLegend_{nullptr};
    WellLegendPanel* wellLegend_{nullptr};
};
