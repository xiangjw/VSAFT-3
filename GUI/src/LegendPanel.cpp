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

  // Forward well type visibility changes
  connect(wellLegend_, &WellLegendPanel::wellTypeVisibilityChanged, this, &LegendPanel::wellTypeVisibilityChanged);

}

void LegendPanel::setMaterials(const std::vector<Model::MaterialDefinition>& materials) const {
  materialLegend_->setMaterials(materials);
}

void LegendPanel::setBoundaryConditions(const std::vector<Model::BoundaryCondition>& bcs) const {
  bcLegend_->setBoundaryConditions(bcs);
}

void LegendPanel::updateWellCounts(const int notAssigned, const int pumping, const int monitoring,
                                   const int both) const {
  wellLegend_->updateCounts(notAssigned, pumping, monitoring, both);
}


// ADD: Get material visibility states
QMap<int, bool> LegendPanel::getMaterialVisibilityStates() const {
  if (materialLegend_) {
    return materialLegend_->getVisibilityStates();
  }
  return QMap<int, bool>();
}

//  ADD: Set material visibility states
void LegendPanel::setMaterialVisibilityStates(const QMap<int, bool>& states) const {
  if (materialLegend_) {
    materialLegend_->setVisibilityStates(states);
  }
}

//  ADD: Get BC visibility states
QMap<int, bool> LegendPanel::getBCVisibilityStates() const {
  if (bcLegend_) {
    return bcLegend_->getVisibilityStates();
  }
  return QMap<int, bool>();
}

//  ADD: Set BC visibility states
void LegendPanel::setBCVisibilityStates(const QMap<int, bool>& states) const {
  if (bcLegend_) {
    bcLegend_->setVisibilityStates(states);
  }
}

//  ADD: Get well type visibility states
QMap<QString, bool> LegendPanel::getWellTypeVisibilityStates() const {
  if (wellLegend_) {
    return wellLegend_->getVisibilityStates();
  }
  return QMap<QString, bool>();
}

//  ADD: Set well type visibility states
void LegendPanel::setWellTypeVisibilityStates(const QMap<QString, bool>& states) const {
  if (wellLegend_) {
    wellLegend_->setVisibilityStates(states);
  }
}