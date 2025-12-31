#pragma once
#include <QWidget>
#include <vector>
#include <QColor>
#include "Types.h"

namespace Model {
    struct BoundaryConditionDefinition;
}

class QTableWidget;

class LegendPanel : public QWidget {
    Q_OBJECT
public:
    explicit LegendPanel(QWidget* parent = nullptr);
    void setMaterials(const std::vector<MaterialDef>& defs);
    void setBoundaryConditions(const std::vector<Model::BoundaryConditionDefinition>& bcs);

signals:
    void signalBCColorChanged(int bcId, QColor color);
    void signalMaterialColorChanged(int materialId, QColor color);  // ADD THIS

private:
    QTableWidget* bcTable_{};
    QTableWidget* matTable_{};
    std::vector<MaterialDef> defs_;
    std::vector<Model::BoundaryConditionDefinition> bcs_;
    
    void rebuildBC();
    void rebuildMaterials();
};
