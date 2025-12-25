#pragma once
#include <QWidget>
#include <vector>
#include "Types.h"

class QTableWidget; class QPushButton; class QComboBox; class QSpinBox; class QLabel; class QCheckBox;

class MaterialsPanel : public QWidget {
    Q_OBJECT
public:
    explicit MaterialsPanel(std::vector<MaterialDef>* sharedMaterials, QWidget* parent = nullptr);

signals:
    void signalStartCellPicking();
    void signalAssignMaterial(int materialId);
    void signalClearCellSelection();
    void signalSelectCellLayers(Axis axis, bool fromMin, int layers);
    void signalMaterialsModified();  // Signal when shared materials are modified
    void signalToggleCellBoundaries(bool on);

public slots:
    void onCellPicked(long cellId, double x, double y, double z);
    void refreshTable();  // Public method to refresh table from shared materials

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

    std::vector<MaterialDef>* materials_;  // Pointer to shared materials from VTKView
    void rebuildMaterialsTable();
    void notifyMaterialsModified();
    int currentAssignMaterialId() const;
};
