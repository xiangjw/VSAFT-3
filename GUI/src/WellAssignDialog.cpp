#include "WellAssignDialog.h"
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableView>
#include <QTableWidget>
#include <QTextStream>
#include <QVBoxLayout>
#include <algorithm>
#include "ModelSettings.h"
#include "ProjectManager.h"
#include "Stress.h"
#include "WellStressAssignment.h"

// ========== TimeSeriesModel Implementation ==========

TimeSeriesModel::TimeSeriesModel(QObject* parent) : QAbstractTableModel(parent) {}

int TimeSeriesModel::rowCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : static_cast<int>(timeSeries_.size());
}

int TimeSeriesModel::columnCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : 2;  // Time, Value
}

QVariant TimeSeriesModel::data(const QModelIndex& index, int role) const {
  if (!index.isValid() || index.row() >= static_cast<int>(timeSeries_.size()))
    return QVariant();

  if (role == Qt::DisplayRole || role == Qt::EditRole) {
    const auto& tv = timeSeries_[index.row()];
    if (index.column() == 0) {
      return tv.time;
    } else {
      return tv.value;
    }
  }

  return QVariant();
}

QVariant TimeSeriesModel::headerData(int section, Qt::Orientation orientation, int role) const {
  if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
    return section == 0 ? "Time" : "Value";
  }
  return QVariant();
}

Qt::ItemFlags TimeSeriesModel::flags(const QModelIndex& index) const {
  if (!index.isValid())
    return Qt::NoItemFlags;

  return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable;
}

bool TimeSeriesModel::setData(const QModelIndex& index, const QVariant& value, int role) {
  if (!index.isValid() || role != Qt::EditRole)
    return false;

  if (index.row() >= static_cast<int>(timeSeries_.size()))
    return false;

  bool ok;
  double newValue = value.toDouble(&ok);
  if (!ok)
    return false;

  if (index.column() == 0) {
    // Changing time
    timeSeries_[index.row()].time = newValue;
    // Re-sort to maintain order
    std::sort(timeSeries_.begin(), timeSeries_.end());
    // Need to reset model since row order changed
    beginResetModel();
    endResetModel();
  } else {
    // Changing value
    timeSeries_[index.row()].value = newValue;
    emit dataChanged(index, index);
  }

  emit timeSeriesChanged();
  return true;
}

void TimeSeriesModel::setData(const std::vector<Model::TimeValue>& data) {
  beginResetModel();
  timeSeries_ = data;
  // Ensure sorted
  std::sort(timeSeries_.begin(), timeSeries_.end());
  endResetModel();
}

std::vector<Model::TimeValue> TimeSeriesModel::getData() const {
  return timeSeries_;
}

void TimeSeriesModel::addPoint(double time, double value) {
  // Insert in sorted position
  auto it = std::lower_bound(timeSeries_.begin(), timeSeries_.end(), 
                              Model::TimeValue{time, value});
  int row = static_cast<int>(std::distance(timeSeries_.begin(), it));
  
  beginInsertRows(QModelIndex(), row, row);
  timeSeries_.insert(it, Model::TimeValue{time, value});
      endInsertRows();
  
  emit timeSeriesChanged();
}

void TimeSeriesModel::removePoint(int row) {
  if (row < 0 || row >= static_cast<int>(timeSeries_.size()))
    return;

  beginRemoveRows(QModelIndex(), row, row);
  timeSeries_.erase(timeSeries_.begin() + row);
  endRemoveRows();
  
  emit timeSeriesChanged();
}

void TimeSeriesModel::clear() {
  beginResetModel();
  timeSeries_.clear();
  endResetModel();
}

// ========== WellAssignDialog Implementation ==========

WellAssignDialog::WellAssignDialog(int stressId, QWidget* parent)
    : QDialog(parent)
    , stressId_(stressId)
    , assignments_(std::make_unique<std::map<int, Model::WellStressAssignment>>()) {
  
  setWindowTitle("Well Assignments - Stress Period");
  resize(1200, 800);
  
  setupUI();
  loadStress();
  loadWells();
}

WellAssignDialog::~WellAssignDialog() = default;

const std::map<int, Model::WellStressAssignment>& WellAssignDialog::getAssignments() const {
  return *assignments_;
}

QString WellAssignDialog::getStressName() const {
  return txtName_->text();
}

