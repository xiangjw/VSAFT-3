#include "StressPanel.h"
#include <QGroupBox>
#include "ThemeLoader.h"
#include "ProjectManager.h"
#include "Stress.h"
#include "StressData.h"
#include "WellAssignDialog.h"
#include <QVBoxLayout>
#include <QTableWidget>
#include <QPushButton>
#include <QHeaderView>
#include <QMessageBox>
#include <QDialog>
#include <QCheckBox>
#include <QLabel>

StressPanel::StressPanel(QWidget* parent) : QWidget(parent) {
  setupUI();
  refreshTable();
  ensureStressSelected();
  auto& pm = Module::ProjectManager::instance();
  const auto refreshSummary = [this, &pm] { updateInfoPanel(pm.stressData().getCurrentStressId()); };
  connect(&pm, &Module::ProjectManager::bcAssignmentsChanged, this, refreshSummary);
  connect(&pm, &Module::ProjectManager::projectReplaced, this, refreshSummary);
}

void StressPanel::setupUI() {
  auto* outerLayout = new QVBoxLayout(this);
  outerLayout->setContentsMargins(0, 0, 0, 0);
  auto* group = new QGroupBox(tr("Stress scenarios"), this);
  group->setToolTip(tr("A stress is one set of well rates; each run applies the selected stress."));
  outerLayout->addWidget(group);
  auto* layout = new QVBoxLayout(group);
  layout->setSpacing(Theme::sidebarRowSpacing);

  tblStresses_ = new Theme::SidebarTable(group);
  tblStresses_->setColumnCount(3);
  tblStresses_->setHorizontalHeaderLabels({"#", "Name", "Wells"});
  tblStresses_->horizontalHeaderItem(0)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
  tblStresses_->horizontalHeaderItem(2)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
  tblStresses_->setSelectionBehavior(QAbstractItemView::SelectRows);
  tblStresses_->setSelectionMode(QAbstractItemView::SingleSelection);
  tblStresses_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  tblStresses_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
  tblStresses_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
  tblStresses_->setAlternatingRowColors(true);
  tblStresses_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
  auto* selectionLayout = new QVBoxLayout();
  selectionLayout->setSpacing(0);
  selectionLayout->addWidget(tblStresses_);
  stressSummary_ = new QLabel(group);
  stressSummary_->setTextFormat(Qt::PlainText);
  stressSummary_->setWordWrap(true);
  Theme::setRole(stressSummary_, "stressSummary");
  selectionLayout->addWidget(stressSummary_);
  layout->addLayout(selectionLayout);

  // Buttons - COMPACT
  auto* btnLayout = new QHBoxLayout();
  btnLayout->setSpacing(Theme::sidebarRowSpacing);

  btnAdd_ = new QPushButton("Add", this);
  btnEdit_ = new QPushButton("Edit", this);
  btnDuplicate_ = new QPushButton("Copy", this);
  btnRemove_ = new QPushButton("Delete", this);

  btnEdit_->setEnabled(false);
  btnDuplicate_->setEnabled(false);
  btnRemove_->setEnabled(false);

  btnLayout->addWidget(btnAdd_, 1);
  btnLayout->addWidget(btnEdit_, 1);
  btnLayout->addWidget(btnDuplicate_, 1);
  btnLayout->addWidget(btnRemove_, 1);

  layout->addLayout(btnLayout);

  // Connect signals
  connect(btnAdd_, &QPushButton::clicked, this, &StressPanel::onAddStress);
  connect(btnEdit_, &QPushButton::clicked, this, &StressPanel::onEditStress);
  connect(btnDuplicate_, &QPushButton::clicked, this, &StressPanel::onDuplicateStress);
  connect(btnRemove_, &QPushButton::clicked, this, &StressPanel::onRemoveStress);
  connect(tblStresses_, &QTableWidget::itemSelectionChanged, this, &StressPanel::onStressSelectionChanged);
  connect(tblStresses_, &QTableWidget::cellDoubleClicked, this, &StressPanel::onEditStress);
}


void StressPanel::onAddStress() {
  auto& stressData = Module::ProjectManager::instance().stressData();

  // Generate name based on current count
  int count = stressData.getStressCount();
  QString newName = QString("Stress%1").arg(count + 1, 2, 10, QChar('0'));

  // Create new stress
  Model::Stress newStress;
  newStress.name = newName.toStdString();
  newStress.active = true;

  int newId = Module::ProjectManager::instance().addStress(newStress); // not undoable: clears the history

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
  if (items.isEmpty())
    return;

  int stressId = tblStresses_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
  showStressEditDialog(stressId);
}

