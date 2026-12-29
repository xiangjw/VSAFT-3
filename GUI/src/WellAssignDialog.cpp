#include "ThemeLoader.h"
#include "WellAssignDialog.h"
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGuiApplication>
#include <QScreen>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableView>
#include <QTableWidget>
#include <QTextStream>
#include <algorithm>
#include <cmath>
#include <iterator>
#include "ModelSettings.h"
#include "ProjectManager.h"
#include "TimeSeriesCsv.h"
#include "Stress.h"
#include "WellAssignmentSession.h"
#include "WellClassifier.h"
#include "WellStressAssignment.h"

namespace {

QString problemText(const Model::WellStressAssignment::WellSeries::Problem problem) {
  using Problem = Model::WellStressAssignment::WellSeries::Problem;
  switch (problem) {
  case Problem::InvalidTime:
    return "Enter a finite, non-negative time.";
  case Problem::InvalidValue:
    return "Enter a finite number.";
  case Problem::NegativeValue:
    return "Enter a non-negative value for this series.";
  case Problem::DuplicateTime:
    return "Another row already has this time.";
  case Problem::None:
    return {};
  }
  return {};
}

QString editProblemText(const Model::WellStressAssignment::EditProblem problem, const char* seriesName) {
  using Problem = Model::WellStressAssignment::EditProblem;
  switch (problem) {
  case Problem::InvalidTime:
    return QString("%1: Invalid time").arg(QString::fromUtf8(seriesName));
  case Problem::InvalidValue:
    return QString("%1: Invalid value").arg(QString::fromUtf8(seriesName));
  case Problem::NegativeValue:
    return QString("%1: Negative value not allowed").arg(QString::fromUtf8(seriesName));
  case Problem::OutOfOrder:
    return QString("%1: times must be in ascending order").arg(QString::fromUtf8(seriesName));
  case Problem::IncreasedInvalidRows:
    return QString("%1: the edit would increase the number of invalid rows").arg(QString::fromUtf8(seriesName));
  case Problem::InjectionNeedsPumping:
    return "Cannot have injection concentration without pumping rates";
  case Problem::None:
    return {};
  }
  return {};
}

} // namespace

// ========== TimeSeriesModel Implementation ==========

TimeSeriesModel::TimeSeriesModel(const Model::WellStressAssignment::WellSeries& series, QObject* parent)
    : QAbstractTableModel(parent), series_(series) {}

int TimeSeriesModel::rowCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : static_cast<int>(timeSeries_.size());
}

int TimeSeriesModel::columnCount(const QModelIndex& parent) const {
  return parent.isValid() ? 0 : 2; // Time, Value
}

QVariant TimeSeriesModel::data(const QModelIndex& index, const int role) const {
  if (!index.isValid() || index.row() >= static_cast<int>(timeSeries_.size()))
    return {};

  if (role == Qt::DisplayRole || role == Qt::EditRole) {
    const auto& tv = timeSeries_[index.row()];
    if (index.column() == 0) {
      return tv.time;
    }
    return tv.value;
  }

  return {};
}

QVariant TimeSeriesModel::headerData(const int section, const Qt::Orientation orientation, const int role) const {
  if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
    return section == 0 ? "Time" : "Value";
  }
  return {};
}

Qt::ItemFlags TimeSeriesModel::flags(const QModelIndex& index) const {
  if (!index.isValid())
    return Qt::NoItemFlags;

  return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable;
}

