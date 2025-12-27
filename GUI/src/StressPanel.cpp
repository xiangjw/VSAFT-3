#include "StressPanel.h"
#include "ProjectManager.h"
#include "Stress.h"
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

StressPanel::StressPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
    refreshTable();
}

void StressPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    
    auto* infoLabel = new QLabel(
        "<b>Stress Periods</b><br>"
        "<i>Each stress represents one simulation scenario with specific well pumping rates.</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table
    tblStresses_ = new QTableWidget(this);
    tblStresses_->setColumnCount(5);
    tblStresses_->setHorizontalHeaderLabels({"#", "Name", "Duration (days)", "Wells", "Status"});
    tblStresses_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblStresses_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblStresses_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblStresses_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tblStresses_->setAlternatingRowColors(true);
    tblStresses_->setColumnWidth(0, 40);
    layout->addWidget(tblStresses_);
    
    // Buttons
    auto* btnLayout = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add", this);
    btnEdit_ = new QPushButton("Edit", this);
    btnDuplicate_ = new QPushButton("Duplicate", this);
    btnRemove_ = new QPushButton("Remove", this);
    btnConfigureWells_ = new QPushButton("Configure Wells...", this);
    btnMoveUp_ = new QPushButton("↑", this);
    btnMoveDown_ = new QPushButton("↓", this);
    
    btnEdit_->setEnabled(false);
    btnDuplicate_->setEnabled(false);
    btnRemove_->setEnabled(false);
    btnConfigureWells_->setEnabled(false);
    btnMoveUp_->setEnabled(false);
    btnMoveDown_->setEnabled(false);
    
    btnMoveUp_->setMaximumWidth(40);
    btnMoveDown_->setMaximumWidth(40);
    
    btnLayout->addWidget(btnAdd_);
    btnLayout->addWidget(btnEdit_);
    btnLayout->addWidget(btnDuplicate_);
    btnLayout->addWidget(btnRemove_);
    btnLayout->addStretch();
    btnLayout->addWidget(btnConfigureWells_);
    btnLayout->addWidget(btnMoveUp_);
    btnLayout->addWidget(btnMoveDown_);
    
    layout->addLayout(btnLayout);
    
    // Info
    txtInfo_ = new QTextEdit(this);
    txtInfo_->setReadOnly(true);
    txtInfo_->setMaximumHeight(100);
    txtInfo_->setHtml("<i>Select a stress to view details</i>");
    layout->addWidget(txtInfo_);
    
    // Connect
    connect(btnAdd_, &QPushButton::clicked, this, &StressPanel::onAddStress);
    connect(btnEdit_, &QPushButton::clicked, this, &StressPanel::onEditStress);
    connect(btnDuplicate_, &QPushButton::clicked, this, &StressPanel::onDuplicateStress);
    connect(btnRemove_, &QPushButton::clicked, this, &StressPanel::onRemoveStress);
    connect(btnConfigureWells_, &QPushButton::clicked, this, &StressPanel::onConfigureWells);
    connect(btnMoveUp_, &QPushButton::clicked, this, &StressPanel::onMoveUp);
    connect(btnMoveDown_, &QPushButton::clicked, this, &StressPanel::onMoveDown);
    connect(tblStresses_, &QTableWidget::itemSelectionChanged, this, &StressPanel::onStressSelectionChanged);
    connect(tblStresses_, &QTableWidget::cellDoubleClicked, this, &StressPanel::onEditStress);
}

void StressPanel::refreshTable() {
    tblStresses_->setRowCount(0);
    
    auto& stressData = Module::ProjectManager::instance().stressData();
    const auto& stresses = stressData.allStresses();
    
    int pos = 1;
    for (const auto& stress : stresses) {
        int row = tblStresses_->rowCount();
        tblStresses_->insertRow(row);
        
        tblStresses_->setItem(row, 0, new QTableWidgetItem(QString::number(pos++)));
        tblStresses_->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(stress.name)));
        tblStresses_->setItem(row, 2, new QTableWidgetItem(QString::number(stress.duration, 'f', 1)));
        
        QString wellInfo = QString("%1 total (%2 pumping)")
            .arg(stress.wellCount())
            .arg(stress.pumpingWellCount());
        tblStresses_->setItem(row, 3, new QTableWidgetItem(wellInfo));
        tblStresses_->setItem(row, 4, new QTableWidgetItem(stress.active ? "Active" : "Inactive"));
        
        tblStresses_->item(row, 0)->setData(Qt::UserRole, stress.id);
        
        QColor color = stress.active ? QColor(240, 255, 240) : QColor(255, 240, 240);
        for (int col = 0; col < tblStresses_->columnCount(); ++col) {
            tblStresses_->item(row, col)->setBackground(color);
        }
    }
}