void WellAssignDialog::loadStress() {
  // Load stress period data from ProjectManager
  auto& pm = Module::ProjectManager::instance();
  const auto& stresses = pm.stressData().getAllStresses();  // ✅ Use stressData().getAllStresses()

  auto it = std::find_if(stresses.begin(), stresses.end(),
                         [this](const Model::Stress& s) { return s.id == stressId_; });  // ✅ s.id not s.id()
  if (it != stresses.end()) {
    txtName_->setText(QString::fromStdString(it->name));  // ✅ it->name not it->name()
  }
}

void WellAssignDialog::loadWells() {
  // ✅ CRITICAL FIX: Load existing assignments from the stress FIRST
  auto& pm = Module::ProjectManager::instance();
  const auto* stress = pm.stressData().getStress(stressId_);

  if (stress) {
    // ✅ Copy existing assignments from stress
    *assignments_ = stress->wellAssignments;
  }

  // Load wells from ProjectManager
  const auto& wells = pm.wellData().getAllWells();

  tblWells_->setRowCount(static_cast<int>(wells.size()));

  int row = 0;
  for (const auto& well : wells) {
    int id = well.id();
    auto* nameItem = new QTableWidgetItem(QString::fromStdString(well.name()));
    nameItem->setData(Qt::UserRole, id);
    tblWells_->setItem(row, 0, nameItem);

    auto* statusItem = new QTableWidgetItem("Inactive");
    tblWells_->setItem(row, 1, statusItem);

    // ✅ ONLY initialize NEW wells (not in stress) as inactive
    if (assignments_->find(id) == assignments_->end()) {
      Model::WellStressAssignment assign;
      assign.setWellId(id);
      assign.setActive(false);  // New wells default to inactive
      (*assignments_)[id] = assign;
    }

    updateWellStatus(id);
    ++row;
  }
}

void WellAssignDialog::updateWellView(int wellId) {
  if (wellId < 0 || assignments_->find(wellId) == assignments_->end()) {
    chkActive_->setEnabled(false);
    chkPumping_->setEnabled(false);
    chkMonitoring_->setEnabled(false);
    btnPumpingRates_->setEnabled(false);
    btnInjectionConc_->setEnabled(false);
    btnMeasuredHeads_->setEnabled(false);
    btnMeasuredConc_->setEnabled(false);
    return;
  }

  const auto& assign = (*assignments_)[wellId];
  
  chkActive_->setEnabled(true);
  chkActive_->setChecked(assign.isActive());
  
  chkPumping_->setEnabled(assign.isActive());
  chkPumping_->setChecked(assign.hasPumping());
  
  chkMonitoring_->setEnabled(assign.isActive());
  chkMonitoring_->setChecked(assign.isMonitoring());
  
  btnPumpingRates_->setEnabled(assign.isActive() && assign.hasPumping());
  btnInjectionConc_->setEnabled(assign.isActive() && assign.hasPumping());
  btnMeasuredHeads_->setEnabled(assign.isActive() && assign.isMonitoring());
  btnMeasuredConc_->setEnabled(assign.isActive() && assign.isMonitoring());
}

void WellAssignDialog::saveCurrentWell() {
  // Data is already saved in real-time through the model
}

void WellAssignDialog::updateWellStatus(int wellId) {
  if (assignments_->find(wellId) == assignments_->end()) {
    return;
  }

  const auto& assign = (*assignments_)[wellId];
  
  // Find the row for this well
  for (int row = 0; row < tblWells_->rowCount(); ++row) {
    auto* item = tblWells_->item(row, 0);
    if (item && item->data(Qt::UserRole).toInt() == wellId) {
      QString status = "Inactive";
      if (assign.isActive()) {
        QStringList parts;
        if (assign.hasPumping()) parts << "Pumping";
        if (assign.isMonitoring()) parts << "Monitoring";
        status = parts.isEmpty() ? "Active" : parts.join(", ");
      }
      tblWells_->item(row, 1)->setText(status);
      break;
    }
  }
}

void WellAssignDialog::onWellSelectionChanged() {
  auto selected = tblWells_->selectedItems();
  if (selected.isEmpty()) {
    currentWellId_ = -1;
    updateWellView(-1);
    hideTimeSeriesEditor();
    return;
  }

  saveCurrentWell();
  hideTimeSeriesEditor();

  auto* item = tblWells_->item(selected.first()->row(), 0);
  currentWellId_ = item->data(Qt::UserRole).toInt();
  updateWellView(currentWellId_);
}

