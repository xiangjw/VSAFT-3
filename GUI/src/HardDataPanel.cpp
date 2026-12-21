#include "HardDataPanel.h"
#include <QGroupBox>
#include <iterator>
#include <memory>
#include "ThemeLoader.h"
#include "ProjectManager.h"
#include "ProjectRefreshNotifier.h"
#include "ModelSettings.h"
#include "HydroProperties.h"
#include "HardData.h"
#include <QHBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QTextEdit>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QDialog>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QScrollArea>

HardDataPanel::HardDataPanel(QWidget* parent, ProjectRefreshNotifier* refreshNotifier) : QWidget(parent) {
  setupUI();
  refreshTable();
  if (refreshNotifier) {
    connect(refreshNotifier, &ProjectRefreshNotifier::ready, this, &HardDataPanel::refreshFromProject);
  }
}

void HardDataPanel::refreshFromProject() {
  refreshTable();
  updateVisibility();
}

void HardDataPanel::setupUI() {
  auto* outerLayout = new QVBoxLayout(this);
  outerLayout->setContentsMargins(0, 0, 0, 0);
  auto* group = new QGroupBox(tr("Hard Data"), this);
  outerLayout->addWidget(group);
  auto* layout = new QVBoxLayout(group);
  layout->setSpacing(4);

  // ✅ FIXED: Table with only 2 columns (Loc, Props)
  tblHardData_ = new QTableWidget(this);
  tblHardData_->setMaximumHeight(120);
  tblHardData_->setColumnCount(2); // ✅ CHANGED: 3 → 2
  tblHardData_->setHorizontalHeaderLabels({"Location", "Properties"}); // ✅ CHANGED
  tblHardData_->setSelectionBehavior(QAbstractItemView::SelectRows);
  tblHardData_->setSelectionMode(QAbstractItemView::SingleSelection);
  tblHardData_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  tblHardData_->horizontalHeader()->setStretchLastSection(true);
  tblHardData_->setAlternatingRowColors(true);
  tblHardData_->verticalHeader()->setVisible(false);
  tblHardData_->setColumnWidth(0, 80); // ✅ Wider for location
  tblHardData_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  tblHardData_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
  layout->addWidget(tblHardData_);

  // Buttons - TWO LINES
  auto* btnLayout1 = new QHBoxLayout();
  btnLayout1->setSpacing(Theme::sidebarFieldSpacing);

  btnAdd_ = new QPushButton("Add", this);
  btnEdit_ = new QPushButton("Edit", this);
  btnRemove_ = new QPushButton("Delete", this);

  btnEdit_->setEnabled(false);
  btnRemove_->setEnabled(false);

  btnLayout1->addWidget(btnAdd_, 1);
  btnLayout1->addWidget(btnEdit_, 1);
  btnLayout1->addWidget(btnRemove_, 1);

  layout->addLayout(btnLayout1);

  // Line 2: Import, Export
  auto* btnLayout2 = new QHBoxLayout();
  btnLayout2->setSpacing(Theme::sidebarFieldSpacing);

  btnImport_ = new QPushButton("Import", this);
  btnExport_ = new QPushButton("Export", this);

  btnLayout2->addWidget(btnImport_, 1);
  btnLayout2->addWidget(btnExport_, 1);

  layout->addLayout(btnLayout2);


  layout->addStretch();

  // Connect signals
  connect(btnAdd_, &QPushButton::clicked, this, &HardDataPanel::onAddPoint);
  connect(btnEdit_, &QPushButton::clicked, this, &HardDataPanel::onEditPoint);
  connect(btnRemove_, &QPushButton::clicked, this, &HardDataPanel::onRemovePoint);
  connect(btnImport_, &QPushButton::clicked, this, &HardDataPanel::onImportCSV);
  connect(btnExport_, &QPushButton::clicked, this, &HardDataPanel::onExportCSV);
  connect(tblHardData_, &QTableWidget::itemSelectionChanged, this, &HardDataPanel::onSelectionChanged);
  connect(tblHardData_, &QTableWidget::cellDoubleClicked, this, &HardDataPanel::onEditPoint);
}