void StressPanel::onAddStress() {
    QDialog dialog(this);
    dialog.setWindowTitle("Add Stress Period");
    
    auto* layout = new QFormLayout(&dialog);
    
    auto* txtName = new QLineEdit(&dialog);
    txtName->setText("Stress " + QString::number(
        Module::ProjectManager::instance().stressData().count() + 1));
    layout->addRow("Name:", txtName);
    
    auto* spnDuration = new QDoubleSpinBox(&dialog);
    spnDuration->setRange(0.1, 100000);
    spnDuration->setValue(100.0);
    spnDuration->setSuffix(" days");
    layout->addRow("Duration:", spnDuration);
    
    auto* chkActive = new QCheckBox("Active", &dialog);
    chkActive->setChecked(true);
    layout->addRow("", chkActive);
    
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttonBox);
    
    if (dialog.exec() == QDialog::Accepted) {
        Model::Stress stress;
        stress.name = txtName->text().toStdString();
        stress.duration = spnDuration->value();
        stress.active = chkActive->isChecked();
        
        Module::ProjectManager::instance().addStress(stress);
        refreshTable();
        emit signalStressesChanged();
    }
}

void StressPanel::onEditStress() {
    auto items = tblStresses_->selectedItems();
    if (items.isEmpty()) return;
    
    int stressId = tblStresses_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    auto* stress = Module::ProjectManager::instance().stressData().getStress(stressId);
    if (!stress) return;
    
    QDialog dialog(this);
    dialog.setWindowTitle("Edit Stress Period");
    
    auto* layout = new QFormLayout(&dialog);
    
    auto* txtName = new QLineEdit(&dialog);
    txtName->setText(QString::fromStdString(stress->name));
    layout->addRow("Name:", txtName);
    
    auto* spnDuration = new QDoubleSpinBox(&dialog);
    spnDuration->setRange(0.1, 100000);
    spnDuration->setValue(stress->duration);
    spnDuration->setSuffix(" days");
    layout->addRow("Duration:", spnDuration);
    
    auto* chkActive = new QCheckBox("Active", &dialog);
    chkActive->setChecked(stress->active);
    layout->addRow("", chkActive);
    
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addRow(buttonBox);
    
    if (dialog.exec() == QDialog::Accepted) {
        Model::Stress updated = *stress;
        updated.name = txtName->text().toStdString();
        updated.duration = spnDuration->value();
        updated.active = chkActive->isChecked();
        
        Module::ProjectManager::instance().updateStress(stressId, updated);
        refreshTable();
        emit signalStressesChanged();
    }
}

void StressPanel::onDuplicateStress() {
    auto items = tblStresses_->selectedItems();
    if (items.isEmpty()) return;
    
    int stressId = tblStresses_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    auto* stress = Module::ProjectManager::instance().stressData().getStress(stressId);
    if (!stress) return;
    
    Model::Stress copy = *stress;
    copy.name = stress->name + " (Copy)";
    
    Module::ProjectManager::instance().addStress(copy);
    refreshTable();
    emit signalStressesChanged();
}

void StressPanel::onRemoveStress() {
    auto items = tblStresses_->selectedItems();
    if (items.isEmpty()) return;
    
    int stressId = tblStresses_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    auto* stress = Module::ProjectManager::instance().stressData().getStress(stressId);
    if (!stress) return;
    
    auto reply = QMessageBox::question(this, "Remove Stress",
        QString("Remove stress '%1'?").arg(QString::fromStdString(stress->name)),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        Module::ProjectManager::instance().removeStress(stressId);
        refreshTable();
        emit signalStressesChanged();
    }
}

void StressPanel::onConfigureWells() {
    auto items = tblStresses_->selectedItems();
    if (items.isEmpty()) return;
    
    int stressId = tblStresses_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    showWellConfigDialog(stressId);
}

