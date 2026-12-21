#pragma once

#include <QWidget>

class QGroupBox;
class QTableWidget;
class QPushButton;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QCheckBox;
class QLabel;
class ProjectRefreshNotifier;

/**
 * @brief Well management panel
 * Create, edit, and manage wells (pumping, injection, monitoring)
 */
class WellPanel : public QWidget {
  Q_OBJECT

public:
  explicit WellPanel(QWidget* parent = nullptr, ProjectRefreshNotifier* refreshNotifier = nullptr);
  ~WellPanel() override = default;

  void refreshTable() const; // moved to public so ControlPanel can call it on load
  void refreshFromProject() const;

private slots:
  void onAddWell();
  void onEditWell();
  void onRemoveWell();
  void onSelectionChanged() const;
  void onImportWells();
  void onExportWells();

private:
  void setupUI();
  void loadWells();
  void showEditDialog(int wellId);

  QTableWidget* tblWells_{nullptr};
  QLabel* noWellsLabel_{nullptr};
  QPushButton* btnAdd_{nullptr};
  QPushButton* btnEdit_{nullptr};
  QPushButton* btnRemove_{nullptr};
  QPushButton* btnImport_{nullptr};
  QPushButton* btnExport_{nullptr};
};
