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
  resize(1400, 800);  // Wider to accommodate tabs
  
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

  // ========== Left Side: Well List ==========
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

  // ========== Middle: Configuration Panel ==========
  auto* configLayout = new QVBoxLayout();

  chkActive_ = new QCheckBox("Active in this stress period", this);
  chkActive_->setEnabled(false);
  configLayout->addWidget(chkActive_);

  // Pumping checkbox
  auto* pumpGroup = new QGroupBox("Pumping", this);
  auto* pumpLayout = new QVBoxLayout(pumpGroup);
  chkPumping_ = new QCheckBox("Enable Pumping/Injection", this);
  chkPumping_->setEnabled(false);
  pumpLayout->addWidget(chkPumping_);
  configLayout->addWidget(pumpGroup);

  // Monitoring checkbox
  auto* monGroup = new QGroupBox("Monitoring/Observation", this);
  auto* monLayout = new QVBoxLayout(monGroup);
  chkMonitoring_ = new QCheckBox("Enable Monitoring", this);
  chkMonitoring_->setEnabled(false);
  monLayout->addWidget(chkMonitoring_);
  configLayout->addWidget(monGroup);

  configLayout->addStretch();
  hLayout->addLayout(configLayout);

  // ========== Right Side: Editor Tabs ==========
  auto* editorLayout = new QVBoxLayout();
  
  editorTabs_ = new QTabWidget(this);
  editorLayout->addWidget(editorTabs_);

  // Editor toolbar
  auto* toolbarLayout = new QHBoxLayout();
  btnAddPoint_ = new QPushButton("Add Point", this);
  btnRemovePoint_ = new QPushButton("Remove Point", this);
  btnImport_ = new QPushButton("Import CSV", this);
  btnExport_ = new QPushButton("Export CSV", this);
  
  toolbarLayout->addWidget(btnAddPoint_);
  toolbarLayout->addWidget(btnRemovePoint_);
  toolbarLayout->addWidget(btnImport_);
  toolbarLayout->addWidget(btnExport_);
  toolbarLayout->addStretch();
  
  editorLayout->addLayout(toolbarLayout);
  hLayout->addLayout(editorLayout, 1);  // Give editor more space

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
  
  connect(editorTabs_, &QTabWidget::currentChanged, this, &WellAssignDialog::onCurrentTabChanged);
  connect(btnAddPoint_, &QPushButton::clicked, this, &WellAssignDialog::onAddPoint);
  connect(btnRemovePoint_, &QPushButton::clicked, this, &WellAssignDialog::onRemovePoint);
  connect(btnImport_, &QPushButton::clicked, this, &WellAssignDialog::onImportData);
  connect(btnExport_, &QPushButton::clicked, this, &WellAssignDialog::onExportData);
}

void WellAssignDialog::updateWellView(int wellId) {
  if (wellId < 0 || assignments_->find(wellId) == assignments_->end()) {
    chkActive_->setEnabled(false);
    chkPumping_->setEnabled(false);
    chkMonitoring_->setEnabled(false);
    clearEditorTabs();
    return;
  }

  const auto& assign = (*assignments_)[wellId];
  
  chkActive_->setEnabled(true);
  chkActive_->setChecked(assign.isActive());
  
  chkPumping_->setEnabled(assign.isActive());
  chkPumping_->setChecked(assign.hasPumping());
  
  chkMonitoring_->setEnabled(assign.isActive());
  chkMonitoring_->setChecked(assign.isMonitoring());
  
  updateEditorTabs();
}

void WellAssignDialog::updateEditorTabs() {
  if (currentWellId_ < 0) {
    clearEditorTabs();
    return;
  }

  clearEditorTabs();

  auto& pm = Module::ProjectManager::instance();
  const auto& settings = pm.modelSettings();
  bool hasTransport = settings.hasTransport();
  bool isInverse = settings.isInverse();
  
  const auto& assign = (*assignments_)[currentWellId_];

  // Add pumping tab if pumping is enabled
  if (assign.hasPumping()) {
    createPumpingTab();
    
    // Add injection concentration tab if transport enabled
    if (hasTransport) {
      createInjectionConcentrationTab();
    }
  }

  // Add monitoring tabs if monitoring is enabled and inverse problem
  if (assign.isMonitoring() && isInverse) {
    createFlowMeasurementTabs();
    
    if (hasTransport) {
      createTransportMeasurementTabs();
    }
  }

  // Load data for the first tab
  if (editorTabs_->count() > 0) {
    onCurrentTabChanged(0);
  }
}

