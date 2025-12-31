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

HardDataPanel::HardDataPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    refreshTable();
}

void HardDataPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    
    auto* infoLabel = new QLabel(
        "<b>Hard Data Points</b><br>"
        "<i>Known measurement points for calibration.</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table - COMPACT, DYNAMIC SIZE
    tblHardData_ = new QTableWidget(this);
    tblHardData_->setColumnCount(3);
    tblHardData_->setHorizontalHeaderLabels({"Name", "Loc", "Props"});
    tblHardData_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblHardData_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblHardData_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblHardData_->horizontalHeader()->setStretchLastSection(true);
    tblHardData_->setAlternatingRowColors(true);
    tblHardData_->verticalHeader()->setVisible(false);
    tblHardData_->setColumnWidth(0, 45);
    tblHardData_->setColumnWidth(1, 60);
    // REMOVE setMaximumWidth - let it grow with container
    tblHardData_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tblHardData_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    layout->addWidget(tblHardData_);
    
    // Buttons - TWO LINES, REMOVE btnStats_
    // Line 1: Add, Edit, Remove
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
    
    // Info - DYNAMIC WIDTH
    txtInfo_ = new QTextEdit(this);
    txtInfo_->setReadOnly(true);
    txtInfo_->setMaximumHeight(70);
    txtInfo_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    txtInfo_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    txtInfo_->setHtml("<i>Select a data point to view details</i>");
    layout->addWidget(txtInfo_);
    
    layout->addStretch();
    
    // Connect signals - REMOVE btnStats_ connection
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
        
        // Name (or default if empty)
        QString name = point.name.empty() ? QString("Point %1").arg(i + 1) : QString::fromStdString(point.name);
        tblHardData_->setItem(row, 0, new QTableWidgetItem(name));
        
        // Location (compact - 2D only for space)
        QString locStr = QString("(%1,%2)")
            .arg(point.x, 0, 'f', 0)
            .arg(point.y, 0, 'f', 0);
        tblHardData_->setItem(row, 1, new QTableWidgetItem(locStr));
        
        // Properties (count of measured properties)
        QString propsStr = QString("%1").arg(point.measurementCount());
        tblHardData_->setItem(row, 2, new QTableWidgetItem(propsStr));
        
        // Store index
        tblHardData_->item(row, 0)->setData(Qt::UserRole, static_cast<int>(i));
    }
}

