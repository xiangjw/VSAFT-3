#include "LegendPanel.h"
#include "MaterialLegendPanel.h"
#include "BoundaryLegendPanel.h"
#include "WellLegendPanel.h"
#include <QVBoxLayout>
#include "ThemeLoader.h"
#include <QSplitter>
#include "MaterialDefinition.h"
#include "ProjectManager.h"
#include "WellClassifier.h"

LegendPanel::LegendPanel(QWidget* parent) : QWidget(parent) {
  auto* mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(0, 0, 0, 0);
  mainLayout->setSpacing(Theme::sidebarRowSpacing);

  // Stacked top-aligned; each section is as tall as its content
  materialLegend_ = new MaterialLegendPanel(this);
  bcLegend_ = new BoundaryLegendPanel(this);
  wellLegend_ = new WellLegendPanel(this);

  mainLayout->addWidget(materialLegend_);
  mainLayout->addWidget(bcLegend_);
  mainLayout->addWidget(wellLegend_);
  mainLayout->addStretch();

  connect(materialLegend_, &MaterialLegendPanel::materialVisibilityChanged, this,
          &LegendPanel::materialVisibilityChanged);

  connect(materialLegend_, &MaterialLegendPanel::materialColorChanged, this, &LegendPanel::materialColorChanged);

  connect(bcLegend_, &BoundaryLegendPanel::boundaryVisibilityChanged, this, &LegendPanel::boundaryVisibilityChanged);
  connect(bcLegend_, &BoundaryLegendPanel::bcColorChanged, this, &LegendPanel::boundaryColorChanged);

  connect(wellLegend_, &WellLegendPanel::wellVisibilityChanged, this, &LegendPanel::wellVisibilityChanged);

  // Forward well type visibility changes
  connect(wellLegend_, &WellLegendPanel::wellTypeVisibilityChanged, this, &LegendPanel::wellTypeVisibilityChanged);

}

void LegendPanel::setMaterials(const std::vector<Model::MaterialDefinition>& materials, const bool keepVisibility) {
  materialLegend_->setMaterials(materials, keepVisibility);
  emit materialVisibilityReset(materialLegend_->getVisibilityStates());
  layout()->invalidate();
}

void LegendPanel::setBoundaryConditions(const std::vector<Model::BoundaryCondition>& bcs, const bool keepVisibility) {
  bcLegend_->setBoundaryConditions(bcs, keepVisibility);
  emit boundaryVisibilityReset(bcLegend_->getVisibilityStates());
  layout()->invalidate();
}

void LegendPanel::updateWellCounts(const int notAssigned, const int pumping, const int monitoring,
                                   const int both) const {
  wellLegend_->updateCounts(notAssigned, pumping, monitoring, both);
}

void LegendPanel::refreshWellCounts() const {
  auto& wellData = Module::ProjectManager::instance().wellData();
  auto& stressData = Module::ProjectManager::instance().stressData();

  const auto& allWells = wellData.getAllWells();
  const Model::Stress* currentStress = stressData.getCurrentStress();

  WellClassifier::Counts counts;
  for (const auto& well : allWells) counts.add(WellClassifier::classify(currentStress, well.id()));
  updateWellCounts(counts.notAssigned, counts.pumping, counts.monitoring, counts.both);
}

// ADD: Get material visibility states
QMap<int, bool> LegendPanel::getMaterialVisibilityStates() const {
  if (materialLegend_) {
    return materialLegend_->getVisibilityStates();
  }
  return {};
}

//  ADD: Set material visibility states
void LegendPanel::setMaterialVisibilityStates(const QMap<int, bool>& states) {
  if (materialLegend_) {
    materialLegend_->setVisibilityStates(states);
    emit materialVisibilityReset(materialLegend_->getVisibilityStates());
  }
}

//  ADD: Get BC visibility states
QMap<int, bool> LegendPanel::getBCVisibilityStates() const {
  if (bcLegend_) {
    return bcLegend_->getVisibilityStates();
  }
  return {};
}

//  ADD: Set BC visibility states
void LegendPanel::setBCVisibilityStates(const QMap<int, bool>& states) {
  if (bcLegend_) {
    bcLegend_->setVisibilityStates(states);
    emit boundaryVisibilityReset(bcLegend_->getVisibilityStates());
  }
}

//  ADD: Get well type visibility states
QMap<QString, bool> LegendPanel::getWellTypeVisibilityStates() const {
  if (wellLegend_) {
    return wellLegend_->getVisibilityStates();
  }
  return {};
}

//  ADD: Set well type visibility states
void LegendPanel::setWellTypeVisibilityStates(const QMap<QString, bool>& states) const {
  if (wellLegend_) {
    wellLegend_->setVisibilityStates(states);
  }
}
