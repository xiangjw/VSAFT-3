#include "WellClassifier.h"

#include "Stress.h"

namespace WellClassifier {

Category classify(const Model::WellStressAssignment* assignment) {
  if (!assignment) return Category::NotAssigned;
  switch (assignment->activeRole()) {
    case Model::WellStressAssignment::Role::Pumping: return Category::Pumping;
    case Model::WellStressAssignment::Role::Monitoring: return Category::Monitoring;
    case Model::WellStressAssignment::Role::Both: return Category::Both;
    case Model::WellStressAssignment::Role::None: break;
  }
  return Category::NotAssigned;
}

Category classify(const Model::Stress* stress, const int wellId) {
  return classify(stress ? stress->getWellAssignment(wellId) : nullptr);
}

QString hoverLabel(const Model::Stress* stress, const int wellId) {
  return stress ? label(classify(stress, wellId)) : QString("No Active Stress");
}

QString label(const Category category) {
  switch (category) {
    case Category::Pumping: return "Pumping";
    case Category::Monitoring: return "Monitoring";
    case Category::Both: return "Pumping & Monitoring";
    case Category::NotAssigned: break;
  }
  return "Not Assigned";
}

QString visibilityKey(const Category category) {
  switch (category) {
    case Category::Pumping: return "Pumping";
    case Category::Monitoring: return "Monitoring";
    case Category::Both: return "Both";
    case Category::NotAssigned: break;
  }
  return "NotAssigned";
}

void Counts::add(const Category category) {
  switch (category) {
    case Category::Pumping: ++pumping; break;
    case Category::Monitoring: ++monitoring; break;
    case Category::Both: ++both; break;
    case Category::NotAssigned: ++notAssigned; break;
  }
}

}  // namespace WellClassifier
