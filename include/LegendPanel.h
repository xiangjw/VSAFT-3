
#pragma once
#include <QWidget>
#include <vector>
#include <QColor>
#include "Types.h"

class QTableWidget;

class LegendPanel : public QWidget {
    Q_OBJECT
public:
    explicit LegendPanel(QWidget* parent = nullptr);
    void setMaterials(const std::vector<MaterialDef>& defs);

signals:
    void signalBCColorChanged(BCType type, QColor color);
    void signalMaterialColorChanged(int materialId, QColor color);

private:
    QTableWidget* bcTable_{};
    QTableWidget* matTable_{};
    std::vector<MaterialDef> defs_;
    void rebuildBC();
    void rebuildMaterials();
};
