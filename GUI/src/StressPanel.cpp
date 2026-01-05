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
    ensureStressSelected();
}

void StressPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 5);
    
    auto* infoLabel = new QLabel(
        "<b>Stress</b><br>"
        "<i>with BC and well assignments.</i>",
        this);
    infoLabel->setWordWrap(true);
    layout->addWidget(infoLabel);
    
    // Table - DYNAMIC SIZE
    tblStresses_ = new QTableWidget(this);
    tblStresses_->setColumnCount(3);
    tblStresses_->setHorizontalHeaderLabels({"#", "Name", "Wells"});
    tblStresses_->setSelectionBehavior(QAbstractItemView::SelectRows);
    tblStresses_->setSelectionMode(QAbstractItemView::SingleSelection);
    tblStresses_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tblStresses_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    tblStresses_->setAlternatingRowColors(true);
    tblStresses_->setColumnWidth(0, 20);
    tblStresses_->setColumnWidth(2, 40);
    // REMOVE setMaximumWidth
    tblStresses_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tblStresses_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    layout->addWidget(tblStresses_);
    
    // Buttons - NO MOVE BUTTONS, FULL WORDS
    auto* btnLayout = new QHBoxLayout();
    
    btnAdd_ = new QPushButton("Add", this);      // Full word
    btnEdit_ = new QPushButton("Edit", this);    // Full word
    btnDuplicate_ = new QPushButton("Duplicate", this);  // Full word
    btnRemove_ = new QPushButton("Remove", this);  // Full word
    
    btnEdit_->setEnabled(false);
    btnDuplicate_->setEnabled(false);
    btnRemove_->setEnabled(false);
    
    btnLayout->addWidget(btnAdd_);
    btnLayout->addWidget(btnEdit_);
    btnLayout->addWidget(btnDuplicate_);
    btnLayout->addWidget(btnRemove_);
    btnLayout->addStretch();
    
    layout->addLayout(btnLayout);
    
    // Info - DYNAMIC WIDTH
    txtInfo_ = new QTextEdit(this);
    txtInfo_->setReadOnly(true);
    txtInfo_->setMaximumHeight(80);
    txtInfo_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    txtInfo_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    txtInfo_->setHtml("<i>Select a stress to view details</i>");
    layout->addWidget(txtInfo_);
    
    layout->addStretch();
    
    // Connect signals - REMOVE MOVE BUTTON CONNECTIONS
    connect(btnAdd_, &QPushButton::clicked, this, &StressPanel::onAddStress);
    connect(btnEdit_, &QPushButton::clicked, this, &StressPanel::onEditStress);
    connect(btnDuplicate_, &QPushButton::clicked, this, &StressPanel::onDuplicateStress);
    connect(btnRemove_, &QPushButton::clicked, this, &StressPanel::onRemoveStress);
    connect(tblStresses_, &QTableWidget::itemSelectionChanged, this, &StressPanel::onStressSelectionChanged);
    connect(tblStresses_, &QTableWidget::cellDoubleClicked, this, &StressPanel::onEditStress);
}


