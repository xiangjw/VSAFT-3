#include "HardDataPanel.h"
#include "ProjectManager.h"
#include "HardData.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QTextEdit>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QGroupBox>
#include <QScrollArea>  

HardDataPanel::HardDataPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    refreshTable();
}

void HardDataPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    
    auto* infoLabel = new QLabel(
        "<b>Hard Data</b><br>"
        "<i>Known hydraulic properties measurement.</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // ✅ FIXED: Table with only 2 columns (Loc, Props)
    tblHardData_ = new QTableWidget(this);
    tblHardData_->setColumnCount(2);  // ✅ CHANGED: 3 → 2
    tblHardData_->setHorizontalHeaderLabels({"Location", "Properties"});  // ✅ CHANGED
    tblHardData_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblHardData_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblHardData_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblHardData_->horizontalHeader()->setStretchLastSection(true);
    tblHardData_->setAlternatingRowColors(true);
    tblHardData_->verticalHeader()->setVisible(false);
    tblHardData_->setColumnWidth(0, 80);  // ✅ Wider for location
    tblHardData_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tblHardData_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    layout->addWidget(tblHardData_);
    
    // Buttons - TWO LINES
    auto* btnLayout1 = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add", this);
    btnEdit_ = new QPushButton("Edit", this);
    btnRemove_ = new QPushButton("Remove", this);
    
    btnEdit_->setEnabled(false);
    btnRemove_->setEnabled(false);
    
    btnLayout1->addWidget(btnAdd_);
    btnLayout1->addWidget(btnEdit_);
    btnLayout1->addWidget(btnRemove_);
    btnLayout1->addStretch();
    
    layout->addLayout(btnLayout1);
    
    // Line 2: Import, Export
    auto* btnLayout2 = new QHBoxLayout();
    
    btnImport_ = new QPushButton("Import", this);
    btnExport_ = new QPushButton("Export", this);
    
    btnLayout2->addWidget(btnImport_);
    btnLayout2->addWidget(btnExport_);
    btnLayout2->addStretch();
    
    layout->addLayout(btnLayout2);
    
    // ✅ REMOVED: txtInfo_ panel (no longer needed)
    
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

void HardDataPanel::refreshTable() {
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
        QStringList measured;
        if (point.hydraulicConductivityX.has_value()) measured << "Kx";
        if (point.hydraulicConductivityY.has_value()) measured << "Ky";
        if (point.hydraulicConductivityZ.has_value()) measured << "Kz";
        if (point.porosity.has_value()) measured << "n";
        if (point.specificStorage.has_value()) measured << "Ss";
        
        if (point.alphaX.has_value()) measured << "αX";
        if (point.betaX.has_value()) measured << "βX";
        if (point.alphaY.has_value()) measured << "αY";
        if (point.betaY.has_value()) measured << "βY";
        if (point.alphaZ.has_value()) measured << "αZ";
        if (point.betaZ.has_value()) measured << "βZ";
        
        if (point.alphaM.has_value()) measured << "αM";
        if (point.betaM.has_value()) measured << "βM";
        if (point.saturatedContent.has_value()) measured << "θs";
        if (point.residualContent.has_value()) measured << "θr";
        
        if (point.longitudinalDispersivity.has_value()) measured << "αL";
        if (point.transverseDispersivity.has_value()) measured << "αT";
        if (point.diffusionCoefficient.has_value()) measured << "D";
        if (point.bulkDensity.has_value()) measured << "ρb";
        if (point.distributionCoefficient.has_value()) measured << "Kd";
        
        QString propsStr = measured.isEmpty() ? "(none)" : measured.join(", ");
        tblHardData_->setItem(row, 1, new QTableWidgetItem(propsStr));
        
        // Store index in first column
        tblHardData_->item(row, 0)->setData(Qt::UserRole, static_cast<int>(i));
    }
}

void HardDataPanel::onAddPoint() {
    showEditDialog(-1);  // -1 means "add new"
}

void HardDataPanel::onEditPoint() {
    auto items = tblHardData_->selectedItems();
    if (items.isEmpty()) return;
    
    int index = tblHardData_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    showEditDialog(index);
}