void HardDataPanel::refreshTable() const {
  tblHardData_->setRowCount(0);

  auto& hardData = Module::ProjectManager::instance().hardData();
  const auto& points = hardData.getAllDataPoints();

  for (size_t i = 0; i < points.size(); ++i) {
    const auto& point = points[i];
    int row = tblHardData_->rowCount();
    tblHardData_->insertRow(row);

    // ✅ Column 0: Location (X, Y, Z)
    QString locStr = QString("(%1, %2, %3)")
                     .arg(point.x, 0, 'f', 1)
                     .arg(point.y, 0, 'f', 1)
                     .arg(point.z, 0, 'f', 1);
    tblHardData_->setItem(row, 0, new QTableWidgetItem(locStr));

    // ✅ Column 1: Property abbreviations (e.g., "Kx, Ky, n")
    // Abbreviations in HydroProperty enum order.
    static const char* const kAbbreviations[] = {
      "Kx", "Ky", "Kz", "n", "Ss", "αX", "βX", "αY", "βY", "αZ", "βZ",
      "αM", "βM", "θs", "θr", "αL", "αT", "D", "ρb", "Kd"};
    static_assert(std::size(kAbbreviations) == Model::HYDRO_PROPERTY_COUNT);
    QStringList measured;
    for (const auto property : Model::allHydroProperties())
      if (point.value(property).has_value()) measured << kAbbreviations[static_cast<int>(property)];

    QString propsStr = measured.isEmpty() ? "(none)" : measured.join(", ");
    tblHardData_->setItem(row, 1, new QTableWidgetItem(propsStr));

    // Store index in first column
    tblHardData_->item(row, 0)->setData(Qt::UserRole, static_cast<int>(i));
  }
}

void HardDataPanel::onAddPoint() {
  showEditDialog(-1); // -1 means "add new"
}

void HardDataPanel::onEditPoint() {
  auto items = tblHardData_->selectedItems();
  if (items.isEmpty())
    return;

  int index = tblHardData_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
  showEditDialog(index);
}

