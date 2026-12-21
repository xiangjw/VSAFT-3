#include "BCManagerPanel.h"
#include <QGroupBox>
#include "BCDefinitionDialog.h"
#include "ProjectManager.h"
#include "ProjectRefreshNotifier.h"
#include "ThemeLoader.h"
#include "Types.h"
#include "BoundaryConditionData.h"
#include "Stress.h"
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QLabel>

BCManagerPanel::BCManagerPanel(QWidget* parent, ProjectRefreshNotifier* refreshNotifier)
  : QWidget(parent) {
  setupUI();
  refreshBCList();
  if (refreshNotifier) {
    connect(refreshNotifier, &ProjectRefreshNotifier::ready, this, &BCManagerPanel::refreshFromProject);
  }
}

void BCManagerPanel::refreshFromProject() {
  refreshBCList();
  if (const Model::Stress* current = Module::ProjectManager::instance().stressData().getCurrentStress()) {
    updateBCUsage(current->nodeBCAssignments);
  }
}

void BCManagerPanel::setupUI() {
  auto* outerLayout = new QVBoxLayout(this);
  outerLayout->setContentsMargins(0, 0, 0, 0);
  auto* group = new QGroupBox(tr("Boundary Conditions"), this);
  outerLayout->addWidget(group);
  auto* mainLayout = new QVBoxLayout(group);
  mainLayout->setSpacing(4);

  // BC Table
  bcTable_ = new Theme::SidebarTable(group, COL_COLOR);
  bcTable_->setColumnCount(4);
  bcTable_->setHorizontalHeaderLabels({"Name", "Color", "Type", "Nodes"});
  bcTable_->horizontalHeaderItem(COL_COLOR)->setTextAlignment(Qt::AlignCenter);
  bcTable_->horizontalHeaderItem(COL_NODES)->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
  bcTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
  bcTable_->setSelectionMode(QAbstractItemView::SingleSelection);
  bcTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  bcTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
  bcTable_->horizontalHeader()->setSectionResizeMode(COL_NAME, QHeaderView::Stretch);
  bcTable_->setAlternatingRowColors(true);

  connect(bcTable_, &QTableWidget::itemSelectionChanged,
          this, &BCManagerPanel::onBCTableSelectionChanged);
  connect(bcTable_, &QTableWidget::cellDoubleClicked,
          this, &BCManagerPanel::onBCTableCellDoubleClicked);

  mainLayout->addWidget(bcTable_);

  // Button Layout
  auto* buttonLayout = new QGridLayout();
  buttonLayout->setSpacing(Theme::sidebarFieldSpacing);

  addButton_ = new QPushButton("Add", this);
  editButton_ = new QPushButton("Edit", this);
  deleteButton_ = new QPushButton("Delete", this);
  assignButton_ = new QPushButton("Assign", this);

  connect(addButton_, &QPushButton::clicked, this, &BCManagerPanel::onAddBCClicked);
  connect(editButton_, &QPushButton::clicked, this, &BCManagerPanel::onEditBCClicked);
  connect(deleteButton_, &QPushButton::clicked, this, &BCManagerPanel::onDeleteBCClicked);
  connect(assignButton_, &QPushButton::clicked, this, &BCManagerPanel::onAssignToNodesClicked);

  buttonLayout->addWidget(addButton_, 0, 0);
  buttonLayout->addWidget(editButton_, 0, 1);
  buttonLayout->addWidget(deleteButton_, 0, 2);
  buttonLayout->addWidget(assignButton_, 0, 3);
  for (int column = 0; column < 4; ++column)
    buttonLayout->setColumnStretch(column, 1);

  mainLayout->addLayout(buttonLayout);

  // Initial button states
  editButton_->setEnabled(false);
  deleteButton_->setEnabled(false);
  assignButton_->setEnabled(false);
  for (auto* b : {editButton_, deleteButton_, assignButton_})
    b->setToolTip(tr("Select a boundary condition in the table first"));
}

void BCManagerPanel::populateAssignCombo(QComboBox* combo) {
  if (!combo) return;

  // Save current selection
  int currentBCId = combo->currentData().toInt();

  // Block signals during update
  combo->blockSignals(true);

  // Clear and repopulate
  combo->clear();

  // Always add "(Remove BC)" option first
  combo->addItem("(Remove BC)", -1);
  combo->insertSeparator(1);

  // Add all BCs from ProjectManager
  auto& bcData = Module::ProjectManager::instance().bcData();
  const auto& allBCs = bcData.getAllBCs();

  for (const auto& bc : allBCs) {
    QString displayName = QString::fromStdString(bc.getName());

    // Get BC type for display
    QString typeStr = QString::fromStdString(Model::bcTypeToString(bc.getType()));
    QString fullName = QString("%1 (%2)").arg(displayName).arg(typeStr);

    combo->addItem(fullName, bc.getId());
  }

  // Restore selection if still valid
  int index = combo->findData(currentBCId);
  if (index >= 0) {
    combo->setCurrentIndex(index);
  } else {
    combo->setCurrentIndex(0); // Default to "(Remove BC)"
  }

  combo->blockSignals(false);
}

void BCManagerPanel::refreshBCList() const {
  updateBCTable();
}

