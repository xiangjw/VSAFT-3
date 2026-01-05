#pragma once

#include <QWidget>

class QGroupBox;
class QTableWidget;
class QPushButton;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QCheckBox;

/**
 * @brief Well management panel
 * Create, edit, and manage wells (pumping, injection, monitoring)
 */
class WellPanel : public QWidget {
    Q_OBJECT

public:
    explicit WellPanel(QWidget* parent = nullptr);
    ~WellPanel() override = default;

signals:
    void signalWellsChanged();

private slots:
    void onAddWell();
    void onEditWell();
    void onRemoveWell();
    void onSelectionChanged();  //  RENAMED from onWellSelectionChanged
    void onImportWells();       // NEW
    void onExportWells();

   private:
    void setupUI();
    void loadWells();
    void refreshTable();              // RENAMED from refreshWellTable
    void showEditDialog(int wellId);  // NEW: -1 for add, >=0 for edit
    
    // Well management group
    QTableWidget* tblWells_{nullptr};
    QPushButton* btnAdd_{nullptr};
    QPushButton* btnEdit_{nullptr};
    QPushButton* btnRemove_{nullptr};
    QPushButton* btnImport_{nullptr};  //NEW
    QPushButton* btnExport_{nullptr};  // NEW
};