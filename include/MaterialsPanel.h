
#pragma once
#include <QWidget>
#include <vector>
#include "Types.h"

class QTableWidget; class QPushButton; class QComboBox; class QSpinBox; class QLabel; class QCheckBox;

class MaterialsPanel : public QWidget {
    Q_OBJECT
public:
    explicit MaterialsPanel(QWidget* parent = nullptr);

signals:
    void signalStartCellPicking();
    void signalAssignMaterial(int materialId);
    void signalClearCellSelection();
    void signalSelectCellLayers(Axis axis, bool fromMin, int layers);
    void signalMaterialLibraryChanged(const std::vector<MaterialDef>& defs);
    void signalMaterialColorChanged(int materialId, const QColor& color);
    void signalToggleCellBoundaries(bool on);

 public slots:
    void onCellPicked(long cellId, double x, double y, double z);

private:
    QTableWidget* materialsTable_{};
    QPushButton* addMatBtn_{};
    QPushButton* removeMatBtn_{};
    QPushButton* pickCellsBtn_{};
    QPushButton* clearSelectionBtn_{};
    QLabel* selectionCountLabel_{};
    QComboBox* assignCombo_{};
    QPushButton* assignBtn_{};
    QCheckBox* boundariesToggle_{}; 
    QComboBox* axisCombo_{};
    QComboBox* sideCombo_{};
    QSpinBox* layersSpin_{};
    QPushButton* selectLayersBtn_{};

    std::vector<MaterialDef> materials_;
    void rebuildMaterialsTable();
    void emitLibraryChanged();
    int currentAssignMaterialId() const;
};
