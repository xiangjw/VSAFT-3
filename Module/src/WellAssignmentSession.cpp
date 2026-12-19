#include "WellAssignmentSession.h"
#include "StressData.h"
#include "WellData.h"

namespace Module {

WellAssignmentSession::WellAssignmentSession(const Model::StressData& stresses, const Model::WellData& wells,
                                             const int stressId)
    : stresses_(stresses), stressId_(stressId) {
  if (const auto* stress = stresses.getStress(stressId)) assignments_ = stress->wellAssignments;
  for (const auto& well : wells.getAllWells()) {
    if (assignments_.contains(well.id())) continue;
    Model::WellStressAssignment fresh;
    fresh.setWellId(well.id());
    fresh.setActive(false); // a well new to this stress is inactive until the user turns it on
    assignments_[well.id()] = fresh;
  }
}

bool WellAssignmentSession::stressExists() const {
  return stresses_.getStress(stressId_) != nullptr;
}

Model::WellStressAssignment* WellAssignmentSession::assignment(const int wellId) {
  const auto it = assignments_.find(wellId);
  return it == assignments_.end() ? nullptr : &it->second;
}

const Model::WellStressAssignment* WellAssignmentSession::assignment(const int wellId) const {
  const auto it = assignments_.find(wellId);
  return it == assignments_.end() ? nullptr : &it->second;
}

size_t WellAssignmentSession::openSeries(const int wellId, const WellSeries* series) {
  closeSeries();
  const auto* well = assignment(wellId);
  if (!series || !well) return 0;
  openWell_ = wellId;
  openSeries_ = series;
  auto rows = series->read(*well);
  const size_t leftOut = series->repair(rows);
  if (leftOut > 0) repaired_.insert(wellId);
  return leftOut;
}

void WellAssignmentSession::saveOpenSeries(const std::vector<Model::TimeValue>& rows) {
  if (!openSeries_) return;
  if (auto* well = assignment(openWell_)) openSeries_->write(*well, rows);
}

void WellAssignmentSession::closeSeries() {
  openWell_ = -1;
  openSeries_ = nullptr;
}

Model::Stress WellAssignmentSession::editedStress(const std::string& name) const {
  Model::Stress edited = *stresses_.getStress(stressId_);
  edited.name = name;
  edited.wellAssignments = assignments_;
  return edited;
}

} // namespace Module
