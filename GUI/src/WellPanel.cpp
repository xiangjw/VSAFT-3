#include "WellPanel.h"
#include <QGroupBox>
#include "ThemeLoader.h"
#include "ProjectManager.h"
#include "ProjectRefreshNotifier.h"
#include "WellDefinition.h"
#include <QHBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>
#include <QLabel>

WellPanel::WellPanel(QWidget* parent, ProjectRefreshNotifier* refreshNotifier) : QWidget(parent) {
  setupUI();
  refreshTable();
  if (refreshNotifier) {
    connect(refreshNotifier, &ProjectRefreshNotifier::ready, this, &WellPanel::refreshFromProject);
  }
}

void WellPanel::refreshFromProject() const {
  refreshTable();
}

void WellPanel::setupUI() {
  auto* outerLayout = new QVBoxLayout(this);
  outerLayout->setContentsMargins(0, 0, 0, 0);
  auto* group = new QGroupBox(tr("Wells"), this);
  outerLayout->addWidget(group);
  auto* layout = new QVBoxLayout(group);
  layout->setSpacing(Theme::sidebarRowSpacing);

  // Keep the table and empty state inside the same collapsible section child.
  auto* wellList = new QWidget(group);
  auto* wellListLayout = new QVBoxLayout(wellList);
  wellListLayout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(wellList);

  noWellsLabel_ = new QLabel(tr("No wells"), wellList);
  Theme::setRole(noWellsLabel_, "muted");
  wellListLayout->addWidget(noWellsLabel_);

  // Table with 2 columns (Name, Location)
  tblWells_ = new Theme::SidebarTable(wellList);
  tblWells_->setColumnCount(2);
  tblWells_->setHorizontalHeaderLabels({"Name", "Location (x, y, z)"});
  tblWells_->setSelectionBehavior(QAbstractItemView::SelectRows);
  tblWells_->setSelectionMode(QAbstractItemView::SingleSelection);
  tblWells_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  tblWells_->horizontalHeader()->setStretchLastSection(true);
  tblWells_->setAlternatingRowColors(true);
  tblWells_->setColumnWidth(0, 80);
  wellListLayout->addWidget(tblWells_);

  // First button row: Add, Edit, Delete
  auto* btnLayout = new QHBoxLayout();
  btnLayout->setSpacing(Theme::sidebarRowSpacing);

  btnAdd_ = new QPushButton("Add", this);
  btnEdit_ = new QPushButton("Edit", this);
  btnRemove_ = new QPushButton("Delete", this);

  btnEdit_->setEnabled(false);
  btnRemove_->setEnabled(false);

  btnLayout->addWidget(btnAdd_, 1);
  btnLayout->addWidget(btnEdit_, 1);
  btnLayout->addWidget(btnRemove_, 1);

  layout->addLayout(btnLayout);

  // Second button row: Import, Export
  auto* btnLayout2 = new QHBoxLayout();
  btnLayout2->setSpacing(Theme::sidebarRowSpacing);

  btnImport_ = new QPushButton("Import", this);
  btnExport_ = new QPushButton("Export", this);

  btnLayout2->addWidget(btnImport_, 1);
  btnLayout2->addWidget(btnExport_, 1);

  layout->addLayout(btnLayout2);

  layout->addStretch();

  // Connect signals
  connect(btnAdd_, &QPushButton::clicked, this, &WellPanel::onAddWell);
  connect(btnEdit_, &QPushButton::clicked, this, &WellPanel::onEditWell);
  connect(btnRemove_, &QPushButton::clicked, this, &WellPanel::onRemoveWell);
  connect(btnImport_, &QPushButton::clicked, this, &WellPanel::onImportWells);
  connect(btnExport_, &QPushButton::clicked, this, &WellPanel::onExportWells);
  connect(tblWells_, &QTableWidget::itemSelectionChanged, this, &WellPanel::onSelectionChanged);
  connect(tblWells_, &QTableWidget::cellDoubleClicked, this, &WellPanel::onEditWell);
}

void WellPanel::refreshTable() const {
  tblWells_->setRowCount(0);

  auto& wellData = Module::ProjectManager::instance().wellData();
  const auto& wells = wellData.getAllWells();
  noWellsLabel_->setVisible(wells.empty());
  tblWells_->setVisible(!wells.empty());
  // The first well is the next setup step: make the empty-list action obvious
  btnAdd_->setText(wells.empty() ? tr("Add well") : tr("Add"));
  Theme::setRole(btnAdd_, wells.empty() ? "primary" : "");

  for (size_t i = 0; i < wells.size(); ++i) {
    const auto& well = wells[i];
    int row = tblWells_->rowCount();
    tblWells_->insertRow(row);

    // Column 0: Name (auto-generate if empty)
    QString name = well.name().empty()
                     ? QString("Well%1").arg(i + 1)
                     : QString::fromStdString(well.name());
    tblWells_->setItem(row, 0, new QTableWidgetItem(name));

    // Column 1: Location (x, y, z) where z is elevation
    QString coordStr = QString("(%1, %2, %3)")
                       .arg(well.x(), 0, 'f', 1)
                       .arg(well.y(), 0, 'f', 1)
                       .arg(well.z(), 0, 'f', 1);
    tblWells_->setItem(row, 1, new QTableWidgetItem(coordStr));

    // Store well ID for later retrieval
    tblWells_->item(row, 0)->setData(Qt::UserRole, well.id());
  }
}

void WellPanel::onAddWell() {
  showEditDialog(-1); // -1 means "add new"
}

void WellPanel::onEditWell() {
  auto items = tblWells_->selectedItems();
  if (items.isEmpty())
    return;

  int wellId = tblWells_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
  showEditDialog(wellId);
}