void BCManagerPanel::updateBCTable() const {
  bcTable_->clearContents();
  bcTable_->setRowCount(0);

  auto& pm = Module::ProjectManager::instance();
  const auto& bcData = pm.bcData();
  const auto& allBCs = bcData.getAllBCs();

  // Get current stress for node counts
  const auto& stressData = pm.stressData();
  const Model::Stress* currentStress = stressData.getCurrentStress();

  bcTable_->setRowCount(static_cast<int>(allBCs.size()));

  for (size_t i = 0; i < allBCs.size(); ++i) {
    const auto& bc = allBCs[i];
    int row = static_cast<int>(i);

    auto* nameItem = new QTableWidgetItem(QString::fromStdString(bc.getName()));
    nameItem->setData(Qt::UserRole, bc.getId());
    bcTable_->setItem(row, COL_NAME, nameItem);

    unsigned char r, g, b;
    bc.getColor(r, g, b);
    auto* colorItem = new QTableWidgetItem();
    colorItem->setIcon(Theme::colorSwatch(ColorUtils::boundaryDisplayColor(QColor(r, g, b))));
    bcTable_->setItem(row, COL_COLOR, colorItem);

    // Type column
    auto* typeItem = new QTableWidgetItem(
        QString::fromStdString(Model::bcTypeToString(bc.getType())));
    bcTable_->setItem(row, COL_TYPE, typeItem);

    // Nodes column (count from current stress)
    int nodeCount = 0;
    if (currentStress) {
      nodeCount = bcData.countNodesWithBC(bc.getId(), currentStress->nodeBCAssignments);
    }
    auto* nodesItem = new QTableWidgetItem(QString::number(nodeCount));
    nodesItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    bcTable_->setItem(row, COL_NODES, nodesItem);
  }
}

int BCManagerPanel::getSelectedBCId() const {
  auto selectedItems = bcTable_->selectedItems();
  if (selectedItems.isEmpty()) {
    return -1;
  }

  int row = selectedItems.first()->row();
  return bcTable_->item(row, COL_NAME)->data(Qt::UserRole).toInt();
}

void BCManagerPanel::onAddBCClicked() {
  showBCDialog(-1);
}

void BCManagerPanel::onEditBCClicked() {
  int bcId = getSelectedBCId();
  if (bcId < 0) {
    return;
  }

  showBCDialog(bcId);
}

void BCManagerPanel::onDeleteBCClicked() {
  int bcId = getSelectedBCId();
  if (bcId < 0) {
    return;
  }

  auto& pm = Module::ProjectManager::instance();
  const auto* bc = pm.bcData().getBC(bcId);
  if (!bc) {
    return;
  }

  QString bcName = QString::fromStdString(bc->getName());

  const int nodeCount = pm.bcAssignedNodeCount(bcId);

  QString message = QString("Delete BC '%1'?").arg(bcName);
  if (nodeCount > 0) {
    message += QString("\n\nThis will remove BC assignments from %1 node(s) across all stresses.").arg(nodeCount);
  }

  auto reply = QMessageBox::question(this, "Delete BC", message, QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

  if (reply == QMessageBox::Yes) {
    // Undoable; Module also clears the assignments and emits bcsChanged/bcAssignmentsChanged.
    if (!pm.removeBC(bcId)) {
      QMessageBox::warning(this, "Delete Failed", "Failed to delete boundary condition.");
    }
  }
}

void BCManagerPanel::onAssignToNodesClicked() {
  int bcId = getSelectedBCId();
  if (bcId < 0) {
    return;
  }

  emit assignBCRequested(bcId);
}

void BCManagerPanel::onBCTableSelectionChanged() {
  int bcId = getSelectedBCId();
  bool hasSelection = bcId >= 0;

  editButton_->setEnabled(hasSelection);
  deleteButton_->setEnabled(hasSelection);
  assignButton_->setEnabled(hasSelection);
  const QString why = hasSelection ? QString() : tr("Select a boundary condition in the table first");
  for (auto* b : {editButton_, deleteButton_, assignButton_}) b->setToolTip(why);

  if (hasSelection) {
    emit bcSelectionChanged(bcId);
  }
}

void BCManagerPanel::onBCTableCellDoubleClicked(const int row, const int column) {
  Q_UNUSED(column);

  int bcId = bcTable_->item(row, COL_NAME)->data(Qt::UserRole).toInt();
  showBCDialog(bcId);
}

void BCManagerPanel::showBCDialog(const int bcId) {
  auto* dialog = new BCDefinitionDialog(bcId, this);

  if (dialog->exec() == QDialog::Accepted) {}

  dialog->deleteLater();
}

void BCManagerPanel::updateBCUsage(const std::map<long, int>& nodeBCMap) const {
  // Count nodes for each BC
  std::unordered_map<int, int> bcNodeCount;
  for (const auto& [nodeId, bcId] : nodeBCMap) {
    bcNodeCount[bcId]++;
  }

  // Update the table
  for (int row = 0; row < bcTable_->rowCount(); ++row) {
    int bcId = bcTable_->item(row, COL_NAME)->data(Qt::UserRole).toInt();
    int nodeCount = bcNodeCount[bcId];

    // Update node count
    bcTable_->item(row, COL_NODES)->setText(QString::number(nodeCount));
  }
}
