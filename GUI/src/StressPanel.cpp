#include "StressPanel.h"
#include "ProjectManager.h"
#include "Stress.h"
#include "StressData.h"
#include "WellData.h"
#include "WellAssignDialog.h"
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
        "<b>Stress Scenarios</b><br>"
        "<i>Each stress represents a complete pumping test setup with specific BC and well assignments.</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table
    tblStresses_ = new QTableWidget(this);
    tblStresses_->setColumnCount(5);
    tblStresses_->setHorizontalHeaderLabels({"#", "Name", "Wells", "BCs", "Status"});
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
    btnEdit_ = new QPushButton("Edit...", this);  // Combined button
    btnDuplicate_ = new QPushButton("Duplicate", this);
    btnRemove_ = new QPushButton("Remove", this);
    btnMoveUp_ = new QPushButton("↑", this);
    btnMoveDown_ = new QPushButton("↓", this);
    
    btnEdit_->setEnabled(false);
    btnDuplicate_->setEnabled(false);
    btnRemove_->setEnabled(false);
    btnMoveUp_->setEnabled(false);
    btnMoveDown_->setEnabled(false);
    
    btnMoveUp_->setMaximumWidth(40);
    btnMoveDown_->setMaximumWidth(40);
    
    btnLayout->addWidget(btnAdd_);
    btnLayout->addWidget(btnEdit_);
    btnLayout->addWidget(btnDuplicate_);
    btnLayout->addWidget(btnRemove_);
    btnLayout->addStretch();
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
    connect(btnMoveUp_, &QPushButton::clicked, this, &StressPanel::onMoveUp);
    connect(btnMoveDown_, &QPushButton::clicked, this, &StressPanel::onMoveDown);
    connect(tblStresses_, &QTableWidget::itemSelectionChanged, this, &StressPanel::onStressSelectionChanged);
    connect(tblStresses_, &QTableWidget::cellDoubleClicked, this, &StressPanel::onEditStress);
}

void StressPanel::refreshTable() {
    tblStresses_->setRowCount(0);
    
    auto& stressData = Module::ProjectManager::instance().stressData();
    const auto& stresses = stressData.getAllStresses();
    
    int pos = 1;
    for (const auto& stress : stresses) {
        int row = tblStresses_->rowCount();
        tblStresses_->insertRow(row);
        
        tblStresses_->setItem(row, 0, new QTableWidgetItem(QString::number(pos++)));
        tblStresses_->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(stress.name)));
        
        QString wellInfo = QString("%1 total (%2 pumping, %3 monitoring)")
            .arg(stress.assignedWellCount())
            .arg(stress.pumpingWellCount())
            .arg(stress.monitoringWellCount());
        tblStresses_->setItem(row, 2, new QTableWidgetItem(wellInfo));
        
        QString bcInfo = QString("%1 nodes, %2 faces")
            .arg(stress.assignedNodeCount())
            .arg(stress.assignedFaceCount());
        tblStresses_->setItem(row, 3, new QTableWidgetItem(bcInfo));
        
        tblStresses_->setItem(row, 4, new QTableWidgetItem(stress.active ? "Active" : "Inactive"));
        
        tblStresses_->item(row, 0)->setData(Qt::UserRole, stress.id);
        
        QColor color = stress.active ? QColor(240, 255, 240) : QColor(255, 240, 240);
        for (int col = 0; col < tblStresses_->columnCount(); ++col) {
            tblStresses_->item(row, col)->setBackground(color);
        }
    }
}

void StressPanel::onAddStress() {
    Model::Stress stress;
    int nextNum = Module::ProjectManager::instance().stressData().getStressCount() + 1;
    stress.name = "Stress" + std::string(nextNum < 10 ? "0" : "") + std::to_string(nextNum);
    stress.active = true;
    
    int stressId = Module::ProjectManager::instance().addStress(stress);
    refreshTable();
    
    // Auto-open edit dialog for new stress
    if (stressId >= 0) {
        showStressEditDialog(stressId);
    }
    
    emit signalStressesChanged();
}

void StressPanel::onEditStress() {
    auto items = tblStresses_->selectedItems();
    if (items.isEmpty()) return;
    
    int stressId = tblStresses_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
    showStressEditDialog(stressId);
}

void StressPanel::showStressEditDialog(int stressId) {
    // Use the combined WellAssignDialog which now includes stress properties
    WellAssignDialog dialog(stressId, this);
    
    if (dialog.exec() == QDialog::Accepted) {
        // Get modified assignments
        const auto& assignments = dialog.getAssignments();
        
        // Get stress properties
        QString name = dialog.getStressName();
        bool active = dialog.getStressActive();
        
        // Update stress
        auto& stressData = Module::ProjectManager::instance().stressData();
        auto* stress = stressData.getStress(stressId);
        if (stress) {
            Model::Stress updated = *stress;
            updated.name = name.toStdString();
            updated.active = active;
            updated.wellAssignments = assignments;
            
            Module::ProjectManager::instance().updateStress(stressId, updated);
            refreshTable();
            onStressSelectionChanged();
            emit signalStressesChanged();
        }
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
    
    if (has) {
        int row = items.first()->row();
        btnMoveUp_->setEnabled(row > 0);
        btnMoveDown_->setEnabled(row < tblStresses_->rowCount() - 1);
        
        int stressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();
        auto* stress = Module::ProjectManager::instance().stressData().getStress(stressId);
        
        if (stress) {
            QString info = QString("<b>%1</b><br>")
                .arg(QString::fromStdString(stress->name));
            
            info += QString("Wells: %1 total (%2 pumping, %3 monitoring)<br>")
                .arg(stress->assignedWellCount())
                .arg(stress->pumpingWellCount())
                .arg(stress->monitoringWellCount());
            
            info += QString("BCs: %1 nodes, %2 faces<br>")
                .arg(stress->assignedNodeCount())
                .arg(stress->assignedFaceCount());
            
            txtInfo_->setHtml(info);
        }
    } else {
        btnMoveUp_->setEnabled(false);
        btnMoveDown_->setEnabled(false);
        txtInfo_->setHtml("<i>Select a stress to view details</i>");
    }
}