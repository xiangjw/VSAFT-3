#pragma once

#include <QWidget>
#include <vector>
#include <unordered_map>
#include "Types.h"

class QTableWidget;
class QTableWidgetItem;
class QPushButton;
class QLabel;
class QGroupBox;
class QComboBox;

/**
 * @brief Enhanced Materials panel with properties display
 * Shows materials list with usage statistics and allows property viewing
 */
class MaterialsPanel : public QWidget {
    Q_OBJECT

public:
    explicit MaterialsPanel(std::vector<MaterialDef>* materials, QWidget* parent = nullptr);
    ~MaterialsPanel() override = default;

    void updateMaterialsList();
    void updateMaterialUsage(const std::unordered_map<long, int>& cellMaterialMap);

signals:
    void signalMaterialsModified();
    void signalMaterialSelected(int materialId);
    void signalAssignMaterialToSelection(int materialId);

private slots:
    void onAddMaterial();
    void onRemoveMaterial();
    void onAssignToSelection();
    void onMaterialSelectionChanged();
    void onMaterialItemChanged(QTableWidgetItem* item);
    void onMaterialCellClicked(int row, int col);

private:
    void setupUI();
    void updatePropertiesDisplay(int materialId);

    std::vector<MaterialDef>* materials_;
    
    // UI Components - Materials List
    QGroupBox* materialsGroup_{nullptr};
    QTableWidget* materialsTable_{nullptr};
    QPushButton* btnAdd_{nullptr};
    QPushButton* btnRemove_{nullptr};
    QPushButton* btnAssign_{nullptr};
    
    // UI Components - Properties Display
    QGroupBox* propertiesGroup_{nullptr};
    QTableWidget* propertiesTable_{nullptr};
    
    int selectedMaterialId_{-1};
};