void WellAssignDialog::createPumpingTab() {
  EditorTab tab;
  tab.name = "Pumping Rates";
  tab.unit = "m³/day";
  tab.widget = new QWidget(this);
  
  auto* layout = new QHBoxLayout(tab.widget);
  
  // Table
  tab.tableView = new QTableView(this);
  tab.model = new TimeSeriesModel(this);
  tab.tableView->setModel(tab.model);
  tab.tableView->setMaximumWidth(250);
  layout->addWidget(tab.tableView);
  
  // Chart
  tab.chart = new QChart();
  tab.series = new QLineSeries();
  tab.chart->addSeries(tab.series);
  tab.chart->setTitle(QString("%1 (%2)").arg(tab.name, tab.unit));
  tab.chart->legend()->hide();
  
  tab.axisX = new QValueAxis();
  tab.axisX->setTitleText("Time (days)");
  tab.chart->addAxis(tab.axisX, Qt::AlignBottom);
  tab.series->attachAxis(tab.axisX);
  
  tab.axisY = new QValueAxis();
  tab.axisY->setTitleText(QString("%1 (%2)").arg(tab.name, tab.unit));
  tab.chart->addAxis(tab.axisY, Qt::AlignLeft);
  tab.series->attachAxis(tab.axisY);
  
  tab.chartView = new QChartView(tab.chart);
  tab.chartView->setRenderHint(QPainter::Antialiasing);
  layout->addWidget(tab.chartView);
  
  connect(tab.model, &TimeSeriesModel::timeSeriesChanged, this, &WellAssignDialog::onTimeSeriesChanged);
  
  tabs_[tab.name] = tab;
  editorTabs_->addTab(tab.widget, tab.name);
}

void WellAssignDialog::createInjectionConcentrationTab() {
  EditorTab tab;
  tab.name = "Injection Concentration";
  tab.unit = "mg/L";
  tab.widget = new QWidget(this);
  
  auto* layout = new QHBoxLayout(tab.widget);
  
  tab.tableView = new QTableView(this);
  tab.model = new TimeSeriesModel(this);
  tab.tableView->setModel(tab.model);
  tab.tableView->setMaximumWidth(250);
  layout->addWidget(tab.tableView);
  
  tab.chart = new QChart();
  tab.series = new QLineSeries();
  tab.chart->addSeries(tab.series);
  tab.chart->setTitle(QString("%1 (%2)").arg(tab.name, tab.unit));
  tab.chart->legend()->hide();
  
  tab.axisX = new QValueAxis();
  tab.axisX->setTitleText("Time (days)");
  tab.chart->addAxis(tab.axisX, Qt::AlignBottom);
  tab.series->attachAxis(tab.axisX);
  
  tab.axisY = new QValueAxis();
  tab.axisY->setTitleText(QString("%1 (%2)").arg(tab.name, tab.unit));
  tab.chart->addAxis(tab.axisY, Qt::AlignLeft);
  tab.series->attachAxis(tab.axisY);
  
  tab.chartView = new QChartView(tab.chart);
  tab.chartView->setRenderHint(QPainter::Antialiasing);
  layout->addWidget(tab.chartView);
  
  connect(tab.model, &TimeSeriesModel::timeSeriesChanged, this, &WellAssignDialog::onTimeSeriesChanged);
  
  tabs_[tab.name] = tab;
  editorTabs_->addTab(tab.widget, tab.name);
}

void WellAssignDialog::createFlowMeasurementTabs() {
  QStringList varNames = {"Measured Head", "Measured Flux X", "Measured Flux Y", "Measured Flux Z", "Measured Moisture"};
  QStringList varUnits = {"m", "m³/day", "m³/day", "m³/day", "-"};
  
  for (int i = 0; i < varNames.size(); ++i) {
    EditorTab tab;
    tab.name = varNames[i];
    tab.unit = varUnits[i];
    tab.widget = new QWidget(this);
    
    auto* layout = new QHBoxLayout(tab.widget);
    
    tab.tableView = new QTableView(this);
    tab.model = new TimeSeriesModel(this);
    tab.tableView->setModel(tab.model);
    tab.tableView->setMaximumWidth(250);
    layout->addWidget(tab.tableView);
    
    tab.chart = new QChart();
    tab.series = new QLineSeries();
    tab.chart->addSeries(tab.series);
    tab.chart->setTitle(QString("%1 (%2)").arg(tab.name, tab.unit));
    tab.chart->legend()->hide();
    
    tab.axisX = new QValueAxis();
    tab.axisX->setTitleText("Time (days)");
    tab.chart->addAxis(tab.axisX, Qt::AlignBottom);
    tab.series->attachAxis(tab.axisX);
    
    tab.axisY = new QValueAxis();
    tab.axisY->setTitleText(QString("%1 (%2)").arg(tab.name, tab.unit));
    tab.chart->addAxis(tab.axisY, Qt::AlignLeft);
    tab.series->attachAxis(tab.axisY);
    
    tab.chartView = new QChartView(tab.chart);
    tab.chartView->setRenderHint(QPainter::Antialiasing);
    layout->addWidget(tab.chartView);
    
    connect(tab.model, &TimeSeriesModel::timeSeriesChanged, this, &WellAssignDialog::onTimeSeriesChanged);
    
    tabs_[tab.name] = tab;
    editorTabs_->addTab(tab.widget, tab.name);
  }
}

