#pragma once

#include <QtCharts>
#include <functional>
#include <map>
#include <memory>
#include "WellStressAssignment.h"

namespace Module {
class WellAssignmentSession;
} // namespace Module

/**
 * @brief Model for time series data editing
 */
class TimeSeriesModel : public QAbstractTableModel {
  Q_OBJECT

public:
  /** `series` is the Well series whose rule every row must satisfy. Not owned: pass an entry of
   *  Model::WellStressAssignment::series(). */
  explicit TimeSeriesModel(const Model::WellStressAssignment::WellSeries& series, QObject* parent = nullptr);

  int rowCount(const QModelIndex& parent = QModelIndex()) const override;
  int columnCount(const QModelIndex& parent = QModelIndex()) const override;
  QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
  QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
  Qt::ItemFlags flags(const QModelIndex& index) const override;
  bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

  // Replaces the rows supplied by the Well assignment session.
  void replaceRows(const std::vector<Model::TimeValue>& data);
  std::vector<Model::TimeValue> getData() const;
  void addPoint(double time, double value);
  void removePoint(int row);
  void clear();

signals:
  void timeSeriesChanged();
  void editRejected(const QString& reason); // a cell edit was refused; reason is shown to the user

private:
  // Tells the user why a row was refused; true when `problem` is not None.
  bool rejectIfProblem(Model::WellStressAssignment::WellSeries::Problem problem);

  std::vector<Model::TimeValue> timeSeries_;
  const Model::WellStressAssignment::WellSeries& series_;
};

/**
 * @brief Dialog for assigning wells to a stress period
 */
class WellAssignDialog : public QDialog {
  Q_OBJECT

public:
  explicit WellAssignDialog(int stressId, QWidget* parent = nullptr);
  ~WellAssignDialog() override;

private slots:
  void onWellSelectionChanged();
  void onActiveToggled(bool checked);
  void onPumpingToggled(bool checked);
  void onMonitoringToggled(bool checked);

  // Tab-specific handlers
  void onCurrentTabChanged(int index);
  void onAddPoint();
  void onRemovePoint();
  void onImportData();
  void onExportData();
  void onTimeSeriesChanged();

private:
  void setupUI();
  void loadStress() const;
  void loadWells() const;
  void updateWellView(int wellId);
  void updateWellStatus(int wellId) const;
  void saveCurrentWell();
  // Saves the open series, then makes `wellId` the current well and rebuilds its view (-1 clears it).
  void selectWell(int wellId);
  // Saves the open series, applies `change` to the current well, then rebuilds the view. Every well edit goes through
  // here so the save-before-rebuild order cannot be skipped.
  void applyToCurrentWell(const std::function<void(Model::WellStressAssignment&)>& change);

  // Editor management
  void updateEditorTabs();
  void addEditorTab(const Model::WellStressAssignment::WellSeries& wellSeries);
  void clearEditorTabs();

  void loadTabData(const QString& tabName);
  void updateChart(const QString& tabName);

  // Tab structure
  struct EditorTab {
    const Model::WellStressAssignment::WellSeries* wellSeries;
    QWidget* widget;
    TimeSeriesModel* model;
    QTableView* tableView;
    QChart* chart;
    QLineSeries* series;
    QValueAxis* axisX;
    QValueAxis* axisY;
    QChartView* chartView;
  };
  void saveTab(const EditorTab& tab);

  int stressId_;
  int currentWellId_{-1};
  std::unique_ptr<Module::WellAssignmentSession> session_; // the working copy; OK commits it

  // UI Components - Stress Info
  QLineEdit* txtName_;

  // UI Components - Well List
  QTableWidget* tblWells_;

  // UI Components - Well Configuration (Left Panel)
  QCheckBox* chkActive_;
  QCheckBox* chkPumping_;
  QCheckBox* chkMonitoring_;

  // UI Components - Editor Tabs (Right Panel)
  QTabWidget* editorTabs_;
  std::map<QString, EditorTab> tabs_;

  // Editor controls (shared across tabs)
  QPushButton* btnAddPoint_;
  QPushButton* btnRemovePoint_;
  QPushButton* btnImport_;
  QPushButton* btnExport_;

  QString currentTabName_;
};