void HardDataPanel::showEditDialog(int index) {
    auto& settings = Module::ProjectManager::instance().modelSettings();
    bool hasTransport = settings.hasTransport();
    
    // Get existing data if editing
    Model::HardDataPoint existingPoint;
    bool isEdit = (index >= 0);
    if (isEdit) {
        auto* point = Module::ProjectManager::instance().hardData().getDataPoint(index);
        if (!point) return;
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
    
    formLayout->addRow(new QLabel("<b>Hydraulic Properties:</b><br><i>(Check measured properties)</i>", &dialog));
    
    // ✅ ALL 20 PROPERTIES with checkboxes
    struct PropertyWidget {
        QCheckBox* checkbox;
        QDoubleSpinBox* spinbox;
        Model::HydroProperty property;
    };
    
    std::vector<PropertyWidget> propertyWidgets;
    
    auto addProperty = [&](Model::HydroProperty prop, const QString& label, 
                          double min, double max, double defaultVal, int decimals,
                          std::optional<double> existingValue) {
        auto* chk = new QCheckBox("Measured", &dialog);
        auto* spn = new QDoubleSpinBox(&dialog);
        spn->setRange(min, max);
        spn->setDecimals(decimals);
        spn->setValue(existingValue.value_or(defaultVal));
        spn->setEnabled(existingValue.has_value());
        chk->setChecked(existingValue.has_value());
        
        connect(chk, &QCheckBox::toggled, spn, &QDoubleSpinBox::setEnabled);
        
        auto* layout = new QHBoxLayout();
        layout->addWidget(chk);
        layout->addWidget(spn);
        formLayout->addRow(label, layout);
        
        propertyWidgets.push_back({chk, spn, prop});
    };
    
    // Saturated flow properties (0-4)
    addProperty(Model::HydroProperty::Kx, "Kx:", 
                1e-12, 1e6, 1e-5, 6, 
                isEdit ? existingPoint.hydraulicConductivityX : std::nullopt);  // ✅ FIXED
    addProperty(Model::HydroProperty::Ky, "Ky:", 
                1e-12, 1e6, 1e-5, 6, 
                isEdit ? existingPoint.hydraulicConductivityY : std::nullopt);  // ✅ FIXED
    addProperty(Model::HydroProperty::Kz, "Kz:", 
                1e-12, 1e6, 1e-5, 6, 
                isEdit ? existingPoint.hydraulicConductivityZ : std::nullopt);  // ✅ FIXED
    addProperty(Model::HydroProperty::Porosity, "Porosity:", 
                0.0, 1.0, 0.3, 3,
                isEdit ? existingPoint.porosity : std::nullopt);
    addProperty(Model::HydroProperty::Ss, "Specific Storage:", 
                1e-12, 1.0, 1e-5, 6,
                isEdit ? existingPoint.specificStorage : std::nullopt);
    
    // Relative conductivity parameters (5-10)
    formLayout->addRow(new QLabel("<i>Van Genuchten Parameters:</i>", &dialog));
    addProperty(Model::HydroProperty::AlphaX, "Alpha X:", 0.0, 100.0, 1.0, 4, std::nullopt);
    addProperty(Model::HydroProperty::BetaX, "Beta X:", 0.0, 100.0, 1.0, 4, std::nullopt);
    addProperty(Model::HydroProperty::AlphaY, "Alpha Y:", 0.0, 100.0, 1.0, 4, std::nullopt);
    addProperty(Model::HydroProperty::BetaY, "Beta Y:", 0.0, 100.0, 1.0, 4, std::nullopt);
    addProperty(Model::HydroProperty::AlphaZ, "Alpha Z:", 0.0, 100.0, 1.0, 4, std::nullopt);
    addProperty(Model::HydroProperty::BetaZ, "Beta Z:", 0.0, 100.0, 1.0, 4, std::nullopt);
    
    // Moisture release curve parameters (11-14)
    formLayout->addRow(new QLabel("<i>Moisture Content:</i>", &dialog));
    addProperty(Model::HydroProperty::AlphaM, "Alpha M:", 0.0, 100.0, 1.0, 4, std::nullopt);
    addProperty(Model::HydroProperty::BetaM, "Beta M:", 1.0, 10.0, 2.0, 4, std::nullopt);
    addProperty(Model::HydroProperty::SaturatedContent, "Saturated Content:", 0.0, 1.0, 0.4, 3, std::nullopt);
    addProperty(Model::HydroProperty::ResidualContent, "Residual Content:", 0.0, 1.0, 0.05, 3, std::nullopt);
    
    // ✅ Transport parameters (15-19) - ONLY if simulation has transport
    if (hasTransport) {
        formLayout->addRow(new QLabel("<i>Transport Properties:</i>", &dialog));
        addProperty(Model::HydroProperty::Longitudinal, "Longitudinal Dispersivity:", 
                    0.0, 1000.0, 1.0, 3, std::nullopt);
        addProperty(Model::HydroProperty::Transverse, "Transverse Dispersivity:", 
                    0.0, 1000.0, 0.1, 3, std::nullopt);
        addProperty(Model::HydroProperty::Diffusion, "Diffusion Coeff:", 
                    0.0, 1e-6, 1e-9, 10, std::nullopt);
        addProperty(Model::HydroProperty::BulkDensity, "Bulk Density:", 
                    1000.0, 3000.0, 2650.0, 1, std::nullopt);
        addProperty(Model::HydroProperty::DistributionCoef, "Distribution Coeff:", 
                    0.0, 100.0, 0.0, 6, std::nullopt);
    }
    
    scrollArea->setWidget(contentWidget);
    layout->addWidget(scrollArea);
    
    // Buttons
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttonBox);
    
    if (dialog.exec() == QDialog::Accepted) {
        Model::HardDataPoint point;
        point.x = spnX->value();
        point.y = spnY->value();
        point.z = spnZ->value();
        
        // ✅ Set all measured properties
        for (const auto& pw : propertyWidgets) {
            if (pw.checkbox->isChecked()) {
                double value = pw.spinbox->value();
                
                // Map to HardDataPoint fields
                switch (pw.property) {
                    // Saturated flow (0-4)
                    case Model::HydroProperty::Kx:
                        point.hydraulicConductivityX = value;
                        break;
                    case Model::HydroProperty::Ky:
                        point.hydraulicConductivityY = value;
                        break;
                    case Model::HydroProperty::Kz:
                        point.hydraulicConductivityZ = value;
                        break;
                    case Model::HydroProperty::Porosity:
                        point.porosity = value;
                        break;
                    case Model::HydroProperty::Ss:
                        point.specificStorage = value;
                        break;
                    
                    // Relative conductivity (5-10)
                    case Model::HydroProperty::AlphaX:
                        point.alphaX = value;
                        break;
                    case Model::HydroProperty::BetaX:
                        point.betaX = value;
                        break;
                    case Model::HydroProperty::AlphaY:
                        point.alphaY = value;
                        break;
                    case Model::HydroProperty::BetaY:
                        point.betaY = value;
                        break;
                    case Model::HydroProperty::AlphaZ:
                        point.alphaZ = value;
                        break;
                    case Model::HydroProperty::BetaZ:
                        point.betaZ = value;
                        break;
                    
                    // Moisture release (11-14)
                    case Model::HydroProperty::AlphaM:
                        point.alphaM = value;
                        break;
                    case Model::HydroProperty::BetaM:
                        point.betaM = value;
                        break;
                    case Model::HydroProperty::SaturatedContent:
                        point.saturatedContent = value;
                        break;
                    case Model::HydroProperty::ResidualContent:
                        point.residualContent = value;
                        break;
                    
                    // Transport (15-19)
                    case Model::HydroProperty::Longitudinal:
                        point.longitudinalDispersivity = value;
                        break;
                    case Model::HydroProperty::Transverse:
                        point.transverseDispersivity = value;
                        break;
                    case Model::HydroProperty::Diffusion:
                        point.diffusionCoefficient = value;
                        break;
                    case Model::HydroProperty::BulkDensity:
                        point.bulkDensity = value;
                        break;
                    case Model::HydroProperty::DistributionCoef:
                        point.distributionCoefficient = value;
                        break;
                    
                    default:
                        break;
                }
            }
        }
        
        if (!point.isValid()) {
            QMessageBox::warning(this, "Invalid Data",
                QString::fromStdString(point.validationMessage()));
            return;
        }
        
        if (isEdit) {
            Module::ProjectManager::instance().updateHardDataPoint(index, point);
        } else {
            Module::ProjectManager::instance().addHardDataPoint(point);
        }
        
        refreshTable();
        emit signalHardDataChanged();
    }
}

