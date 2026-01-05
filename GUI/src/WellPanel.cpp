#include "WellPanel.h"
#include "ProjectManager.h"
#include "WellDefinition.h"
#include <QVBoxLayout>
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

WellPanel::WellPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    refreshTable();
}

void WellPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    
    auto* infoLabel = new QLabel(
        "<b>Wells</b><br>"
        "<i>Define well</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table with 2 columns (Name, Location)
    tblWells_ = new QTableWidget(this);
    tblWells_->setColumnCount(2);
    tblWells_->setHorizontalHeaderLabels({"Name", "Location (x, y, z)"});
    tblWells_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblWells_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblWells_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblWells_->horizontalHeader()->setStretchLastSection(true);
    tblWells_->setAlternatingRowColors(true);
    tblWells_->verticalHeader()->setVisible(false);
    tblWells_->setColumnWidth(0, 80);
    tblWells_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    layout->addWidget(tblWells_);
    
    // First button row: Add, Edit, Remove
    auto* btnLayout = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add", this);
    btnEdit_ = new QPushButton("Edit", this);
    btnRemove_ = new QPushButton("Remove", this);
    
    btnEdit_->setEnabled(false);
    btnRemove_->setEnabled(false);
    
    btnLayout->addWidget(btnAdd_);
    btnLayout->addWidget(btnEdit_);
    btnLayout->addWidget(btnRemove_);
    btnLayout->addStretch();
    
    layout->addLayout(btnLayout);
    
    // Second button row: Import, Export
    auto* btnLayout2 = new QHBoxLayout();
    
    btnImport_ = new QPushButton("Import", this);
    btnExport_ = new QPushButton("Export", this);
    
    btnLayout2->addWidget(btnImport_);
    btnLayout2->addWidget(btnExport_);
    btnLayout2->addStretch();
    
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

void WellPanel::refreshTable() {
    tblWells_->setRowCount(0);
    
    auto& wellData = Module::ProjectManager::instance().wellData();
    const auto& wells = wellData.getAllWells();
    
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
    showEditDialog(-1);  // -1 means "add new"
}

void WellPanel::onEditWell() {
    auto items = tblWells_->selectedItems();
    if (items.isEmpty()) return;
    
    int wellId = tblWells_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    showEditDialog(wellId);
}

void WellPanel::showEditDialog(int wellId) {
    auto& wellData = Module::ProjectManager::instance().wellData();
    
    // Get existing well data if editing
    Model::WellDefinition existingWell;
    bool isEdit = (wellId >= 0);
    if (isEdit) {
        auto* well = wellData.getWell(wellId);
        if (!well) return;
        existingWell = *well;
    }
    
    QDialog dialog(this);
    dialog.setWindowTitle(isEdit ? "Edit Well" : "Add Well");
    dialog.resize(350, 220);
    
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
    layout->addRow("X Coordinate (m):", spnX);
    
    // Y Coordinate
    auto* spnY = new QDoubleSpinBox(&dialog);
    spnY->setRange(-100000, 100000);
    spnY->setDecimals(2);
    spnY->setValue(isEdit ? existingWell.y() : 0.0);
    layout->addRow("Y Coordinate (m):", spnY);
    
    // Z Coordinate (Elevation)
    auto* spnZ = new QDoubleSpinBox(&dialog);
    spnZ->setRange(-1000, 10000);
    spnZ->setDecimals(2);
    spnZ->setValue(isEdit ? existingWell.z() : 0.0);
    layout->addRow("Elevation (m):", spnZ);
    // Buttons
    auto* buttonBox = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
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
            well.setId(wellId);  // Preserve ID
            Module::ProjectManager::instance().updateWell(wellId, well);
        } else {
            Module::ProjectManager::instance().addWell(well);
        }
        
        refreshTable();
        emit signalWellsChanged();
    }
}

void WellPanel::onRemoveWell() {
    auto items = tblWells_->selectedItems();
    if (items.isEmpty()) return;
    
    int wellId = tblWells_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    
    QString wellName = tblWells_->item(items.first()->row(), 0)->text();
    
    auto reply = QMessageBox::question(this, "Remove Well",
        QString("Remove well '%1'?\n\n"
                "This will also remove all stress assignments for this well.")
            .arg(wellName),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        Module::ProjectManager::instance().removeWell(wellId);
        refreshTable();
        emit signalWellsChanged();
    }
}

void WellPanel::onImportWells() {
    QString filename = QFileDialog::getOpenFileName(this,
        "Import Wells from CSV",
        QString(),
        "CSV Files (*.csv);;All Files (*)");
    
    if (filename.isEmpty()) return;
    
    std::string errorMsg;
    if (Module::ProjectManager::instance().importWellsFromCSV(filename.toStdString(), errorMsg)) {
        refreshTable();
        emit signalWellsChanged();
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
    
    if (filename.isEmpty()) return;
    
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

void WellPanel::onSelectionChanged() {
    auto items = tblWells_->selectedItems();
    bool hasSelection = !items.isEmpty();
    
    btnEdit_->setEnabled(hasSelection);
    btnRemove_->setEnabled(hasSelection);
}