void WellAssignDialog::createTransportMeasurementTabs() {
  QStringList varNames = {"Measured Concentration", "Measured Concentration Flux"};
  QStringList varUnits = {"mg/L", "mg/day"};
  
  for (int i = 0; i < varNames.size(); ++i) {
    EditorTab tab;
    tab.name = varNames[i];
    tab.unit = varUnits[i];
    tab.widget = new QWidget(this);
    
    auto* layout = new QHBoxLayout(tab.widget);
    
    tab.tableView = new QTableView(this);
    tab.model = new TimeSeriesModel(this);
    tab.tableView->setModel(tab.model);
    tab.tableView->setMaximumWidth(250);
    layout->addWidget(tab.tableView);
    
    tab.chart = new QChart();
    tab.series = new QLineSeries();
    tab.chart->addSeries(tab.series);
    tab.chart->setTitle(QString("%1 (%2)").arg(tab.name, tab.unit));
    tab.chart->legend()->hide();
    
    tab.axisX = new QValueAxis();
    tab.axisX->setTitleText("Time (days)");
    tab.chart->addAxis(tab.axisX, Qt::AlignBottom);
    tab.series->attachAxis(tab.axisX);
    
    tab.axisY = new QValueAxis();
    tab.axisY->setTitleText(QString("%1 (%2)").arg(tab.name, tab.unit));
    tab.chart->addAxis(tab.axisY, Qt::AlignLeft);
    tab.series->attachAxis(tab.axisY);
    
    tab.chartView = new QChartView(tab.chart);
    tab.chartView->setRenderHint(QPainter::Antialiasing);
    layout->addWidget(tab.chartView);
    
    connect(tab.model, &TimeSeriesModel::timeSeriesChanged, this, &WellAssignDialog::onTimeSeriesChanged);
    
    tabs_[tab.name] = tab;
    editorTabs_->addTab(tab.widget, tab.name);
  }
}

void WellAssignDialog::clearEditorTabs() {
  // Disconnect and delete all tabs
  for (auto& [name, tab] : tabs_) {
    disconnect(tab.model, &TimeSeriesModel::timeSeriesChanged, this, &WellAssignDialog::onTimeSeriesChanged);
  }
  
  tabs_.clear();
  editorTabs_->clear();
  currentTabName_.clear();
}

void WellAssignDialog::onCurrentTabChanged(int index) {
  if (index < 0 || index >= editorTabs_->count()) {
    currentTabName_.clear();
    return;
  }
  
  // Save previous tab data
  if (!currentTabName_.isEmpty()) {
    saveTabData(currentTabName_);
  }
  
  // Load new tab data
  currentTabName_ = editorTabs_->tabText(index);
  loadTabData(currentTabName_);
  updateChart(currentTabName_);
}

void WellAssignDialog::loadTabData(const QString& tabName) {
  if (!tabs_.contains(tabName) || currentWellId_ < 0)
    return;
    
  auto& tab = tabs_[tabName];
  auto& assign = (*assignments_)[currentWellId_];
  
  if (tabName == "Pumping Rates") {
    tab.model->setData(assign.pumpingRates());
  } else if (tabName == "Injection Concentration") {
    tab.model->setData(assign.injectionConcentrations());
  } else if (tabName == "Measured Head") {
    tab.model->setData(assign.measuredHeads());
  } else if (tabName == "Measured Flux X") {
    tab.model->setData(assign.measuredFluxX());
  } else if (tabName == "Measured Flux Y") {
    tab.model->setData(assign.measuredFluxY());
  } else if (tabName == "Measured Flux Z") {
    tab.model->setData(assign.measuredFluxZ());
  } else if (tabName == "Measured Moisture") {
    tab.model->setData(assign.measuredMoisture());
  } else if (tabName == "Measured Concentration") {
    tab.model->setData(assign.measuredConcentrations());
  } else if (tabName == "Measured Concentration Flux") {
    tab.model->setData(assign.measuredConcentrationFlux());
  }
}

