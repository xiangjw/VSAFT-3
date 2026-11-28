#include "LegendPanel.h"
#include "MaterialLegendPanel.h"
#include "BoundaryLegendPanel.h"
#include "WellLegendPanel.h"
#include <QVBoxLayout>
#include "ThemeLoader.h"
#include <QSplitter>
#include "MaterialDefinition.h"
#include "ProjectManager.h"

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

void LegendPanel::setMaterials(const std::vector<Model::MaterialDefinition>& materials) const {
  materialLegend_->setMaterials(materials);
  layout()->invalidate();
}

void LegendPanel::setBoundaryConditions(const std::vector<Model::BoundaryCondition>& bcs) const {
  bcLegend_->setBoundaryConditions(bcs);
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

  int notAssigned = 0; // ✅ Wells NOT in stress OR inactive
  int pumpingOnly = 0; // ✅ Active + pumping only
  int monitoringOnly = 0; // ✅ Active + monitoring only
  int both = 0; // ✅ Active + both pumping and monitoring

  if (!currentStress) {
    // NO STRESS SELECTED - all wells are "not assigned"
    notAssigned = static_cast<int>(allWells.size());
  } else {
    // Has active stress - count based on assignments
    for (const auto& well : allWells) {
      const auto* assignment = currentStress->getWellAssignment(well.id());

      // ✅ NOT ASSIGNED if:
      // 1. Well not in stress's wellAssignments map, OR
      // 2. Well is in map but NOT active (inactive = user keeping data for later)
      if (!assignment || !assignment->isActive()) {
        notAssigned++;
        continue;
      }

      // ✅ ASSIGNED = Well is ACTIVE AND has pumping/monitoring data
      bool hasPumping = assignment->hasPumping();
      bool hasMonitoring = assignment->isMonitoring();

      if (hasPumping && hasMonitoring) {
        both++;
      } else if (hasPumping) {
        pumpingOnly++;
      } else if (hasMonitoring) {
        monitoringOnly++;
      } else {
        // ✅ Edge case: Active but no pumping/monitoring data
        // Treat as "not assigned" (shouldn't happen in normal usage)
        notAssigned++;
      }
    }
  }
  updateWellCounts(notAssigned, pumpingOnly, monitoringOnly, both);
}

// ADD: Get material visibility states
QMap<int, bool> LegendPanel::getMaterialVisibilityStates() const {
  if (materialLegend_) {
    return materialLegend_->getVisibilityStates();
  }
  return {};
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
  return {};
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
  return {};
}

//  ADD: Set well type visibility states
void LegendPanel::setWellTypeVisibilityStates(const QMap<QString, bool>& states) const {
  if (wellLegend_) {
    wellLegend_->setVisibilityStates(states);
  }
}
