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

std::vector<Model::TimeValue> WellAssignmentSession::openSeries(const int wellId, const WellSeries* series) {
  closeSeries();
  const auto* well = assignment(wellId);
  if (!series || !well) return {};
  open_ = OpenSeries{wellId, series};
  return series->read(*well);
}

void WellAssignmentSession::markRepaired(const int wellId) {
  repaired_.insert(wellId);
}

void WellAssignmentSession::saveOpenSeries(const std::vector<Model::TimeValue>& rows) {
  if (!open_) return;
  if (auto* well = assignment(open_->wellId)) open_->series->write(*well, rows);
}

void WellAssignmentSession::closeSeries() {
  open_.reset();
}

std::string WellAssignmentSession::problemAfterSetting(const int wellId, const WellSeries& series,
                                                       const std::vector<Model::TimeValue>& rows) const {
  const auto* well = assignment(wellId);
  return well ? well->problemAfterSetting(series, rows) : std::string();
}

std::optional<Model::Stress> WellAssignmentSession::editedStress(const std::string& name) const {
  const auto* stored = stresses_.getStress(stressId_);
  if (!stored) return std::nullopt;
  Model::Stress edited = *stored;
  edited.name = name;
  edited.wellAssignments = assignments_;
  return edited;
}

} // namespace Module
