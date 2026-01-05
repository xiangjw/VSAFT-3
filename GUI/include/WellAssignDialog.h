#pragma once

#include <QAbstractTableModel>
#include <QDialog>
#include <QtCharts>
#include <memory>
#include <vector>
#include "WellStressAssignment.h" 
class QTableWidget;
class QTableView;
class QCheckBox;
class QPushButton;
class QLineEdit;
class QWidget;



/**
 * @brief Model for time series data (time -> value pairs)
 * Uses std::vector<TimeValue> for consistency with Model layer
 */
class TimeSeriesModel : public QAbstractTableModel {
  Q_OBJECT

 public:
  explicit TimeSeriesModel(QObject* parent = nullptr);

  int rowCount(const QModelIndex& parent = QModelIndex()) const override;
  int columnCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role) const override;
  QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
  Qt::ItemFlags flags(const QModelIndex& index) const override;
  bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

  void setData(const std::vector<Model::TimeValue>& data);
  std::vector<Model::TimeValue> getData() const;
  void addPoint(double time, double value);
  void removePoint(int row);
  void clear();

 signals:
  void timeSeriesChanged();

 private:
  std::vector<Model::TimeValue> timeSeries_;
};

/**
 * @brief Dialog for editing well assignments in a stress period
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
  void onActiveToggled(bool checked);
  void onPumpingToggled(bool checked);
  void onMonitoringToggled(bool checked);
  void onEditPumpingRates();
  void onEditInjectionConcentration();
  void onEditMeasuredHeads();
  void onEditMeasuredConcentration();

  // Time series editor slots
  void onAddTimePoint();
  void onRemoveTimePoint();
  void onImportTimeSeries();
  void onExportTimeSeries();
  void onTimeSeriesDataChanged();

 private:
  void setupUI();
  void loadStress();
  void loadWells();
  void updateWellView(int wellId);
  void saveCurrentWell();
  void updateWellStatus(int wellId);

  // Time series editor methods
  void showTimeSeriesEditor(const QString& title, std::vector<Model::TimeValue>& data);
  void hideTimeSeriesEditor();
  void updateTimeSeriesChart();

  int stressId_;
  int currentWellId_{-1};

  // UI components - Stress properties
  QLineEdit* txtName_;

  // UI components - Well list
  QTableWidget* tblWells_;

  // UI components - Well configuration
  QCheckBox* chkActive_;
  QCheckBox* chkPumping_;
  QPushButton* btnPumpingRates_;
  QPushButton* btnInjectionConc_;

  QCheckBox* chkMonitoring_;
  QPushButton* btnMeasuredHeads_;
  QPushButton* btnMeasuredConc_;

  // UI components - Time series editor (shown/hidden as needed)
  QWidget* timeSeriesPanel_;
  QTableView* tblTimeSeries_;
  TimeSeriesModel* timeSeriesModel_;
  QPushButton* btnAddPoint_;
  QPushButton* btnRemovePoint_;
  QPushButton* btnImport_;
  QPushButton* btnExport_;
  QChartView* chartView_;
  QChart* chart_;
  QLineSeries* series_;
  QValueAxis* axisX_;
  QValueAxis* axisY_;

  // Current time series being edited
  std::vector<Model::TimeValue>* currentTimeSeries_{nullptr};

  // Data
  std::unique_ptr<std::map<int, Model::WellStressAssignment>> assignments_;
};