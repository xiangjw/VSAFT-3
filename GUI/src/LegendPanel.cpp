#include "LegendPanel.h"
#include "MaterialLegendPanel.h"
#include "BoundaryLegendPanel.h"
#include "WellLegendPanel.h"
#include <QVBoxLayout>
#include <QSplitter>
#include "MaterialDefinition.h"

LegendPanel::LegendPanel(QWidget* parent) : QWidget(parent) {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(0, 0, 0, 0);
  mainLayout->setSpacing(0);

  // Use splitter to allow resizing between legend sections
  auto* splitter = new QSplitter(Qt::Vertical, this);

  // Create legend panels
  materialLegend_ = new MaterialLegendPanel(this);
  bcLegend_ = new BoundaryLegendPanel(this);
  wellLegend_ = new WellLegendPanel(this);

  splitter->addWidget(materialLegend_);
  splitter->addWidget(bcLegend_);
  splitter->addWidget(wellLegend_);

  // Set initial sizes (equal distribution)
  splitter->setSizes({100, 100, 100});

  mainLayout->addWidget(splitter);

  connect(materialLegend_, &MaterialLegendPanel::materialVisibilityChanged, this,
          &LegendPanel::materialVisibilityChanged);

  connect(materialLegend_, &MaterialLegendPanel::materialColorChanged, this, &LegendPanel::materialColorChanged);

  connect(bcLegend_, &BoundaryLegendPanel::boundaryVisibilityChanged, this, &LegendPanel::boundaryVisibilityChanged);

  connect(wellLegend_, &WellLegendPanel::wellVisibilityChanged, this, &LegendPanel::wellVisibilityChanged);

  // ✅ ADD: Forward well type visibility changes
  connect(wellLegend_, &WellLegendPanel::wellTypeVisibilityChanged, this, &LegendPanel::wellTypeVisibilityChanged);

  // ADD THIS: Forward material color changes
  connect(materialLegend_, &MaterialLegendPanel::materialColorChanged,
          this, &LegendPanel::materialColorChanged);
}

void LegendPanel::setMaterials(const std::vector<Model::MaterialDefinition>& materials) {
  materialLegend_->setMaterials(materials);
}

void LegendPanel::setBoundaryConditions(const std::vector<Model::BoundaryCondition>& bcs) {
  bcLegend_->setBoundaryConditions(bcs);
}

void LegendPanel::updateWellCounts(int notAssigned, int pumping, int monitoring, int both) {
  wellLegend_->updateCounts(notAssigned, pumping, monitoring, both);
}

// Add property legend panel implementation
void LegendPanel::setPropertyLegendVisible(bool visible) {
  // Create property legend widget if needed
  if (!propertyLegendWidget_ && visible) {
    propertyLegendWidget_ = new PropertyLegendWidget(this);

    connect(propertyLegendWidget_, &PropertyLegendWidget::settingsChanged,
            this, &LegendPanel::propertyLegendSettingsChanged);

    // Add to layout (replace material legend temporarily)
    // Or add as additional panel
  }

  if (propertyLegendWidget_) {
    propertyLegendWidget_->setVisible(visible);
  }

  // Hide material legend when showing property legend
  if (materialLegend_) {
    materialLegend_->setVisible(!visible);
  }
}

// Add at the end of the file:

// ✅ ADD: Get material visibility states
QMap<int, bool> LegendPanel::getMaterialVisibilityStates() const {
  if (materialLegend_) {
    return materialLegend_->getVisibilityStates();
  }
  return QMap<int, bool>();
}

// ✅ ADD: Set material visibility states
void LegendPanel::setMaterialVisibilityStates(const QMap<int, bool>& states) {
  if (materialLegend_) {
    materialLegend_->setVisibilityStates(states);
  }
}

// ✅ ADD: Get BC visibility states
QMap<int, bool> LegendPanel::getBCVisibilityStates() const {
  if (bcLegend_) {
    return bcLegend_->getVisibilityStates();
  }
  return QMap<int, bool>();
}

// ✅ ADD: Set BC visibility states
void LegendPanel::setBCVisibilityStates(const QMap<int, bool>& states) {
  if (bcLegend_) {
    bcLegend_->setVisibilityStates(states);
  }
}

// ✅ ADD: Get well type visibility states
QMap<QString, bool> LegendPanel::getWellTypeVisibilityStates() const {
  if (wellLegend_) {
    return wellLegend_->getVisibilityStates();
  }
  return QMap<QString, bool>();
}

// ✅ ADD: Set well type visibility states
void LegendPanel::setWellTypeVisibilityStates(const QMap<QString, bool>& states) {
  if (wellLegend_) {
    wellLegend_->setVisibilityStates(states);
  }
}