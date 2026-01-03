#pragma once

#include <QWidget>
#include <QGroupBox>
#include <vector>
#include <unordered_map>
#include "Types.h"
#include "MaterialDefinition.h"

class QTableWidget;
class QTableWidgetItem;
class QPushButton;
class QLabel;

/**
 * @brief Enhanced Materials panel with properties display
 * Shows materials list with usage statistics and allows property viewing
 */
class MaterialsPanel : public QWidget {
    Q_OBJECT

public:
    explicit MaterialsPanel(std::vector<Model::MaterialDefinition>* materials, QWidget* parent = nullptr);
    ~MaterialsPanel() override = default;

    void updateMaterialUsage(const std::unordered_map<long, int>& cellMaterialMap);
    void updateMaterialsList();  // Make this public so MainWindow can call it

signals:
    void signalMaterialsModified();
    void signalMaterialSelected(int id, double Kx, double Ky, double Kz, double Ss);

private slots:
    void onMaterialSelectionChanged();
    void onMaterialCellClicked(int row, int column);
    void onMaterialCellDoubleClicked(int row, int column);
    void onAddMaterial();
    void onRemoveMaterial();
    void onDefineMaterial();
    void onMaterialNameChanged(QTableWidgetItem* item);

private:
    void setupUI();

    std::vector<Model::MaterialDefinition>* materials_;
    int selectedMaterialId_{-1};
    
    QGroupBox* materialsGroup_{nullptr};
    QTableWidget* tblMaterials_{nullptr};
    QPushButton* btnRemove_{nullptr};
    QPushButton* btnDefine_{nullptr};
    QPushButton* btnAdd_{nullptr};
    
};
