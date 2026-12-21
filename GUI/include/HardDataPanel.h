#pragma once

#include <QWidget>
#include <vector>
#include "HydroProperties.h"

class QTableWidget;
class QPushButton;
class ProjectRefreshNotifier;

/**
 * @brief Hard data management panel
 * Manage field measurements of hydrogeological properties
 */
class HardDataPanel : public QWidget {
  Q_OBJECT

public:
  explicit HardDataPanel(QWidget* parent = nullptr, ProjectRefreshNotifier* refreshNotifier = nullptr);
  ~HardDataPanel() override = default;

  void refreshTable() const;
  void updateVisibility(); // ✅ Public method to update based on simulation settings
  void refreshFromProject();

private slots:
  void onAddPoint();
  void onEditPoint();
  void onRemovePoint();
  void onImportCSV();
  void onExportCSV();
  void onSelectionChanged() const;

private:
  void setupUI();
  void showEditDialog(int index);  // Unified dialog for add/edit (-1 = add new)

  QTableWidget* tblHardData_;
  QPushButton* btnAdd_;
  QPushButton* btnEdit_;
  QPushButton* btnRemove_;
  QPushButton* btnImport_;
  QPushButton* btnExport_;

};