void StressPanel::showStressEditDialog(const int stressId) {
  // Use the combined WellAssignDialog which now includes stress properties
  WellAssignDialog dialog(stressId, this);

  if (dialog.exec() == QDialog::Accepted) {
    // Get modified assignments
    const auto& assignments = dialog.getAssignments();

    // Get stress properties
    QString name = dialog.getStressName();

    // Update stress
    auto& stressData = Module::ProjectManager::instance().stressData();
    if (const auto* stress = stressData.getStress(stressId)) {
      Model::Stress updated = *stress;
      updated.name = name.toStdString();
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
  if (items.isEmpty())
    return;

  int stressId = tblStresses_->item(items.first()->row(), 0)->data(Qt::UserRole).toInt();
  auto* stress = Module::ProjectManager::instance().stressData().getStress(stressId);
  if (!stress)
    return;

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

  // Cannot remove last stress - ALWAYS enforce this rule
  if (!stressData.canRemoveStress(stressId)) {
    QMessageBox::warning(this, "Cannot Delete Stress",
                         "Cannot remove the only remaining stress period.\n\n"
                         "At least one stress period must exist for BC and well assignments.");
    return;
  }

  // Confirm deletion
  auto reply = QMessageBox::question(this, "Delete Stress", "Are you sure you want to delete this stress period?",
                                     QMessageBox::Yes | QMessageBox::No);

  if (reply == QMessageBox::Yes) {
    if (Module::ProjectManager::instance().removeStress(stressId)) { // not undoable: clears the history
      refreshTable();
      emit signalStressesChanged();

      // Auto-select another stress (there must be at least one)
      if (const auto* newCurrent = stressData.getCurrentStress()) {
        emit signalCurrentStressChanged(newCurrent->id);
      }
    }
  }
}

void StressPanel::onStressSelectionChanged() {
  int row = tblStresses_->currentRow();

  // ALWAYS keep a stress selected - prevent deselection
  if (row < 0 && tblStresses_->rowCount() > 0) {
    tblStresses_->selectRow(0);
    row = 0;
  }

  // Update button states
  bool hasSelection = row >= 0;
  btnEdit_->setEnabled(hasSelection);
  btnDuplicate_->setEnabled(hasSelection);

  // Remove button: disabled if only one stress exists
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
  const QSignalBlocker blocker(tblStresses_);
  tblStresses_->setRowCount(0);

  auto& stressData = Module::ProjectManager::instance().stressData();
  const auto& allStresses = stressData.getAllStresses();

  for (size_t i = 0; i < allStresses.size(); ++i) {
    const auto& stress = allStresses[i];
    int row = tblStresses_->rowCount();
    tblStresses_->insertRow(row);

    // Column 0: Order number
    auto* numberItem = new QTableWidgetItem(QString::number(i + 1));
    numberItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    tblStresses_->setItem(row, 0, numberItem);

    // Column 1: Name
    QString name = QString::fromStdString(stress.name);
    if (name.isEmpty()) {
      name = QString("Stress%1").arg(i + 1, 2, 10, QChar('0'));
    }
    tblStresses_->setItem(row, 1, new QTableWidgetItem(name));

    // Column 2: Well count
    int wellCount = stress.assignedWellCount();
    auto* wellsItem = new QTableWidgetItem(QString::number(wellCount));
    wellsItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    tblStresses_->setItem(row, 2, wellsItem);

    // Store stress ID
    tblStresses_->item(row, 0)->setData(Qt::UserRole, stress.id);
  }

  // ALWAYS select a stress (there must be at least one)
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
    currentStressId = firstStressId;
  }
  const bool hasSelection = tblStresses_->currentRow() >= 0;
  btnEdit_->setEnabled(hasSelection);
  btnDuplicate_->setEnabled(hasSelection);
  btnRemove_->setEnabled(hasSelection && stressData.canRemoveStress(currentStressId));
  updateInfoPanel(currentStressId);
  if (hasSelection) emit signalCurrentStressChanged(currentStressId);
}

void StressPanel::ensureStressSelected() {
  auto& stressData = Module::ProjectManager::instance().stressData();

  // There must always be at least one stress
  if (stressData.getStressCount() == 0) {
    qWarning() << "ERROR: No stress periods exist! Creating default stress.";

    // Create emergency default stress
    Model::Stress defaultStress;
    defaultStress.name = "Stress01";
    defaultStress.active = true;
    Module::ProjectManager::instance().addStress(defaultStress);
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

void StressPanel::updateInfoPanel(const int stressId) const {
  auto& stressData = Module::ProjectManager::instance().stressData();
  const auto* stress = stressData.getStress(stressId);

  if (!stress) {
    stressSummary_->setText(tr("No stress selected"));
    return;
  }

  stressSummary_->setText(tr("%1 · %2 · %3 boundary-condition nodes assigned")
                              .arg(QString::fromStdString(stress->name),
                                   stress->active ? tr("Active") : tr("Inactive"))
                              .arg(stress->nodeBCAssignments.size()));
}
