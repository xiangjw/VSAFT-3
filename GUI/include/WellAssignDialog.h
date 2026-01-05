#pragma once

#include <QDialog>
#include <map>
#include <memory>

class QTableWidget;
class QCheckBox;
class QPushButton;
class QLineEdit;

namespace Model {
class WellStressAssignment;
}

/**
 * @brief Dialog for editing well assignments in a stress period
 * 
 * Allows configuring:
 * - Which wells are assigned to this stress
 * - Pumping/injection rates (time series)
 * - Injection concentration (time series, if transport)
 * - Monitoring head data (time series, if inverse)
 * - Monitoring concentration data (time series, if inverse + transport)
 */
class WellAssignDialog : public QDialog {
  Q_OBJECT

 public:
  explicit WellAssignDialog(int stressId, QWidget* parent = nullptr);
  ~WellAssignDialog();

  const std::map<int, Model::WellStressAssignment>& getAssignments() const;
  QString getStressName() const;


 private slots:
  void onWellSelectionChanged();
  void onPumpingToggled(bool checked);
  void onMonitoringToggled(bool checked);
  void onEditPumpingRates();
  void onEditInjectionConcentration();
  void onEditMeasuredHeads();
  void onEditMeasuredConcentration();
  void onActiveToggled(bool checked);

 private:
  void setupUI();
  void loadStress();
  void loadWells();
  void updateWellView(int wellId);
  void saveCurrentWell();
  void updateWellStatus(int wellId);

  int stressId_;
  int currentWellId_{-1};

  // UI components - Stress properties
  QLineEdit* txtName_;


  // UI components - Well list
  QTableWidget* tblWells_;

  // UI components - Well configuration
  QCheckBox* chkActive_;  // Enable/disable this well in this stress
  QCheckBox* chkPumping_;
  QPushButton* btnPumpingRates_;
  QPushButton* btnInjectionConc_;

  QCheckBox* chkMonitoring_;
  QPushButton* btnMeasuredHeads_;
  QPushButton* btnMeasuredConc_;

  // Data
  std::unique_ptr<std::map<int, Model::WellStressAssignment>> assignments_;
};