void HardDataPanel::showEditDialog(const int index) {
  auto& settings = Module::ProjectManager::instance().modelSettings();
  bool hasTransport = settings.hasTransport();

  // Get existing data if editing
  Model::HardDataPoint existingPoint;
  bool isEdit = index >= 0;
  if (isEdit) {
    auto* point = Module::ProjectManager::instance().hardData().getDataPoint(index);
    if (!point)
      return;
    existingPoint = *point;
  }

  QDialog dialog(this);
  dialog.setWindowTitle(isEdit ? "Edit Hard Data Point" : "Add Hard Data Point");
  dialog.resize(450, 600);

  auto* layout = new QVBoxLayout(&dialog);
  auto* scrollArea = new QScrollArea(&dialog);
  scrollArea->setWidgetResizable(true);

  auto* contentWidget = new QWidget();
  auto* formLayout = new QFormLayout(contentWidget);

  // === Location ===
  formLayout->addRow(new QLabel("<b>Location:</b>", &dialog));

  auto* spnX = new QDoubleSpinBox(&dialog);
  spnX->setObjectName("coordinateX");
  spnX->setRange(-100000, 100000);
  spnX->setDecimals(2);
  spnX->setValue(isEdit ? existingPoint.x : 0.0);
  formLayout->addRow("X Coordinate:", spnX);

  auto* spnY = new QDoubleSpinBox(&dialog);
  spnY->setRange(-100000, 100000);
  spnY->setDecimals(2);
  spnY->setValue(isEdit ? existingPoint.y : 0.0);
  formLayout->addRow("Y Coordinate:", spnY);

  auto* spnZ = new QDoubleSpinBox(&dialog);
  spnZ->setRange(-1000, 1000);
  spnZ->setDecimals(2);
  spnZ->setValue(isEdit ? existingPoint.z : 0.0);
  formLayout->addRow("Z Coordinate:", spnZ);

  // Set once the user changes a spin box, by typing or by stepping. Comparing values cannot tell a
  // changed value from an untouched one when the typed text equals what is shown, and valueChanged does
  // not fire for that case. Stepping (arrows, keys, wheel) sets the spin box without emitting textChanged
  // on its editor, so valueChanged covers it. textChanged fires on typing but not on focus alone.
  auto trackEdits = [&dialog](QDoubleSpinBox* spin) {
    auto edited = std::make_shared<bool>(false);
    auto markEdited = [edited] { *edited = true; };
    // lineEdit() is protected in Qt; the spin box's editor is its child.
    QObject::connect(spin->findChild<QLineEdit*>(), &QLineEdit::textChanged, &dialog, markEdited);
    QObject::connect(spin, &QDoubleSpinBox::valueChanged, &dialog, markEdited);
    return edited;
  };
  const auto xEdited = trackEdits(spnX);
  const auto yEdited = trackEdits(spnY);
  const auto zEdited = trackEdits(spnZ);

  formLayout->addRow(new QLabel("<b>Hydraulic Properties:</b><br><i>(Check measured properties)</i>", &dialog));

  // ✅ ALL 20 PROPERTIES with checkboxes
  struct PropertyWidget {
    QCheckBox* checkbox;
    QDoubleSpinBox* spinbox;
    Model::HydroProperty property;
    std::shared_ptr<bool> edited;
  };

  std::vector<PropertyWidget> propertyWidgets;

  const Model::HydroPropertySet catalogueDefaults;
  auto addProperty = [&](const Model::HydroProperty prop, const QString& label,
                         const double min, const double max, const int decimals) {
    const std::optional<double> existingValue = existingPoint.value(prop);
    auto* chk = new QCheckBox("Measured", &dialog);
    auto* spn = new QDoubleSpinBox(&dialog);
    spn->setObjectName(QString("property%1").arg(static_cast<int>(prop)));
    spn->setRange(min, max);
    spn->setDecimals(decimals);
    spn->setValue(existingValue.value_or(catalogueDefaults[prop].mean));
    spn->setEnabled(existingValue.has_value());
    chk->setChecked(existingValue.has_value());

    connect(chk, &QCheckBox::toggled, spn, &QDoubleSpinBox::setEnabled);

    auto* layout = new QHBoxLayout();
    layout->addWidget(chk);
    layout->addWidget(spn);
    formLayout->addRow(label, layout);

    propertyWidgets.push_back({chk, spn, prop, trackEdits(spn)});
  };

  // Saturated flow properties (0-4)
  addProperty(Model::HydroProperty::Kx, "Kx:", 1e-12, 1e6, 6);
  addProperty(Model::HydroProperty::Ky, "Ky:", 1e-12, 1e6, 6);
  addProperty(Model::HydroProperty::Kz, "Kz:", 1e-12, 1e6, 6);
  addProperty(Model::HydroProperty::Porosity, "Porosity:", 0.0, 1.0, 3);
  addProperty(Model::HydroProperty::Ss, "Specific Storage:", 1e-12, 1.0, 6);

  // Relative conductivity parameters (5-10)
  formLayout->addRow(new QLabel("<i>Van Genuchten Parameters:</i>", &dialog));
  addProperty(Model::HydroProperty::AlphaX, "Alpha X:", 0.0, 100.0, 4);
  addProperty(Model::HydroProperty::BetaX, "Beta X:", 0.0, 100.0, 4);
  addProperty(Model::HydroProperty::AlphaY, "Alpha Y:", 0.0, 100.0, 4);
  addProperty(Model::HydroProperty::BetaY, "Beta Y:", 0.0, 100.0, 4);
  addProperty(Model::HydroProperty::AlphaZ, "Alpha Z:", 0.0, 100.0, 4);
  addProperty(Model::HydroProperty::BetaZ, "Beta Z:", 0.0, 100.0, 4);

  // Moisture release curve parameters (11-14)
  formLayout->addRow(new QLabel("<i>Moisture Content:</i>", &dialog));
  addProperty(Model::HydroProperty::AlphaM, "Alpha M:", 0.0, 100.0, 4);
  addProperty(Model::HydroProperty::BetaM, "Beta M:", 1.0, 10.0, 4);
  addProperty(Model::HydroProperty::SaturatedContent, "Saturated Content:", 0.0, 1.0, 3);
  addProperty(Model::HydroProperty::ResidualContent, "Residual Content:", 0.0, 1.0, 3);

  // ✅ Transport parameters (15-19) - ONLY if simulation has transport
  if (hasTransport) {
    formLayout->addRow(new QLabel("<i>Transport Properties:</i>", &dialog));
    addProperty(Model::HydroProperty::Longitudinal, "Longitudinal Dispersivity:", 0.0, 1000.0, 3);
    addProperty(Model::HydroProperty::Transverse, "Transverse Dispersivity:", 0.0, 1000.0, 3);
    addProperty(Model::HydroProperty::Diffusion, "Diffusion Coeff:", 0.0, 1e-6, 10);
    addProperty(Model::HydroProperty::BulkDensity, "Bulk Density:", 1000.0, 3000.0, 1);
    addProperty(Model::HydroProperty::DistributionCoef, "Distribution Coeff:", 0.0, 100.0, 6);
  }

  scrollArea->setWidget(contentWidget);
  layout->addWidget(scrollArea);

  // Buttons
  auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  Theme::setRole(buttonBox->button(QDialogButtonBox::Ok), "primary");
  connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  layout->addWidget(buttonBox);

  if (dialog.exec() == QDialog::Accepted) {
    // Start from the existing point so properties the dialog does not show (transport, when the
    // simulation has none) are kept.
    // A spin box the user did not change keeps the stored value, which it may have rounded or clamped.
    Model::HardDataPoint point = existingPoint;
    if (*xEdited) point.x = spnX->value();
    if (*yEdited) point.y = spnY->value();
    if (*zEdited) point.z = spnZ->value();

    for (const auto& pw : propertyWidgets) {
      auto& stored = point.value(pw.property);
      if (!pw.checkbox->isChecked())
        stored.reset();
      else if (!stored || *pw.edited)
        stored = pw.spinbox->value();
    }

    if (!point.isValid()) {
      QMessageBox::warning(this, "Invalid Data",
                           QString::fromStdString(point.validationMessage()));
      return;
    }

    const bool saved = isEdit
        ? Module::ProjectManager::instance().updateHardDataPoint(index, point)
        : Module::ProjectManager::instance().addHardDataPoint(point) >= 0;
    if (!saved) {
      QMessageBox::warning(this, "Invalid Data", "The data point could not be saved.");
      return;
    }

  }
}