void HardDataPanel::onAddPoint() {
    QDialog dialog(this);
    dialog.setWindowTitle("Add Hard Data Point");
    dialog.resize(400, 450);
    
    auto* layout = new QFormLayout(&dialog);
    
    // Name
    auto* txtName = new QLineEdit(&dialog);
    layout->addRow("Name:", txtName);
    
    // Location
    auto* spnX = new QDoubleSpinBox(&dialog);
    spnX->setRange(-100000, 100000);
    spnX->setDecimals(2);
    layout->addRow("X Coordinate:", spnX);
    
    auto* spnY = new QDoubleSpinBox(&dialog);
    spnY->setRange(-100000, 100000);
    spnY->setDecimals(2);
    layout->addRow("Y Coordinate:", spnY);
    
    auto* spnZ = new QDoubleSpinBox(&dialog);
    spnZ->setRange(-1000, 1000);
    spnZ->setDecimals(2);
    layout->addRow("Z Coordinate:", spnZ);
    
    layout->addRow(new QLabel("<i>Optional measurements (uncheck if not measured):</i>", &dialog));
    
    // Hydraulic Conductivity
    auto* chkK = new QCheckBox("Measured", &dialog);
    auto* spnK = new QDoubleSpinBox(&dialog);
    spnK->setRange(1e-12, 1e6);
    spnK->setDecimals(6);
    spnK->setValue(1e-5);
    spnK->setEnabled(false);
    connect(chkK, &QCheckBox::toggled, spnK, &QDoubleSpinBox::setEnabled);
    auto* kLayout = new QHBoxLayout();
    kLayout->addWidget(chkK);
    kLayout->addWidget(spnK);
    layout->addRow("Hydraulic Conductivity:", kLayout);
    
    // Porosity
    auto* chkN = new QCheckBox("Measured", &dialog);
    auto* spnN = new QDoubleSpinBox(&dialog);
    spnN->setRange(0.0, 1.0);
    spnN->setDecimals(3);
    spnN->setValue(0.3);
    spnN->setEnabled(false);
    connect(chkN, &QCheckBox::toggled, spnN, &QDoubleSpinBox::setEnabled);
    auto* nLayout = new QHBoxLayout();
    nLayout->addWidget(chkN);
    nLayout->addWidget(spnN);
    layout->addRow("Porosity:", nLayout);
    
    // Specific Storage
    auto* chkSs = new QCheckBox("Measured", &dialog);
    auto* spnSs = new QDoubleSpinBox(&dialog);
    spnSs->setRange(1e-12, 1.0);
    spnSs->setDecimals(6);
    spnSs->setValue(1e-5);
    spnSs->setEnabled(false);
    connect(chkSs, &QCheckBox::toggled, spnSs, &QDoubleSpinBox::setEnabled);
    auto* ssLayout = new QHBoxLayout();
    ssLayout->addWidget(chkSs);
    ssLayout->addWidget(spnSs);
    layout->addRow("Specific Storage:", ssLayout);
    
    // Transmissivity
    auto* chkT = new QCheckBox("Measured", &dialog);
    auto* spnT = new QDoubleSpinBox(&dialog);
    spnT->setRange(1e-12, 1e6);
    spnT->setDecimals(6);
    spnT->setValue(1e-4);
    spnT->setEnabled(false);
    connect(chkT, &QCheckBox::toggled, spnT, &QDoubleSpinBox::setEnabled);
    auto* tLayout = new QHBoxLayout();
    tLayout->addWidget(chkT);
    tLayout->addWidget(spnT);
    layout->addRow("Transmissivity:", tLayout);
    
    // Hydraulic Head
    auto* chkH = new QCheckBox("Measured", &dialog);
    auto* spnH = new QDoubleSpinBox(&dialog);
    spnH->setRange(-1000, 10000);
    spnH->setDecimals(2);
    spnH->setValue(100.0);
    spnH->setEnabled(false);
    connect(chkH, &QCheckBox::toggled, spnH, &QDoubleSpinBox::setEnabled);
    auto* hLayout = new QHBoxLayout();
    hLayout->addWidget(chkH);
    hLayout->addWidget(spnH);
    layout->addRow("Hydraulic Head:", hLayout);
    
    // Source
    auto* txtSource = new QLineEdit(&dialog);
    txtSource->setPlaceholderText("e.g., Pumping test, Lab analysis");
    layout->addRow("Source:", txtSource);
    
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttonBox);
    
    if (dialog.exec() == QDialog::Accepted) {
        Model::HardDataPoint point;
        point.x = spnX->value();
        point.y = spnY->value();
        point.z = spnZ->value();
        point.name = txtName->text().toStdString();
        point.source = txtSource->text().toStdString();
        
        // Set optional measurements
        if (chkK->isChecked()) point.hydraulicConductivity = spnK->value();
        if (chkN->isChecked()) point.porosity = spnN->value();
        if (chkSs->isChecked()) point.specificStorage = spnSs->value();
        if (chkT->isChecked()) point.transmissivity = spnT->value();
        if (chkH->isChecked()) point.hydraulicHead = spnH->value();
        
        if (!point.isValid()) {
            QMessageBox::warning(this, "Invalid Data",
                QString::fromStdString(point.validationMessage()));
            return;
        }
        
        Module::ProjectManager::instance().addHardDataPoint(point);
        refreshTable();
        emit signalHardDataChanged();
    }
}

void HardDataPanel::onEditPoint() {
    auto items = tblHardData_->selectedItems();
    if (items.isEmpty()) return;
    
    int index = tblHardData_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    auto* point = Module::ProjectManager::instance().hardData().getDataPoint(index);
    if (!point) return;
    
    // TODO: Create edit dialog similar to add dialog but pre-filled with existing values
    QMessageBox::information(this, "Edit Point", 
        "Edit functionality will be implemented.\n"
        "For now, you can remove and re-add the point.");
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
    
    if (has) {
        int index = tblHardData_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
        auto* point = Module::ProjectManager::instance().hardData().getDataPoint(index);
        
        if (point) {
            QString info = QString("<b>Location:</b> (%1, %2, %3)<br>")
                .arg(point->x, 0, 'f', 2)
                .arg(point->y, 0, 'f', 2)
                .arg(point->z, 0, 'f', 2);
            
            info += QString("<b>Measurements:</b> %1<br>").arg(point->measurementCount());
            
            // Show which properties are measured
            QStringList measured;
            if (point->hydraulicConductivity) measured << "K";
            if (point->porosity) measured << "n";
            if (point->specificStorage) measured << "Ss";
            if (point->transmissivity) measured << "T";
            if (point->hydraulicHead) measured << "h";
            
            if (!measured.isEmpty()) {
                info += QString("<b>Properties:</b> %1<br>").arg(measured.join(", "));
            }
            
            if (!point->name.empty())
                info += QString("<br><b>Name:</b> %1").arg(QString::fromStdString(point->name));
            if (!point->source.empty())
                info += QString("<br><b>Source:</b> %1").arg(QString::fromStdString(point->source));
            
            txtInfo_->setHtml(info);
        }
    } else {
        txtInfo_->setHtml("<i>Select a data point to view details</i>");
    }
}