void StressPanel::showWellConfigDialog(int stressId) {
    auto* stress = Module::ProjectManager::instance().stressData().getStress(stressId);
    if (!stress) return;
    
    auto& wellData = Module::ProjectManager::instance().wellData();
    const auto& wells = wellData.getAllWells();
    
    if (wells.empty()) {
        QMessageBox::information(this, "No Wells",
            "Please create wells first in the Wells tab.");
        return;
    }
    
    QDialog dialog(this);
    dialog.setWindowTitle(QString("Configure Wells - %1").arg(QString::fromStdString(stress->name)));
    dialog.resize(500, 400);
    
    auto* layout = new QVBoxLayout(&dialog);
    
    auto* infoLabel = new QLabel(
        "Set pumping rate for each well (0 = monitoring, negative = pumping, positive = injection):",
        &dialog);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table for well rates
    auto* tblWells = new QTableWidget(&dialog);
    tblWells->setColumnCount(3);
    tblWells->setHorizontalHeaderLabels({"Well Name", "Pumping Rate (m³/day)", "Type"});
    tblWells->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    tblWells->setRowCount(static_cast<int>(wells.size()));
    
    int row = 0;
    for (const auto& well : wells) {
        tblWells->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(well.name)));
        
        auto* spn = new QDoubleSpinBox(&dialog);
        spn->setRange(-10000, 10000);
        spn->setValue(stress->getWellRate(well.id));
        spn->setDecimals(2);
        tblWells->setCellWidget(row, 1, spn);
        
        auto* typeLabel = new QLabel(&dialog);
        auto updateLabel = [spn, typeLabel]() {
            double rate = spn->value();
            if (rate == 0.0) typeLabel->setText("Monitoring");
            else if (rate < 0.0) typeLabel->setText("Pumping");
            else typeLabel->setText("Injection");
        };
        connect(spn, QOverload<double>::of(&QDoubleSpinBox::valueChanged), updateLabel);
        updateLabel();
        tblWells->setCellWidget(row, 2, typeLabel);
        
        row++;
    }
    
    layout->addWidget(tblWells);
    
    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    connect(buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttonBox);
    
    if (dialog.exec() == QDialog::Accepted) {
        Model::Stress updated = *stress;
        updated.wellRates.clear();
        
        for (int i = 0; i < tblWells->rowCount(); ++i) {
            auto* spn = qobject_cast<QDoubleSpinBox*>(tblWells->cellWidget(i, 1));
            if (spn) {
                double rate = spn->value();
                int wellId = wells[i].id;
                if (rate != 0.0 || stress->hasWell(wellId)) {
                    updated.wellRates[wellId] = rate;
                }
            }
        }
        
        Module::ProjectManager::instance().updateStress(stressId, updated);
        refreshTable();
        onStressSelectionChanged();
        emit signalStressesChanged();
    }
}

void StressPanel::onMoveUp() {
    auto items = tblStresses_->selectedItems();
    if (items.isEmpty()) return;
    
    int row = items.first()->row();
    if (row == 0) return;
    
    int stressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();
    Module::ProjectManager::instance().moveStress(stressId, row - 1);
    
    refreshTable();
    tblStresses_->selectRow(row - 1);
}

void StressPanel::onMoveDown() {
    auto items = tblStresses_->selectedItems();
    if (items.isEmpty()) return;
    
    int row = items.first()->row();
    if (row == tblStresses_->rowCount() - 1) return;
    
    int stressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();
    Module::ProjectManager::instance().moveStress(stressId, row + 1);
    
    refreshTable();
    tblStresses_->selectRow(row + 1);
}

void StressPanel::onStressSelectionChanged() {
    auto items = tblStresses_->selectedItems();
    bool has = !items.isEmpty();
    
    btnEdit_->setEnabled(has);
    btnDuplicate_->setEnabled(has);
    btnRemove_->setEnabled(has);
    btnConfigureWells_->setEnabled(has);
    
    if (has) {
        int row = items.first()->row();
        btnMoveUp_->setEnabled(row > 0);
        btnMoveDown_->setEnabled(row < tblStresses_->rowCount() - 1);
        
        int stressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();
        auto* stress = Module::ProjectManager::instance().stressData().getStress(stressId);
        
        if (stress) {
            QString info = QString("<b>%1</b><br>Duration: %2 days<br>")
                .arg(QString::fromStdString(stress->name))
                .arg(stress->duration, 0, 'f', 2);
            
            if (!stress->wellRates.empty()) {
                info += QString("<br><b>Wells:</b><br>");
                auto& wellData = Module::ProjectManager::instance().wellData();
                for (const auto& [wellId, rate] : stress->wellRates) {
                    auto* well = wellData.getWell(wellId);
                    if (well) {
                        QString type = (rate == 0.0) ? "Monitoring" : 
                                      (rate < 0.0) ? "Pumping" : "Injection";
                        info += QString("• %1: %2 m³/day (%3)<br>")
                            .arg(QString::fromStdString(well->name))
                            .arg(rate, 0, 'f', 2)
                            .arg(type);
                    }
                }
            }
            
            txtInfo_->setHtml(info);
        }
    } else {
        btnMoveUp_->setEnabled(false);
        btnMoveDown_->setEnabled(false);
        txtInfo_->setHtml("<i>Select a stress to view details</i>");
    }
}