void HardDataPanel::onRemovePoint() {
  auto items = tblHardData_->selectedItems();
  if (items.isEmpty())
    return;

  int index = tblHardData_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();

  auto reply = QMessageBox::question(this, "Delete Point",
                                     "Delete this hard data point?",
                                     QMessageBox::Yes | QMessageBox::No);

  if (reply == QMessageBox::Yes) {
    const bool removed = Module::ProjectManager::instance().removeHardDataPoint(index);
    if (!removed) refreshTable(); // no model signal when a stale index is refused
  }
}

void HardDataPanel::onImportCSV() {
  QString filename = QFileDialog::getOpenFileName(this,
                                                  "Import Hard Data from CSV",
                                                  QString(),
                                                  "CSV Files (*.csv);;All Files (*)");

  if (filename.isEmpty())
    return;

  std::string errorMsg;
  if (Module::ProjectManager::instance().importHardDataFromCSV(filename.toStdString(), errorMsg)) {
    QMessageBox::information(this, "Import Successful",
                             QString("Imported %1 data points").arg(tblHardData_->rowCount()));
  } else {
    QMessageBox::warning(this, "Import Failed",
                         QString::fromStdString(errorMsg));
  }
}

void HardDataPanel::onExportCSV() {
  QString filename = QFileDialog::getSaveFileName(this,
                                                  "Export Hard Data to CSV",
                                                  "hard_data.csv",
                                                  "CSV Files (*.csv);;All Files (*)");

  if (filename.isEmpty())
    return;

  std::string errorMsg;
  if (Module::ProjectManager::instance().exportHardDataToCSV(filename.toStdString(), errorMsg)) {
    QMessageBox::information(this, "Export Successful",
                             "Hard data exported successfully");
  } else {
    QMessageBox::warning(this, "Export Failed",
                         QString::fromStdString(errorMsg));
  }
}

void HardDataPanel::onSelectionChanged() const {
  auto items = tblHardData_->selectedItems();
  bool has = !items.isEmpty();

  btnEdit_->setEnabled(has);
  btnRemove_->setEnabled(has);

}

void HardDataPanel::updateVisibility() {
  auto& settings = Module::ProjectManager::instance().modelSettings();

  // ✅ Get model type from ModelSettings
  bool isInverse = settings.isInverse(); // or: settings.modelType() == Model::ModelSettings::ModelType::Inverse
  this->setVisible(isInverse);
}