bool TimeSeriesModel::setData(const QModelIndex& index, const QVariant& value, const int role) {
  if (!index.isValid() || role != Qt::EditRole)
    return false;

  if (index.row() >= static_cast<int>(timeSeries_.size()))
    return false;

  bool ok;
  double newValue = value.toDouble(&ok);
  if (!ok || !std::isfinite(newValue)) { // Qt reads "nan" and "inf" as numbers
    emit editRejected("Enter a finite number.");
    return false;
  }

  // The series rule for the row as it would be after the edit, so a bad cell is refused now, not at OK.
  Model::TimeValue edited = timeSeries_[index.row()];
  (index.column() == 0 ? edited.time : edited.value) = newValue;
  if (rejectIfProblem(series_.rowProblem(timeSeries_, edited, static_cast<size_t>(index.row()))))
    return false;

  if (index.column() == 0) {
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

void TimeSeriesModel::replaceRows(const std::vector<Model::TimeValue>& data) {
  // Bulk rows are validated before this seam by the shared Well series policy.
  beginResetModel();
  timeSeries_ = data;
  endResetModel();
  emit timeSeriesChanged(); // listeners such as the chart redraw from the new points
}

std::vector<Model::TimeValue> TimeSeriesModel::getData() const {
  return timeSeries_;
}

bool TimeSeriesModel::rejectIfProblem(
    const Model::WellStressAssignment::WellSeries::Problem problem) {
  if (problem == Model::WellStressAssignment::WellSeries::Problem::None)
    return false;
  emit editRejected(problemText(problem));
  return true;
}

void TimeSeriesModel::addPoint(const double time, const double value) {
  if (rejectIfProblem(series_.rowProblem(timeSeries_, Model::TimeValue{time, value})))
    return;
  // Insert in sorted position
  auto it = std::lower_bound(timeSeries_.begin(), timeSeries_.end(),
                             Model::TimeValue{time, value});
  int row = static_cast<int>(std::distance(timeSeries_.begin(), it));

  beginInsertRows(QModelIndex(), row, row);
  timeSeries_.insert(it, Model::TimeValue{time, value});
  endInsertRows();

  emit timeSeriesChanged();
}

void TimeSeriesModel::removePoint(const int row) {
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
  emit timeSeriesChanged();
}

// ========== WellAssignDialog Implementation ==========

WellAssignDialog::WellAssignDialog(const int stressId, QWidget* parent)
  : QDialog(parent)
    , stressId_(stressId)
    , session_(std::make_unique<Module::WellAssignmentSession>(Module::ProjectManager::instance().stressData(),
                                                               Module::ProjectManager::instance().wellData(),
                                                               stressId)) {

  setWindowTitle("Well Assignments - Stress Period");
  // Fit small laptop screens: at most 90% of the available area.
  const QRect avail = QGuiApplication::primaryScreen()->availableGeometry();
  resize(qMin(1100, avail.width() * 9 / 10), qMin(700, avail.height() * 9 / 10));

  setupUI();
  loadStress();
  loadWells();
}

WellAssignDialog::~WellAssignDialog() = default;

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
  hLayout->addLayout(editorLayout, 1); // Give editor more space

  wellGroupLayout->addLayout(hLayout);
  mainLayout->addWidget(wellGroup);

  // Dialog buttons
  auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  Theme::setRole(buttonBox->button(QDialogButtonBox::Ok), "primary");
  connect(buttonBox, &QDialogButtonBox::accepted, this, [this] {
    const auto rejectRemovedStress = [this] {
      QMessageBox::warning(this, "Invalid Input", "This stress was removed while the dialog was open, so the edits were not saved.");
      reject();
    };
    // The stress was removed while the dialog was open (for example by undo). Nothing can be saved into it,
    // so say so and close without the "saved" path, rather than validating a default stress.
    if (!session_->stressExists()) {
      rejectRemovedStress();
      return;
    }
    saveCurrentWell();
    if (!session_->repairedWells().empty()) {
      const auto answer = QMessageBox::question(this, "Rows Left Out",
                                                "Some rows were left out when a well's series was loaded, because they broke "
                                                "the series rule or repeated a time. Save without them?",
                                                QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
      if (answer != QMessageBox::Yes) return;
    }
    // Save here, while the dialog is still open, so a refused edit can be fixed instead of lost.
    const auto edited = session_->editedStress(txtName_->text().toStdString());
    if (!edited) {
      rejectRemovedStress();
      return;
    }
    std::string whyNot;
    Module::StressRefusal refusal = Module::StressRefusal::None;
    if (!Module::ProjectManager::instance().updateStress(stressId_, *edited, &whyNot, &refusal)) {
      if (refusal == Module::StressRefusal::InvalidName) {
        txtName_->setFocus();
      }
      QMessageBox::warning(this, "Invalid Input", QString::fromStdString(whyNot));
      return;
    }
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

void WellAssignDialog::updateWellView(const int wellId) {
  const auto* assignment = session_->assignment(wellId);
  if (!assignment) {
    chkActive_->setEnabled(false);
    chkPumping_->setEnabled(false);
    chkMonitoring_->setEnabled(false);
    clearEditorTabs();
    return;
  }

  const auto& assign = *assignment;
  const QSignalBlocker activeBlocker(chkActive_);
  const QSignalBlocker pumpingBlocker(chkPumping_);
  const QSignalBlocker monitoringBlocker(chkMonitoring_);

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

  const auto* assign = session_->assignment(currentWellId_);
  if (!assign) return;
  for (const auto* wellSeries : WellClassifier::editorSeries(*assign, hasTransport, isInverse))
    addEditorTab(*wellSeries);

  // Load data for the first tab
  if (editorTabs_->count() > 0) {
    onCurrentTabChanged(0);
  }
}

void WellAssignDialog::addEditorTab(const Model::WellStressAssignment::WellSeries& wellSeries) {
  const auto name = QString::fromUtf8(wellSeries.name);
  const auto unit = QString::fromUtf8(wellSeries.unit);
  EditorTab tab;
  tab.wellSeries = &wellSeries;
  tab.widget = new QWidget(this);

  auto* layout = new QHBoxLayout(tab.widget);

  tab.tableView = new QTableView(tab.widget);
  tab.model = new TimeSeriesModel(wellSeries, tab.widget);
  tab.tableView->setModel(tab.model);
  tab.tableView->setMaximumWidth(250);
  layout->addWidget(tab.tableView);

  tab.chart = new QChart();
  tab.series = new QLineSeries();
  tab.chart->addSeries(tab.series);
  tab.chart->setTitle(QString("%1 (%2)").arg(name, unit));
  tab.chart->legend()->hide();

  tab.axisX = new QValueAxis();
  tab.axisX->setTitleText("Time (days)");
  tab.chart->addAxis(tab.axisX, Qt::AlignBottom);
  tab.series->attachAxis(tab.axisX);

  tab.axisY = new QValueAxis();
  tab.axisY->setTitleText(QString("%1 (%2)").arg(name, unit));
  tab.chart->addAxis(tab.axisY, Qt::AlignLeft);
  tab.series->attachAxis(tab.axisY);

  tab.chartView = new QChartView(tab.chart);
  tab.chartView->setRenderHint(QPainter::Antialiasing);
  layout->addWidget(tab.chartView);

  connect(tab.model, &TimeSeriesModel::timeSeriesChanged, this, &WellAssignDialog::onTimeSeriesChanged);
  connect(tab.model, &TimeSeriesModel::editRejected, this, [this](const QString& reason) {
    QMessageBox::warning(this, "Edit Refused", reason);
  });

  tabs_[name] = tab;
  editorTabs_->addTab(tab.widget, name);
}
void WellAssignDialog::clearEditorTabs() {
  // All callers save the current tab before reaching this method:
  // onWellSelectionChanged, onActiveToggled, onPumpingToggled, and onMonitoringToggled.
  // The old closeSeries reset only cleared an implicit session pointer, so clearing these pages now has the same
  // result without a hidden series state.
  const QSignalBlocker blocker(editorTabs_);
  currentTabName_.clear();
  editorTabs_->clear(); // Removing tabs does not delete their pages.
  for (const auto& entry : tabs_) delete entry.second.widget;
  tabs_.clear();
}

void WellAssignDialog::onCurrentTabChanged(const int index) {
  if (index < 0 || index >= editorTabs_->count()) {
    saveCurrentWell();
    currentTabName_.clear();
    return;
  }

  saveCurrentWell();

  currentTabName_ = editorTabs_->tabText(index);
  loadTabData(currentTabName_);
  // loadTabData returns early with no well selected, so redraw here as well.
  updateChart(currentTabName_);
}

void WellAssignDialog::loadTabData(const QString& tabName) {
  if (!tabs_.contains(tabName) || currentWellId_ < 0)
    return;

  const auto& tab = tabs_.at(tabName);
  const auto result = session_->loadSeries(currentWellId_, *tab.wellSeries);
  tab.model->replaceRows(result.rows);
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
    const auto [minTime, maxTime] = TimeSeriesCsv::timeAxisRange(data);
    tab.axisX->setRange(minTime, maxTime);
    const auto [minValue, maxValue] = TimeSeriesCsv::valueAxisRange(data);
    tab.axisY->setRange(minValue, maxValue);
  }
}

void WellAssignDialog::onAddPoint() {
  if (!tabs_.contains(currentTabName_))
    return;

  auto& tab = tabs_[currentTabName_];

  const auto time = Model::timeAfterLast(tab.model->getData());
  if (!time) {
    QMessageBox::warning(this, "Add Point Refused", "No later finite time is available for this series.");
    return;
  }

  tab.model->addPoint(*time, 0.0);
}

void WellAssignDialog::onRemovePoint() {
  if (!tabs_.contains(currentTabName_))
    return;

  auto& tab = tabs_[currentTabName_];
  auto selected = tab.tableView->selectionModel()->selectedRows();
  if (selected.isEmpty())
    return;

  // The Model owns the rules across series (injection needs pumping): ask it about the well after the removal.
  // Only a removal that creates a problem is refused; a problem already in the well is not this edit's to block.
  const int row = selected.first().row();
  auto after = tab.model->getData();
  after.erase(after.begin() + row);
  if (const auto problem = session_->problemAfterSetting(currentWellId_, *tab.wellSeries, after);
      problem != Model::WellStressAssignment::EditProblem::None) {
    QMessageBox::warning(this, "Remove Point Refused", editProblemText(problem, tab.wellSeries->name));
    return;
  }
  tab.model->removePoint(row);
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
  const auto result = TimeSeriesCsv::parse(in.readAll(), *tab.wellSeries);
  const bool hasPoints = !result.points.empty();
  QString message = hasPoints ? QString("Imported %1 rows.").arg(static_cast<int>(result.points.size()))
                              : QString("No usable rows were found. The existing data was kept.");
  if (result.skippedLines > 0)
    message += QString(" Skipped %1 lines without two finite numbers.").arg(result.skippedLines);
  if (result.rejectedRows > 0)
    message += QString(" Refused %1 rows with a negative time or a value this series cannot have.")
                   .arg(result.rejectedRows);
  if (result.duplicateTimes > 0)
    message += QString(" Dropped %1 rows whose time repeats an earlier row.").arg(result.duplicateTimes);

  if (!hasPoints) {
    QMessageBox::warning(this, "Import Failed", message);
    return;
  }
  tab.model->replaceRows(result.points);
  if (result.skippedLines > 0 || result.duplicateTimes > 0 || result.rejectedRows > 0)
    QMessageBox::information(this, "Import Finished", message);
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
  out << TimeSeriesCsv::format(tab.model->getData());
}

void WellAssignDialog::onTimeSeriesChanged() {
  updateChart(currentTabName_);
}

// No-op when no tab or no well is open, so callers that switch tabs or wells need no guard of their own.
void WellAssignDialog::saveCurrentWell() {
  if (!tabs_.contains(currentTabName_) || currentWellId_ < 0)
    return;

  const auto& tab = tabs_.at(currentTabName_);
  saveTab(tab);
}

void WellAssignDialog::saveTab(const EditorTab& tab) {
  if (currentWellId_ < 0)
    return;
  session_->saveSeries(currentWellId_, *tab.wellSeries, tab.model->getData());
}

void WellAssignDialog::loadStress() const {
  // Load stress period data from ProjectManager
  auto& pm = Module::ProjectManager::instance();
  const auto& stresses = pm.stressData().getAllStresses();

  auto it = std::find_if(stresses.begin(), stresses.end(),
                         [this](const Model::Stress& s) { return s.id == stressId_; });
  if (it != stresses.end()) {
    txtName_->setText(QString::fromStdString(it->name));
  }
}

void WellAssignDialog::loadWells() const {
  // The session already holds the stress's assignments, with wells new to it inactive.
  const auto& wells = Module::ProjectManager::instance().wellData().getAllWells();

  tblWells_->setRowCount(static_cast<int>(wells.size()));

  int row = 0;
  for (const auto& well : wells) {
    int id = well.id();
    auto* nameItem = new QTableWidgetItem(QString::fromStdString(well.name()));
    nameItem->setData(Qt::UserRole, id);
    tblWells_->setItem(row, 0, nameItem);

    auto* statusItem = new QTableWidgetItem("Inactive");
    tblWells_->setItem(row, 1, statusItem);

    updateWellStatus(id);
    ++row;
  }
}

void WellAssignDialog::updateWellStatus(const int wellId) const {
  const auto* assignment = session_->assignment(wellId);
  if (!assignment) {
    return;
  }

  const auto& assign = *assignment;

  // Find the row for this well
  for (int row = 0; row < tblWells_->rowCount(); ++row) {
    auto* item = tblWells_->item(row, 0);
    if (item && item->data(Qt::UserRole).toInt() == wellId) {
      QString status = "Inactive";
      if (assign.isActive()) {
        // The same names as the legend and hover text; "Active" when the well is active but has no role.
        const auto category = WellClassifier::classify(&assign);
        status = category == WellClassifier::Category::NotAssigned ? QString("Active")
                                                                   : WellClassifier::label(category);
      }
      tblWells_->item(row, 1)->setText(status);
      break;
    }
  }
}

void WellAssignDialog::onWellSelectionChanged() {
  auto selected = tblWells_->selectedItems();
  if (selected.isEmpty()) {
    selectWell(-1);
    return;
  }

  auto* item = tblWells_->item(selected.first()->row(), 0);
  selectWell(item->data(Qt::UserRole).toInt());
}

void WellAssignDialog::selectWell(const int wellId) {
  // Save the open series under the old well first; saveTab reads currentWellId_.
  saveCurrentWell();
  currentWellId_ = wellId;
  updateWellView(wellId);
}

void WellAssignDialog::applyToCurrentWell(const std::function<void(Model::WellStressAssignment&)>& change) {
  if (currentWellId_ < 0)
    return;

  saveCurrentWell();
  auto* assign = session_->assignment(currentWellId_);
  if (!assign) return;
  change(*assign);
  updateWellView(currentWellId_);
  updateWellStatus(currentWellId_);
}

void WellAssignDialog::onActiveToggled(const bool checked) {
  applyToCurrentWell([checked](Model::WellStressAssignment& assign) { assign.setActive(checked); });
}

void WellAssignDialog::onPumpingToggled(const bool checked) {
  applyToCurrentWell([checked](Model::WellStressAssignment& assign) {
    // Enabling initializes a default zero rate if empty; disabling clears all pumping data.
    if (checked) assign.enablePumping();
    else assign.clearPumping();
  });
}

void WellAssignDialog::onMonitoringToggled(const bool checked) {
  applyToCurrentWell([checked](Model::WellStressAssignment& assign) { assign.setMonitoring(checked); });
}
