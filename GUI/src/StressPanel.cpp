#include "StressPanel.h"
#include "ProjectManager.h"
#include "Stress.h"
#include "StressData.h"
#include "WellData.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QTextEdit>
#include <QHeaderView>
#include <QMessageBox>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QLabel>
#include <QComboBox>

StressPanel::StressPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    refreshTable();
}

void StressPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    
    auto* infoLabel = new QLabel(
        "<b>Well Stress Assignments</b><br>"
        "<i>Configure how each well is used (pumping or monitoring) with time series data.</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table showing wells and their stress assignments
    tblStresses_ = new QTableWidget(this);
    tblStresses_->setColumnCount(4);
    tblStresses_->setHorizontalHeaderLabels({"Well Name", "Type", "Assignment", "Status"});
    tblStresses_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblStresses_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblStresses_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblStresses_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tblStresses_->setAlternatingRowColors(true);
    layout->addWidget(tblStresses_);
    
    // Buttons
    auto* btnLayout = new QHBoxLayout();
    
    btnConfigureWells_ = new QPushButton("Configure Selected Well...", this);
    btnConfigureWells_->setEnabled(false);
    
    btnLayout->addWidget(btnConfigureWells_);
    btnLayout->addStretch();
    
    layout->addLayout(btnLayout);
    
    // Info
    txtInfo_ = new QTextEdit(this);
    txtInfo_->setReadOnly(true);
    txtInfo_->setMaximumHeight(100);
    txtInfo_->setHtml("<i>Select a well to view stress assignment details</i>");
    layout->addWidget(txtInfo_);
    
    // Connect
    connect(btnConfigureWells_, &QPushButton::clicked, this, &StressPanel::onConfigureWells);
    connect(tblStresses_, &QTableWidget::itemSelectionChanged, this, &StressPanel::onStressSelectionChanged);
    connect(tblStresses_, &QTableWidget::cellDoubleClicked, this, &StressPanel::onConfigureWells);
}

void StressPanel::refreshTable() {
    tblStresses_->setRowCount(0);
    
    auto& wellData = Module::ProjectManager::instance().wellData();
    auto& stressData = Module::ProjectManager::instance().stressData();
    const auto& wells = wellData.getAllWells();
    
    for (const auto& well : wells) {
        int row = tblStresses_->rowCount();
        tblStresses_->insertRow(row);
        
        // Well Name
        tblStresses_->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(well.name)));
        
        // Well Type
        QString typeStr = QString::fromStdString(Model::wellTypeToString(well.type));
        tblStresses_->setItem(row, 1, new QTableWidgetItem(typeStr));
        
        // Assignment
        const Model::Stress* stress = stressData.getStressForWell(well.id);
        QString assignment = "Not Configured";
        QString status = "Inactive";
        QColor rowColor = QColor(255, 240, 240);
        
        if (stress && stress->isActive()) {
            QStringList parts;
            if (stress->isPumping()) {
                parts << "Pumping";
                if (stress->hasFlow()) parts << "Flow";
                if (stress->hasSolute()) parts << "Solute";
            }
            if (stress->isMonitoring()) {
                parts << "Monitoring";
                if (stress->hasHead()) parts << "Head";
                if (stress->hasConcentration()) parts << "Conc";
                if (stress->hasMoisture()) parts << "Moisture";
            }
            assignment = parts.join(", ");
            status = "Active";
            rowColor = QColor(240, 255, 240);
        }
        
        tblStresses_->setItem(row, 2, new QTableWidgetItem(assignment));
        tblStresses_->setItem(row, 3, new QTableWidgetItem(status));
        
        // Store well ID
        tblStresses_->item(row, 0)->setData(Qt::UserRole, well.id);
        
        // Color code
        for (int col = 0; col < tblStresses_->columnCount(); ++col) {
            tblStresses_->item(row, col)->setBackground(rowColor);
        }
    }
}

void StressPanel::onConfigureWells() {
    auto items = tblStresses_->selectedItems();
    if (items.isEmpty()) return;
    
    int wellId = tblStresses_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    showWellConfigDialog(wellId);
}

