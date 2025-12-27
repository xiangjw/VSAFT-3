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
    layout->setContentsMargins(10, 10, 10, 10);
    
    auto* infoLabel = new QLabel(
        "<b>Hard Data (Field Measurements)</b><br>"
        "<i>Measured hydrogeological properties at specific locations</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table
    tblData_ = new QTableWidget(this);
    tblData_->setColumnCount(6);
    tblData_->setHorizontalHeaderLabels({"Location (X, Y, Z)", "K (m/day)", "n", "Ss (1/m)", "T (m²/day)", "Head (m)"});
    tblData_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblData_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblData_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblData_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tblData_->setAlternatingRowColors(true);
    layout->addWidget(tblData_);
    
    // Buttons
    auto* btnLayout = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add Point", this);
    btnEdit_ = new QPushButton("Edit", this);
    btnRemove_ = new QPushButton("Remove", this);
    btnImport_ = new QPushButton("Import CSV...", this);
    btnExport_ = new QPushButton("Export CSV...", this);
    btnStats_ = new QPushButton("Statistics", this);
    
    btnEdit_->setEnabled(false);
    btnRemove_->setEnabled(false);
    
    btnLayout->addWidget(btnAdd_);
    btnLayout->addWidget(btnEdit_);
    btnLayout->addWidget(btnRemove_);
    btnLayout->addStretch();
    btnLayout->addWidget(btnImport_);
    btnLayout->addWidget(btnExport_);
    btnLayout->addWidget(btnStats_);
    
    layout->addLayout(btnLayout);
    
    // Info
    txtInfo_ = new QTextEdit(this);
    txtInfo_->setReadOnly(true);
    txtInfo_->setMaximumHeight(80);
    txtInfo_->setHtml("<i>Select a data point to view details</i>");
    layout->addWidget(txtInfo_);
    
    // Connect
    connect(btnAdd_, &QPushButton::clicked, this, &HardDataPanel::onAddPoint);
    connect(btnEdit_, &QPushButton::clicked, this, &HardDataPanel::onEditPoint);
    connect(btnRemove_, &QPushButton::clicked, this, &HardDataPanel::onRemovePoint);
    connect(btnImport_, &QPushButton::clicked, this, &HardDataPanel::onImportCSV);
    connect(btnExport_, &QPushButton::clicked, this, &HardDataPanel::onExportCSV);
    connect(btnStats_, &QPushButton::clicked, this, &HardDataPanel::onShowStatistics);
    connect(tblData_, &QTableWidget::itemSelectionChanged, this, &HardDataPanel::onSelectionChanged);
    connect(tblData_, &QTableWidget::cellDoubleClicked, this, &HardDataPanel::onEditPoint);
}

void HardDataPanel::refreshTable() {
    tblData_->setRowCount(0);
    
    auto& hardData = Module::ProjectManager::instance().hardData();
    const auto& points = hardData.allDataPoints();
    
    for (size_t i = 0; i < points.size(); ++i) {
        const auto& point = points[i];
        int row = tblData_->rowCount();
        tblData_->insertRow(row);
        
        // Location
        QString locStr = QString("(%1, %2, %3)")
            .arg(point.x, 0, 'f', 2)
            .arg(point.y, 0, 'f', 2)
            .arg(point.z, 0, 'f', 2);
        tblData_->setItem(row, 0, new QTableWidgetItem(locStr));
        
        // K
        QString kStr = point.hydraulicConductivity.has_value() ? 
            QString::number(*point.hydraulicConductivity, 'e', 2) : "-";
        tblData_->setItem(row, 1, new QTableWidgetItem(kStr));
        
        // n
        QString nStr = point.porosity.has_value() ? 
            QString::number(*point.porosity, 'f', 3) : "-";
        tblData_->setItem(row, 2, new QTableWidgetItem(nStr));
        
        // Ss
        QString ssStr = point.specificStorage.has_value() ? 
            QString::number(*point.specificStorage, 'e', 2) : "-";
        tblData_->setItem(row, 3, new QTableWidgetItem(ssStr));
        
        // T
        QString tStr = point.transmissivity.has_value() ? 
            QString::number(*point.transmissivity, 'e', 2) : "-";
        tblData_->setItem(row, 4, new QTableWidgetItem(tStr));
        
        // Head
        QString hStr = point.hydraulicHead.has_value() ? 
            QString::number(*point.hydraulicHead, 'f', 2) : "-";
        tblData_->setItem(row, 5, new QTableWidgetItem(hStr));
        
        // Store index
        tblData_->item(row, 0)->setData(Qt::UserRole, static_cast<int>(i));
    }
}

