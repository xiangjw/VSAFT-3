#pragma once

#include <QDialog>
#include <vector>

class QTableWidget;

/**
 * @brief Dialog for viewing and editing initial conditions table
 */
class InitialConditionTableDialog : public QDialog {
  Q_OBJECT

public:
  explicit InitialConditionTableDialog(QWidget* parent = nullptr);

  void loadTable();
  // Commits the cells the user changed (only those fields) through the validated model path. False if refused.
  bool saveTable() const;

private:
  void setupUI();

  QTableWidget* tableNodes_{nullptr};
  bool isLoading_{false};
  std::vector<double> shown_;    // last valid value of each cell: where an invalid entry reverts to
  std::vector<double> baseline_; // head, flux, conc, solute flux per row as loaded: unchanged cells are not written
};