void WellAssignDialog::saveTabData(const QString& tabName) {
  if (!tabs_.contains(tabName) || currentWellId_ < 0)
    return;
    
  auto& tab = tabs_[tabName];
  auto& assign = (*assignments_)[currentWellId_];
  
  if (tabName == "Pumping Rates") {
    assign.setPumpingRates(tab.model->getData());
  } else if (tabName == "Injection Concentration") {
    assign.setInjectionConcentrations(tab.model->getData());
  } else if (tabName == "Measured Head") {
    assign.setMeasuredHeads(tab.model->getData());
  } else if (tabName == "Measured Flux X") {
    assign.setMeasuredFluxX(tab.model->getData());
  } else if (tabName == "Measured Flux Y") {
    assign.setMeasuredFluxY(tab.model->getData());
  } else if (tabName == "Measured Flux Z") {
    assign.setMeasuredFluxZ(tab.model->getData());
  } else if (tabName == "Measured Moisture") {
    assign.setMeasuredMoisture(tab.model->getData());
  } else if (tabName == "Measured Concentration") {
    assign.setMeasuredConcentrations(tab.model->getData());
  } else if (tabName == "Measured Concentration Flux") {
    assign.setMeasuredConcentrationFlux(tab.model->getData());
  }
}

void WellAssignDialog::updateChart(const QString& tabName) {
  if (!tabs_.contains(tabName))
    return;
    
  auto& tab = tabs_[tabName];
  tab.series->clear();
  
  auto data = tab.model->getData();
  for (const auto& tv : data) {
    tab.series->append(tv.time, tv.value);
  }
  
  if (!data.empty()) {
    double minTime = data.front().time;
    double maxTime = data.back().time;
    tab.axisX->setRange(minTime, maxTime);
    
    auto minmax = std::minmax_element(data.begin(), data.end(),
                                      [](const Model::TimeValue& a, const Model::TimeValue& b) {
                                        return a.value < b.value;
                                      });
    double minVal = minmax.first->value;
    double maxVal = minmax.second->value;
    double range = maxVal - minVal;
    if (range < 1e-10) range = 1.0;
    tab.axisY->setRange(minVal - range * 0.1, maxVal + range * 0.1);
  }
}

void WellAssignDialog::onAddPoint() {
  if (!tabs_.contains(currentTabName_))
    return;
    
  auto& tab = tabs_[currentTabName_];
  
  double time = 0.0;
  double value = 0.0;
  
  auto data = tab.model->getData();
  if (!data.empty()) {
    time = data.back().time + 1.0;
  }
  
  tab.model->addPoint(time, value);
}

void WellAssignDialog::onRemovePoint() {
  if (!tabs_.contains(currentTabName_))
    return;
    
  auto& tab = tabs_[currentTabName_];
  auto selected = tab.tableView->selectionModel()->selectedRows();
  if (selected.isEmpty())
    return;
    
  tab.model->removePoint(selected.first().row());
}

void WellAssignDialog::onImportData() {
  if (!tabs_.contains(currentTabName_))
    return;
    
  auto& tab = tabs_[currentTabName_];
  
  QString filename = QFileDialog::getOpenFileName(this, QString("Import %1 Data").arg(currentTabName_), 
                                                   "", "CSV Files (*.csv)");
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
  
  tab.model->setData(data);
}

void WellAssignDialog::onExportData() {
  if (!tabs_.contains(currentTabName_))
    return;
    
  auto& tab = tabs_[currentTabName_];
  
  QString filename = QFileDialog::getSaveFileName(this, QString("Export %1 Data").arg(currentTabName_), 
                                                   QString("%1.csv").arg(currentTabName_.toLower().replace(" ", "_")), 
                                                   "CSV Files (*.csv)");
  if (filename.isEmpty())
    return;
    
  QFile file(filename);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    QMessageBox::warning(this, "Export Failed", "Could not write file");
    return;
  }
  
  QTextStream out(&file);
  auto data = tab.model->getData();
  
  for (const auto& tv : data) {
    out << tv.time << "," << tv.value << "\n";
  }
}

void WellAssignDialog::onTimeSeriesChanged() {
  updateChart(currentTabName_);
}

void WellAssignDialog::saveCurrentWell() {
  if (!currentTabName_.isEmpty()) {
    saveTabData(currentTabName_);
  }
}

void WellAssignDialog::loadStress() {
  // Load stress period data from ProjectManager
  auto& pm = Module::ProjectManager::instance();
  const auto& stresses = pm.stressData().getAllStresses();

  auto it = std::find_if(stresses.begin(), stresses.end(),
                         [this](const Model::Stress& s) { return s.id == stressId_; });
  if (it != stresses.end()) {
    txtName_->setText(QString::fromStdString(it->name));
  }
}

void WellAssignDialog::loadWells() {
  // Load existing assignments from the stress FIRST
  auto& pm = Module::ProjectManager::instance();
  const auto* stress = pm.stressData().getStress(stressId_);

  if (stress) {
    // Copy existing assignments from stress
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

    // ONLY initialize NEW wells (not in stress) as inactive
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
    return;
  }

  saveCurrentWell();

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
  if (checked) {
    // Enable pumping - initialize with default zero rate if empty
    assign.enablePumping();
  } else {
    // Disable pumping - clear all data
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