void WellAssignDialog::onActiveToggled(bool checked) {
  if (currentWellId_ < 0) return;
  
  auto& assign = (*assignments_)[currentWellId_];
  assign.setActive(checked);
  updateWellView(currentWellId_);
  updateWellStatus(currentWellId_);
}

void WellAssignDialog::onPumpingToggled(bool checked) {
  if (currentWellId_ < 0) return;
  
  auto& assign = (*assignments_)[currentWellId_];
  if (!checked) {
    assign.clearPumping();
  }
  updateWellView(currentWellId_);
  updateWellStatus(currentWellId_);
}

void WellAssignDialog::onMonitoringToggled(bool checked) {
  if (currentWellId_ < 0) return;
  
  auto& assign = (*assignments_)[currentWellId_];
  assign.setMonitoring(checked);
  updateWellView(currentWellId_);
  updateWellStatus(currentWellId_);
}

void WellAssignDialog::onEditPumpingRates() {
  if (currentWellId_ < 0)
    return;

  auto& assign = (*assignments_)[currentWellId_];
  
  // Get mutable reference to the vector (need const_cast since getter returns const&)
  auto rates = assign.pumpingRates();  // Make a copy
  showTimeSeriesEditor("Pumping Rates (m³/day)", rates);
  
  // Store back after editing
  assign.setPumpingRates(rates);
}

void WellAssignDialog::onEditInjectionConcentration() {
  if (currentWellId_ < 0)
    return;

  auto& assign = (*assignments_)[currentWellId_];
  auto concs = assign.injectionConcentrations();
  showTimeSeriesEditor("Injection Concentration (mg/L)", concs);
  assign.setInjectionConcentrations(concs);
}

void WellAssignDialog::onEditMeasuredHeads() {
  if (currentWellId_ < 0)
    return;

  auto& assign = (*assignments_)[currentWellId_];
  auto heads = assign.measuredHeads();
  showTimeSeriesEditor("Measured Heads (m)", heads);
  assign.setMeasuredHeads(heads);
}

void WellAssignDialog::onEditMeasuredConcentration() {
  if (currentWellId_ < 0)
    return;

  auto& assign = (*assignments_)[currentWellId_];
  auto concs = assign.measuredConcentrations();
  showTimeSeriesEditor("Measured Concentration (mg/L)", concs);
  assign.setMeasuredConcentrations(concs);
}

