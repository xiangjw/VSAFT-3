#pragma once

#include <QWidget>
#include <vector>
#include "HydroProperties.h"

class QTableWidget;
class QPushButton;

/**
 * @brief Hard data management panel
 * Manage field measurements of hydrogeological properties
 */
class HardDataPanel : public QWidget {
    Q_OBJECT

public:
    explicit HardDataPanel(QWidget* parent = nullptr);
    ~HardDataPanel() override = default;

    void refreshTable();
    void updateVisibility();  // ✅ Public method to update based on simulation settings

signals:
    void signalHardDataChanged();

private slots:
    void onAddPoint();
    void onEditPoint();
    void onRemovePoint();
    void onImportCSV();
    void onExportCSV();
    void onSelectionChanged();

private:
    void setupUI();
    void updatePropertyComboBoxes();  // ✅ Update property list based on transport
    void showEditDialog(int index);  // ✅ NEW: Unified dialog for add/edit (-1 = add new)

    QTableWidget* tblHardData_;
    QPushButton* btnAdd_;
    QPushButton* btnEdit_;
    QPushButton* btnRemove_;
    QPushButton* btnImport_;
    QPushButton* btnExport_;
    
    // ✅ REMOVED: QTextEdit* txtInfo_;
    
    // ✅ NEW: Track which properties should be shown
    std::vector<Model::HydroProperty> availableProperties_;
};