void HardDataPanel::onAddPoint() {
    QDialog dialog(this);
    dialog.setWindowTitle("Add Hard Data Point");
    dialog.resize(400, 450);
    
    auto* layout = new QFormLayout(&dialog);
    
    // Location
    auto* spnX = new QDoubleSpinBox(&dialog);
    spnX->setRange(-100000, 100000);
    spnX->setDecimals(2);
    spnX->setSuffix(" m");
    layout->addRow("X Coordinate:", spnX);
    
    auto* spnY = new QDoubleSpinBox(&dialog);
    spnY->setRange(-100000, 100000);
    spnY->setDecimals(2);
    spnY->setSuffix(" m");
    layout->addRow("Y Coordinate:", spnY);
    
    auto* spnZ = new QDoubleSpinBox(&dialog);
    spnZ->setRange(-1000, 1000);
    spnZ->setDecimals(2);
    spnZ->setSuffix(" m");
    layout->addRow("Z Coordinate:", spnZ);
    
    layout->addRow(new QLabel("<i>Optional measurements (uncheck if not measured):</i>", &dialog));
    
    // Hydraulic Conductivity
    auto* chkK = new QCheckBox("Measured", &dialog);
    auto* spnK = new QDoubleSpinBox(&dialog);
    spnK->setRange(1e-12, 1e6);
    spnK->setDecimals(6);
    spnK->setValue(1e-5);
    spnK->setSuffix(" m/day");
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
    spnSs->setSuffix(" 1/m");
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
    spnT->setSuffix(" m²/day");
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
    spnH->setSuffix(" m");
    spnH->setEnabled(false);
    connect(chkH, &QCheckBox::toggled, spnH, &QDoubleSpinBox::setEnabled);
    auto* hLayout = new QHBoxLayout();
    hLayout->addWidget(chkH);
    hLayout->addWidget(spnH);
    layout->addRow("Hydraulic Head:", hLayout);
    
    // Name and description
    auto* txtName = new QLineEdit(&dialog);
    layout->addRow("Name:", txtName);
    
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
    auto items = tblData_->selectedItems();
    if (items.isEmpty()) return;
    
    //int index = tblData_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    // TODO: Implement edit dialog (similar to add but pre-filled)
    QMessageBox::information(this, "Edit Point", "Edit functionality coming soon!");
}

void HardDataPanel::onRemovePoint() {
    auto items = tblData_->selectedItems();
    if (items.isEmpty()) return;
    
    int index = tblData_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    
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
            QString("Imported %1 data points").arg(tblData_->rowCount()));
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

void HardDataPanel::onShowStatistics() {
    auto& hardData = Module::ProjectManager::instance().hardData();
    
    QString stats = "<b>Hard Data Statistics</b><br><br>";
    stats += QString("Total points: %1<br><br>").arg(hardData.count());
    
    // Hydraulic Conductivity
    if (auto kStats = hardData.getStatistics(&Model::HardDataPoint::hydraulicConductivity)) {
        stats += QString("<b>Hydraulic Conductivity (%1 measurements):</b><br>").arg(kStats->count);
        stats += QString("Min: %1 m/day<br>").arg(kStats->min, 0, 'e', 2);
        stats += QString("Max: %1 m/day<br>").arg(kStats->max, 0, 'e', 2);
        stats += QString("Mean: %1 m/day<br>").arg(kStats->mean, 0, 'e', 2);
        stats += QString("Std Dev: %1<br><br>").arg(kStats->stdDev, 0, 'e', 2);
    }
    
    // Porosity
    if (auto nStats = hardData.getStatistics(&Model::HardDataPoint::porosity)) {
        stats += QString("<b>Porosity (%1 measurements):</b><br>").arg(nStats->count);
        stats += QString("Min: %1<br>").arg(nStats->min, 0, 'f', 3);
        stats += QString("Max: %1<br>").arg(nStats->max, 0, 'f', 3);
        stats += QString("Mean: %1<br>").arg(nStats->mean, 0, 'f', 3);
        stats += QString("Std Dev: %1<br><br>").arg(nStats->stdDev, 0, 'f', 3);
    }
    
    QMessageBox::information(this, "Statistics", stats);
}

void HardDataPanel::onSelectionChanged() {
    auto items = tblData_->selectedItems();
    bool has = !items.isEmpty();
    
    btnEdit_->setEnabled(has);
    btnRemove_->setEnabled(has);
    
    if (has) {
        int index = tblData_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
        auto* point = Module::ProjectManager::instance().hardData().getDataPoint(index);
        
        if (point) {
            QString info = QString("<b>Location:</b> (%1, %2, %3) m<br>")
                .arg(point->x, 0, 'f', 2)
                .arg(point->y, 0, 'f', 2)
                .arg(point->z, 0, 'f', 2);
            
            info += QString("<b>Measurements:</b> %1<br>").arg(point->measurementCount());
            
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