void WellAssignDialog::setupUI() {
  auto* mainLayout = new QVBoxLayout(this);

  // ========== Stress Properties ==========
  auto* stressGroup = new QGroupBox("Stress Period Properties", this);
  auto* stressLayout = new QFormLayout(stressGroup);

  txtName_ = new QLineEdit(this);
  stressLayout->addRow("Name:", txtName_);

  mainLayout->addWidget(stressGroup);

  // ========== Well Assignments ==========
  auto* wellGroup = new QGroupBox("Well Assignments", this);
  auto* wellGroupLayout = new QVBoxLayout(wellGroup);

  auto* infoLabel = new QLabel("Select a well to configure its pumping/injection rates and monitoring data:", this);
  infoLabel->setWordWrap(true);
  wellGroupLayout->addWidget(infoLabel);

  auto* hLayout = new QHBoxLayout();

  // Well list (left)
  tblWells_ = new QTableWidget(this);
  tblWells_->setColumnCount(2);
  tblWells_->setHorizontalHeaderLabels({"Well", "Status"});
  tblWells_->setSelectionBehavior(QAbstractItemView::SelectRows);
  tblWells_->setSelectionMode(QAbstractItemView::SingleSelection);
  tblWells_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  tblWells_->horizontalHeader()->setStretchLastSection(true);
  tblWells_->setColumnWidth(0, 80);
  tblWells_->setMaximumWidth(220);
  hLayout->addWidget(tblWells_);

  // Configuration panel (right)
  auto* configLayout = new QVBoxLayout();

  chkActive_ = new QCheckBox("Active in this stress period", this);
  chkActive_->setEnabled(false);
  configLayout->addWidget(chkActive_);

  // Pumping group
  auto* pumpGroup = new QGroupBox("Pumping", this);
  auto* pumpLayout = new QVBoxLayout(pumpGroup);

  chkPumping_ = new QCheckBox("Enable Pumping", this);
  chkPumping_->setEnabled(false);
  pumpLayout->addWidget(chkPumping_);

  btnPumpingRates_ = new QPushButton("Edit Pumping Rates →", this);
  btnPumpingRates_->setEnabled(false);
  pumpLayout->addWidget(btnPumpingRates_);

  btnInjectionConc_ = new QPushButton("Edit Injection Concentration →", this);
  btnInjectionConc_->setEnabled(false);
  pumpLayout->addWidget(btnInjectionConc_);

  configLayout->addWidget(pumpGroup);

  // Monitoring group
  auto* monGroup = new QGroupBox("Monitoring/Observation", this);
  auto* monLayout = new QVBoxLayout(monGroup);

  chkMonitoring_ = new QCheckBox("Enable Monitoring", this);
  chkMonitoring_->setEnabled(false);
  monLayout->addWidget(chkMonitoring_);

  btnMeasuredHeads_ = new QPushButton("Edit Measured Heads →", this);
  btnMeasuredHeads_->setEnabled(false);
  monLayout->addWidget(btnMeasuredHeads_);

  btnMeasuredConc_ = new QPushButton("Edit Measured Concentration →", this);
  btnMeasuredConc_->setEnabled(false);
  monLayout->addWidget(btnMeasuredConc_);

  configLayout->addWidget(monGroup);
  configLayout->addStretch();

  hLayout->addLayout(configLayout);

  // ========== Time Series Editor Panel (Initially Hidden) ==========
  timeSeriesPanel_ = new QWidget(this);
  auto* tsLayout = new QVBoxLayout(timeSeriesPanel_);
  tsLayout->setContentsMargins(0, 0, 0, 0);

  auto* tsTopLayout = new QHBoxLayout();

  // Table
  tblTimeSeries_ = new QTableView(this);
  timeSeriesModel_ = new TimeSeriesModel(this);
  tblTimeSeries_->setModel(timeSeriesModel_);
  tblTimeSeries_->setMaximumWidth(250);
  tsTopLayout->addWidget(tblTimeSeries_);

  // Chart
  chart_ = new QChart();
  series_ = new QLineSeries();
  chart_->addSeries(series_);
  chart_->legend()->hide();

  axisX_ = new QValueAxis();
  axisX_->setTitleText("Time (days)");
  chart_->addAxis(axisX_, Qt::AlignBottom);
  series_->attachAxis(axisX_);

  axisY_ = new QValueAxis();
  axisY_->setTitleText("Value");
  chart_->addAxis(axisY_, Qt::AlignLeft);
  series_->attachAxis(axisY_);

  chartView_ = new QChartView(chart_);
  chartView_->setRenderHint(QPainter::Antialiasing);
  tsTopLayout->addWidget(chartView_);

  tsLayout->addLayout(tsTopLayout);

  // Buttons
  auto* tsButtonLayout = new QHBoxLayout();
  btnAddPoint_ = new QPushButton("Add Point", this);
  btnRemovePoint_ = new QPushButton("Remove Point", this);
  btnImport_ = new QPushButton("Import CSV", this);
  btnExport_ = new QPushButton("Export CSV", this);

  tsButtonLayout->addWidget(btnAddPoint_);
  tsButtonLayout->addWidget(btnRemovePoint_);
  tsButtonLayout->addWidget(btnImport_);
  tsButtonLayout->addWidget(btnExport_);
  tsButtonLayout->addStretch();

  tsLayout->addLayout(tsButtonLayout);

  timeSeriesPanel_->setVisible(false);  // Hidden initially
  hLayout->addWidget(timeSeriesPanel_);

  wellGroupLayout->addLayout(hLayout);
  mainLayout->addWidget(wellGroup);

  // Dialog buttons
  auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  connect(buttonBox, &QDialogButtonBox::accepted, this, [this]() {
    saveCurrentWell();
    accept();
  });
  connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
  mainLayout->addWidget(buttonBox);

  // Connect signals
  connect(tblWells_, &QTableWidget::itemSelectionChanged, this, &WellAssignDialog::onWellSelectionChanged);
  connect(chkActive_, &QCheckBox::toggled, this, &WellAssignDialog::onActiveToggled);
  connect(chkPumping_, &QCheckBox::toggled, this, &WellAssignDialog::onPumpingToggled);
  connect(chkMonitoring_, &QCheckBox::toggled, this, &WellAssignDialog::onMonitoringToggled);
  connect(btnPumpingRates_, &QPushButton::clicked, this, &WellAssignDialog::onEditPumpingRates);
  connect(btnInjectionConc_, &QPushButton::clicked, this, &WellAssignDialog::onEditInjectionConcentration);
  connect(btnMeasuredHeads_, &QPushButton::clicked, this, &WellAssignDialog::onEditMeasuredHeads);
  connect(btnMeasuredConc_, &QPushButton::clicked, this, &WellAssignDialog::onEditMeasuredConcentration);

  // Time series editor connections
  connect(btnAddPoint_, &QPushButton::clicked, this, &WellAssignDialog::onAddTimePoint);
  connect(btnRemovePoint_, &QPushButton::clicked, this, &WellAssignDialog::onRemoveTimePoint);
  connect(btnImport_, &QPushButton::clicked, this, &WellAssignDialog::onImportTimeSeries);
  connect(btnExport_, &QPushButton::clicked, this, &WellAssignDialog::onExportTimeSeries);
  connect(timeSeriesModel_, &TimeSeriesModel::timeSeriesChanged, this, &WellAssignDialog::onTimeSeriesDataChanged);
}