void StressPanel::onAddStress() {
    auto& stressData = Module::ProjectManager::instance().stressData();
    
    // ✅ Generate name based on current count
    int count = stressData.getStressCount();
    QString newName = QString("Stress%1").arg(count + 1, 2, 10, QChar('0'));
    
    // Create new stress
    Model::Stress newStress;
    newStress.name = newName.toStdString();
    newStress.active = true;
    
    int newId = stressData.addStress(newStress);
    
    refreshTable();
    emit signalStressesChanged();
    
    // Select the newly added stress
    for (int row = 0; row < tblStresses_->rowCount(); ++row) {
        int rowStressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();
        if (rowStressId == newId) {
            tblStresses_->selectRow(row);
            stressData.setCurrentStress(newId);
            emit signalCurrentStressChanged(newId);
            break;
        }
    }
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
        // ✅ REMOVED: getStressActive() - not needed, keep existing active state
        
        // Update stress
        auto& stressData = Module::ProjectManager::instance().stressData();
        auto* stress = stressData.getStress(stressId);
        if (stress) {
            Model::Stress updated = *stress;
            updated.name = name.toStdString();
            // ✅ Keep existing active state (don't modify it in this dialog)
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
    int row = tblStresses_->currentRow();
    if (row < 0)
      return;

    int stressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();

    auto& stressData = Module::ProjectManager::instance().stressData();

    // ✅ FIXED: Cannot remove last stress - ALWAYS enforce this rule
    if (!stressData.canRemoveStress(stressId)) {
      QMessageBox::warning(this, "Cannot Remove Stress",
                           "Cannot remove the only remaining stress period.\n\n"
                           "At least one stress period must exist for BC and well assignments.");
      return;
    }

    // Confirm deletion
    auto reply = QMessageBox::question(this, "Remove Stress", "Are you sure you want to remove this stress period?",
                                       QMessageBox::Yes | QMessageBox::No);

    if (reply == QMessageBox::Yes) {
      if (stressData.removeStress(stressId)) {
        refreshTable();
        emit signalStressesChanged();

        // ✅ Auto-select another stress (there must be at least one)
        const auto* newCurrent = stressData.getCurrentStress();
        if (newCurrent) {
          emit signalCurrentStressChanged(newCurrent->id);
        }
      }
    }
  }

void StressPanel::onStressSelectionChanged() {
    int row = tblStresses_->currentRow();

    // ✅ FIXED: ALWAYS keep a stress selected - prevent deselection
    if (row < 0 && tblStresses_->rowCount() > 0) {
      tblStresses_->selectRow(0);
      row = 0;
    }

    // Update button states
    bool hasSelection = (row >= 0);
    btnEdit_->setEnabled(hasSelection);
    btnDuplicate_->setEnabled(hasSelection);

    // ✅ Remove button: disabled if only one stress exists
    auto& stressData = Module::ProjectManager::instance().stressData();
    if (hasSelection) {
      int stressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();
      btnRemove_->setEnabled(stressData.canRemoveStress(stressId));
    } else {
      btnRemove_->setEnabled(false);
    }

    // Update current stress and emit signal
    if (hasSelection) {
      int stressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();
      stressData.setCurrentStress(stressId);
      emit signalCurrentStressChanged(stressId);

      // Update info panel
      updateInfoPanel(stressId);
    }
  }

void StressPanel::refreshTable() {
    tblStresses_->setRowCount(0);

    auto& stressData = Module::ProjectManager::instance().stressData();
    const auto& allStresses = stressData.getAllStresses();

    for (size_t i = 0; i < allStresses.size(); ++i) {
      const auto& stress = allStresses[i];
      int row = tblStresses_->rowCount();
      tblStresses_->insertRow(row);

      // Column 0: Order number
      tblStresses_->setItem(row, 0, new QTableWidgetItem(QString::number(i + 1)));

      // Column 1: Name
      QString name = QString::fromStdString(stress.name);
      if (name.isEmpty()) {
        name = QString("Stress%1").arg(i + 1, 2, 10, QChar('0'));
      }
      tblStresses_->setItem(row, 1, new QTableWidgetItem(name));

      // Column 2: Well count
      int wellCount = stress.assignedWellCount();
      tblStresses_->setItem(row, 2, new QTableWidgetItem(QString::number(wellCount)));

      // Store stress ID
      tblStresses_->item(row, 0)->setData(Qt::UserRole, stress.id);
    }

    // ✅ ALWAYS select a stress (there must be at least one)
    int currentStressId = stressData.getCurrentStressId();

    bool found = false;
    for (int row = 0; row < tblStresses_->rowCount(); ++row) {
      int rowStressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();
      if (rowStressId == currentStressId) {
        tblStresses_->selectRow(row);
        found = true;
        break;
      }
    }

    // If current stress not found, select first (there's always at least one)
    if (!found && tblStresses_->rowCount() > 0) {
      tblStresses_->selectRow(0);
      int firstStressId = tblStresses_->item(0, 0)->data(Qt::UserRole).toInt();
      stressData.setCurrentStress(firstStressId);
      emit signalCurrentStressChanged(firstStressId);
    }
  }

void StressPanel::ensureStressSelected() {
    auto& stressData = Module::ProjectManager::instance().stressData();

    // ✅ There must always be at least one stress
    if (stressData.getStressCount() == 0) {
      qWarning() << "ERROR: No stress periods exist! Creating default stress.";

      // Create emergency default stress
      Model::Stress defaultStress;
      defaultStress.name = "Stress01";
      defaultStress.active = true;
      stressData.addStress(defaultStress);
    }

    // Ensure one is selected
    int currentStressId = stressData.getCurrentStressId();

    if (currentStressId < 0) {
      const auto& allStresses = stressData.getAllStresses();
      if (!allStresses.empty()) {
        int firstStressId = allStresses[0].id;
        stressData.setCurrentStress(firstStressId);
        currentStressId = firstStressId;
      }
    }

    // Select the row in the table
    if (currentStressId >= 0) {
      for (int row = 0; row < tblStresses_->rowCount(); ++row) {
        int rowStressId = tblStresses_->item(row, 0)->data(Qt::UserRole).toInt();
        if (rowStressId == currentStressId) {
          tblStresses_->selectRow(row);
          emit signalCurrentStressChanged(currentStressId);
          updateInfoPanel(currentStressId);
          break;
        }
      }
    }
  }

void StressPanel::updateInfoPanel(int stressId) {
    auto& stressData = Module::ProjectManager::instance().stressData();
    const auto* stress = stressData.getStress(stressId);
    
    if (!stress) {
        txtInfo_->setHtml("<i>No stress selected</i>");
        return;
    }
    
    // Build info HTML
    QString html;
    html += QString("<b>%1</b><br>").arg(QString::fromStdString(stress->name));
    html += QString("Status: <span style='color:%1'>%2</span><br>")
                .arg(stress->active ? "green" : "red")
                .arg(stress->active ? "Active" : "Inactive");
    html += "<br>";
    
    // Well assignments
    int wellCount = static_cast<int>(stress->wellAssignments.size());
    html += QString("<b>Wells Assigned:</b> %1<br>").arg(wellCount);
    
    // BC assignments
    int nodeCount = static_cast<int>(stress->nodeBCAssignments.size());
    html += QString("<b>BC Nodes:</b> %1<br>").arg(nodeCount);
    
    
    txtInfo_->setHtml(html);
}