void HardDataPanel::onRemovePoint() {
    auto items = tblHardData_->selectedItems();
    if (items.isEmpty()) return;
    
    int index = tblHardData_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    
    auto reply = QMessageBox::question(this, "Remove Point",
        "Remove this hard data point?",
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        Module::ProjectManager::instance().removeHardDataPoint(index);
        refreshTable();
        emit signalHardDataChanged();
    }
}

void HardDataPanel::onImportCSV() {
    QString filename = QFileDialog::getOpenFileName(this,
        "Import Hard Data from CSV",
        QString(),
        "CSV Files (*.csv);;All Files (*)");
    
    if (filename.isEmpty()) return;
    
    std::string errorMsg;
    if (Module::ProjectManager::instance().importHardDataFromCSV(filename.toStdString(), errorMsg)) {
        refreshTable();
        emit signalHardDataChanged();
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
    
    if (filename.isEmpty()) return;
    
    std::string errorMsg;
    if (Module::ProjectManager::instance().exportHardDataToCSV(filename.toStdString(), errorMsg)) {
        QMessageBox::information(this, "Export Successful",
            "Hard data exported successfully");
    } else {
        QMessageBox::warning(this, "Export Failed",
            QString::fromStdString(errorMsg));
    }
}

void HardDataPanel::onSelectionChanged() {
    auto items = tblHardData_->selectedItems();
    bool has = !items.isEmpty();
    
    btnEdit_->setEnabled(has);
    btnRemove_->setEnabled(has);
    
    // ✅ REMOVED: No info panel to update
}

void HardDataPanel::updateVisibility() {
  auto& settings = Module::ProjectManager::instance().modelSettings();
    
    // ✅ Get model type from ModelSettings
    bool isInverse = settings.isInverse();  // or: settings.modelType() == Model::ModelSettings::ModelType::Inverse
    this->setVisible(isInverse);
    
    if (isInverse) {
        updatePropertyComboBoxes();
    }
}

void HardDataPanel::updatePropertyComboBoxes() {
    auto& settings = Module::ProjectManager::instance().modelSettings();
    
    // ✅ Get transport capability from ModelSettings
    bool hasTransport = settings.hasTransport();
    
    // Build list of available properties
    availableProperties_.clear();
    
    // Always include saturated flow properties (0-4)
    availableProperties_.push_back(Model::HydroProperty::Kx);
    availableProperties_.push_back(Model::HydroProperty::Ky);
    availableProperties_.push_back(Model::HydroProperty::Kz);
    availableProperties_.push_back(Model::HydroProperty::Porosity);
    availableProperties_.push_back(Model::HydroProperty::Ss);
    
    // Always include relative conductivity parameters (5-10)
    availableProperties_.push_back(Model::HydroProperty::AlphaX);
    availableProperties_.push_back(Model::HydroProperty::BetaX);
    availableProperties_.push_back(Model::HydroProperty::AlphaY);
    availableProperties_.push_back(Model::HydroProperty::BetaY);
    availableProperties_.push_back(Model::HydroProperty::AlphaZ);
    availableProperties_.push_back(Model::HydroProperty::BetaZ);
    
    // Always include moisture release curve parameters (11-14)
    availableProperties_.push_back(Model::HydroProperty::AlphaM);
    availableProperties_.push_back(Model::HydroProperty::BetaM);
    availableProperties_.push_back(Model::HydroProperty::SaturatedContent);
    availableProperties_.push_back(Model::HydroProperty::ResidualContent);
    
    // ✅ Only include transport parameters (15-19) if simulation has transport
    if (hasTransport) {
        availableProperties_.push_back(Model::HydroProperty::Longitudinal);
        availableProperties_.push_back(Model::HydroProperty::Transverse);
        availableProperties_.push_back(Model::HydroProperty::Diffusion);
        availableProperties_.push_back(Model::HydroProperty::BulkDensity);
        availableProperties_.push_back(Model::HydroProperty::DistributionCoef);
    }
    
    // ✅ TODO: If you have property combo boxes in your dialogs, update them here
    // For now, this just maintains the list for future use
}