void WellAssignDialog::showTimeSeriesEditor(const QString& title, std::vector<Model::TimeValue>& data) {
  currentTimeSeries_ = &data;
  chart_->setTitle(title);
  timeSeriesModel_->setData(data);
  timeSeriesPanel_->setVisible(true);
  updateTimeSeriesChart();
}

void WellAssignDialog::hideTimeSeriesEditor() {
  timeSeriesPanel_->setVisible(false);
  currentTimeSeries_ = nullptr;
}

void WellAssignDialog::onAddTimePoint() {
  double time = 0.0;
  double value = 0.0;

  // Find a default time (next after last point)
  auto data = timeSeriesModel_->getData();
  if (!data.empty()) {
    time = data.back().time + 1.0;
  }

  timeSeriesModel_->addPoint(time, value);
}

void WellAssignDialog::onRemoveTimePoint() {
  auto selected = tblTimeSeries_->selectionModel()->selectedRows();
  if (selected.isEmpty())
    return;

  timeSeriesModel_->removePoint(selected.first().row());
}

void WellAssignDialog::onTimeSeriesDataChanged() {
  if (currentTimeSeries_) {
    *currentTimeSeries_ = timeSeriesModel_->getData();
  }
  updateTimeSeriesChart();
}

void WellAssignDialog::updateTimeSeriesChart() {
  series_->clear();

  auto data = timeSeriesModel_->getData();
  for (const auto& tv : data) {
    series_->append(tv.time, tv.value);
  }

  if (!data.empty()) {
    double minTime = data.front().time;
    double maxTime = data.back().time;
    axisX_->setRange(minTime, maxTime);

    auto minmax =
        std::minmax_element(data.begin(), data.end(),
                            [](const Model::TimeValue& a, const Model::TimeValue& b) { return a.value < b.value; });
    double minVal = minmax.first->value;
    double maxVal = minmax.second->value;
    double range = maxVal - minVal;
    axisY_->setRange(minVal - range * 0.1, maxVal + range * 0.1);
  }
}

void WellAssignDialog::onImportTimeSeries() {
  QString filename = QFileDialog::getOpenFileName(this, "Import Time Series", "", "CSV Files (*.csv)");
  if (filename.isEmpty())
    return;

  QFile file(filename);
  if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
    QMessageBox::warning(this, "Import Failed", "Could not open file");
    return;
  }

  QTextStream in(&file);
  std::vector<Model::TimeValue> data;

  while (!in.atEnd()) {
    QString line = in.readLine();
    QStringList parts = line.split(',');
    if (parts.size() >= 2) {
      bool ok1, ok2;
      double time = parts[0].toDouble(&ok1);
      double value = parts[1].toDouble(&ok2);
      if (ok1 && ok2) {
        data.emplace_back(time, value);
      }
    }
  }

  timeSeriesModel_->setData(data);
}

void WellAssignDialog::onExportTimeSeries() {
  QString filename = QFileDialog::getSaveFileName(this, "Export Time Series", "timeseries.csv", "CSV Files (*.csv)");
  if (filename.isEmpty())
    return;

  QFile file(filename);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    QMessageBox::warning(this, "Export Failed", "Could not write file");
    return;
  }

  QTextStream out(&file);
  auto data = timeSeriesModel_->getData();

  for (const auto& tv : data) {
    out << tv.time << "," << tv.value << "\n";
  }
}