void WellPanel::showEditDialog(const int wellId) {
  auto& wellData = Module::ProjectManager::instance().wellData();

  // Get existing well data if editing
  Model::WellDefinition existingWell;
  bool isEdit = wellId >= 0;
  if (isEdit) {
    auto* well = wellData.getWell(wellId);
    if (!well)
      return;
    existingWell = *well;
  }

  QDialog dialog(this);
  dialog.setWindowTitle(isEdit ? "Edit Well" : "Add Well");
  dialog.setMinimumWidth(350);

  auto* layout = new QFormLayout(&dialog);

  // Name (optional - auto-generated if empty)
  auto* txtName = new QLineEdit(&dialog);
  if (isEdit && !existingWell.name().empty()) {
    txtName->setText(QString::fromStdString(existingWell.name()));
  } else if (!isEdit) {
    // Auto-generate well name for new wells
    int nextNum = wellData.wellCount() + 1;
    txtName->setText(QString("Well%1").arg(nextNum));
  }
  txtName->setPlaceholderText("Well name (auto-generated if empty)");
  layout->addRow("Name:", txtName);

  // X Coordinate
  auto* spnX = new QDoubleSpinBox(&dialog);
  spnX->setRange(-100000, 100000);
  spnX->setDecimals(2);
  spnX->setValue(isEdit ? existingWell.x() : 0.0);
  layout->addRow("X Coordinate:", spnX);

  // Y Coordinate
  auto* spnY = new QDoubleSpinBox(&dialog);
  spnY->setRange(-100000, 100000);
  spnY->setDecimals(2);
  spnY->setValue(isEdit ? existingWell.y() : 0.0);
  layout->addRow("Y Coordinate:", spnY);

  // Z Coordinate (Elevation)
  auto* spnZ = new QDoubleSpinBox(&dialog);
  spnZ->setRange(-1000, 10000);
  spnZ->setDecimals(2);
  spnZ->setValue(isEdit ? existingWell.z() : 0.0);
  layout->addRow("Elevation:", spnZ);
  // Buttons
  auto* buttonBox = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  Theme::setRole(buttonBox->button(QDialogButtonBox::Ok), "primary");
  connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  layout->addRow(buttonBox);

  if (dialog.exec() == QDialog::Accepted) {
    Model::WellDefinition well;
    well.setName(txtName->text().trimmed().toStdString());
    well.setX(spnX->value());
    well.setY(spnY->value());
    well.setZ(spnZ->value());

    if (!well.isValid()) {
      QMessageBox::warning(this, "Invalid Data",
                           QString::fromStdString(well.validationMessage()));
      return;
    }

    if (isEdit) {
      well.setId(wellId); // Preserve ID
      Module::ProjectManager::instance().updateWell(wellId, well);
    } else {
      Module::ProjectManager::instance().addWell(well);

      // Refresh the table to show the new/updated well
      refreshTable();
    }
  }
}

void WellPanel::onRemoveWell() {
  auto items = tblWells_->selectedItems();
  if (items.isEmpty())
    return;

  int wellId = tblWells_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();

  QString wellName = tblWells_->item(items.first()->row(), 0)->text();

  auto reply = QMessageBox::question(this, "Delete Well",
                                     QString("Delete well '%1'?\n\n"
                                         "This will also remove all stress assignments for this well.")
                                     .arg(wellName),
                                     QMessageBox::Yes | QMessageBox::No);

  if (reply == QMessageBox::Yes) {
    Module::ProjectManager::instance().removeWell(wellId);
    refreshTable();

  }
}

void WellPanel::onImportWells() {
  QString filename = QFileDialog::getOpenFileName(this,
                                                  "Import Wells from CSV",
                                                  QString(),
                                                  "CSV Files (*.csv);;All Files (*)");

  if (filename.isEmpty())
    return;

  if (Module::ProjectManager::instance().wellData().wellCount() > 0 &&
      QMessageBox::question(this, "Import Wells",
                            "Importing replaces all wells and clears their stress assignments "
                            "and the undo history.\n\nContinue?",
                            QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
    return;

  std::string errorMsg;
  if (Module::ProjectManager::instance().importWellsFromCSV(filename.toStdString(), errorMsg)) {
    refreshTable();

    QMessageBox::information(this, "Import Successful",
                             QString("Imported %1 wells from:\n%2")
                             .arg(tblWells_->rowCount())
                             .arg(filename));
  } else {
    QMessageBox::warning(this, "Import Failed",
                         QString("Failed to import wells:\n%1").arg(QString::fromStdString(errorMsg)));
  }
}

void WellPanel::onExportWells() {
  if (tblWells_->rowCount() == 0) {
    QMessageBox::information(this, "No Wells",
                             "No wells to export.");
    return;
  }

  QString filename = QFileDialog::getSaveFileName(this,
                                                  "Export Wells to CSV",
                                                  "wells.csv",
                                                  "CSV Files (*.csv);;All Files (*)");

  if (filename.isEmpty())
    return;

  std::string errorMsg;
  if (Module::ProjectManager::instance().exportWellsToCSV(filename.toStdString(), errorMsg)) {
    QMessageBox::information(this, "Export Successful",
                             QString("Exported %1 wells to:\n%2")
                             .arg(tblWells_->rowCount())
                             .arg(filename));
  } else {
    QMessageBox::warning(this, "Export Failed",
                         QString("Failed to export wells:\n%1").arg(QString::fromStdString(errorMsg)));
  }
}

void WellPanel::onSelectionChanged() const {
  auto items = tblWells_->selectedItems();
  bool hasSelection = !items.isEmpty();

  btnEdit_->setEnabled(hasSelection);
  btnRemove_->setEnabled(hasSelection);
}