void StressPanel::showWellConfigDialog(int wellId) {
    auto& wellData = Module::ProjectManager::instance().wellData();
    auto& stressData = Module::ProjectManager::instance().stressData();
    
    const Model::WellDefinition* well = wellData.getWell(wellId);
    if (!well) return;
    
    const Model::Stress* existingStress = stressData.getStressForWell(wellId);
    
    QDialog dialog(this);
    dialog.setWindowTitle(QString("Configure Stress - %1").arg(QString::fromStdString(well->name)));
    dialog.resize(500, 400);
    
    auto* layout = new QVBoxLayout(&dialog);
    
    // Pumping group
    auto* pumpGroup = new QGroupBox("Pumping", &dialog);
    auto* pumpLayout = new QVBoxLayout(pumpGroup);
    
    auto* chkPumping = new QCheckBox("Enable Pumping", &dialog);
    chkPumping->setChecked(existingStress ? existingStress->isPumping() : false);
    pumpLayout->addWidget(chkPumping);
    
    auto* chkFlow = new QCheckBox("Flow", &dialog);
    chkFlow->setChecked(existingStress ? existingStress->hasFlow() : false);
    chkFlow->setEnabled(chkPumping->isChecked());
    pumpLayout->addWidget(chkFlow);
    
    auto* chkSolute = new QCheckBox("Solute", &dialog);
    chkSolute->setChecked(existingStress ? existingStress->hasSolute() : false);
    chkSolute->setEnabled(chkPumping->isChecked());
    pumpLayout->addWidget(chkSolute);
    
    connect(chkPumping, &QCheckBox::toggled, [chkFlow, chkSolute](bool checked) {
        chkFlow->setEnabled(checked);
        chkSolute->setEnabled(checked);
    });
    
    layout->addWidget(pumpGroup);
    
    // Monitoring group
    auto* monGroup = new QGroupBox("Monitoring/Observation", &dialog);
    auto* monLayout = new QVBoxLayout(monGroup);
    
    auto* chkMonitoring = new QCheckBox("Enable Monitoring", &dialog);
    chkMonitoring->setChecked(existingStress ? existingStress->isMonitoring() : false);
    monLayout->addWidget(chkMonitoring);
    
    auto* chkHead = new QCheckBox("Head", &dialog);
    chkHead->setChecked(existingStress ? existingStress->hasHead() : false);
    chkHead->setEnabled(chkMonitoring->isChecked());
    monLayout->addWidget(chkHead);
    
    auto* chkConc = new QCheckBox("Concentration", &dialog);
    chkConc->setChecked(existingStress ? existingStress->hasConcentration() : false);
    chkConc->setEnabled(chkMonitoring->isChecked());
    monLayout->addWidget(chkConc);
    
    auto* chkMoisture = new QCheckBox("Moisture", &dialog);
    chkMoisture->setChecked(existingStress ? existingStress->hasMoisture() : false);
    chkMoisture->setEnabled(chkMonitoring->isChecked());
    monLayout->addWidget(chkMoisture);
    
    connect(chkMonitoring, &QCheckBox::toggled, [chkHead, chkConc, chkMoisture](bool checked) {
        chkHead->setEnabled(checked);
        chkConc->setEnabled(checked);
        chkMoisture->setEnabled(checked);
    });
    
    layout->addWidget(monGroup);
    
    auto* noteLabel = new QLabel(
        "<i>Note: Time series data will be configured separately</i>",
        &dialog);
    layout->addWidget(noteLabel);
    
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttonBox);
    
    if (dialog.exec() == QDialog::Accepted) {
        Model::Stress stress;
        stress.setWellId(wellId);
        stress.setPumping(chkPumping->isChecked());
        stress.setHasFlow(chkFlow->isChecked());
        stress.setHasSolute(chkSolute->isChecked());
        stress.setMonitoring(chkMonitoring->isChecked());
        stress.setHasHead(chkHead->isChecked());
        stress.setHasConcentration(chkConc->isChecked());
        stress.setHasMoisture(chkMoisture->isChecked());
        
        // Copy existing time series data if available
        if (existingStress) {
            stress.setFlowData(existingStress->flowData());
            stress.setSoluteData(existingStress->soluteData());
            stress.setHeadData(existingStress->headData());
            stress.setConcentrationData(existingStress->concentrationData());
            stress.setMoistureData(existingStress->moistureData());
        }
        
        stressData.setStressForWell(wellId, stress);
        refreshTable();
        onStressSelectionChanged();
        emit signalStressesChanged();
    }
}

void StressPanel::onStressSelectionChanged() {
    auto items = tblStresses_->selectedItems();
    bool has = !items.isEmpty();
    
    btnConfigureWells_->setEnabled(has);
    
    if (has) {
        int wellId = tblStresses_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
        
        auto& wellData = Module::ProjectManager::instance().wellData();
        auto& stressData = Module::ProjectManager::instance().stressData();
        
        const Model::WellDefinition* well = wellData.getWell(wellId);
        const Model::Stress* stress = stressData.getStressForWell(wellId);
        
        if (well) {
            QString info = QString("<b>%1</b><br>Type: %2<br>")
                .arg(QString::fromStdString(well->name))
                .arg(QString::fromStdString(Model::wellTypeToString(well->type)));
            
            if (stress && stress->isActive()) {
                info += "<br><b>Assignment:</b><br>";
                if (stress->isPumping()) {
                    info += "• Pumping: ";
                    QStringList parts;
                    if (stress->hasFlow()) parts << QString("Flow (%1 pts)").arg(stress->flowData().size());
                    if (stress->hasSolute()) parts << QString("Solute (%1 pts)").arg(stress->soluteData().size());
                    info += parts.isEmpty() ? "None" : parts.join(", ");
                    info += "<br>";
                }
                if (stress->isMonitoring()) {
                    info += "• Monitoring: ";
                    QStringList parts;
                    if (stress->hasHead()) parts << QString("Head (%1 pts)").arg(stress->headData().size());
                    if (stress->hasConcentration()) parts << QString("Conc (%1 pts)").arg(stress->concentrationData().size());
                    if (stress->hasMoisture()) parts << QString("Moisture (%1 pts)").arg(stress->moistureData().size());
                    info += parts.isEmpty() ? "None" : parts.join(", ");
                    info += "<br>";
                }
            } else {
                info += "<br><i>Not configured</i>";
            }
            
            txtInfo_->setHtml(info);
        }
    } else {
        txtInfo_->setHtml("<i>Select a well to view stress assignment details</i>");
    }
}

// Remove these methods - they don't apply to the new design:
// - onAddStress
// - onEditStress
// - onDuplicateStress
// - onRemoveStress
// - onMoveUp
// - onMoveDown