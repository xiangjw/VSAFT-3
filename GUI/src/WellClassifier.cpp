#include "WellClassifier.h"

#include "Stress.h"

namespace WellClassifier {

namespace {
Category classifyFlags(const bool present, const bool active, const bool pumping, const bool monitoring) {
  if (!present || !active) return Category::NotAssigned;
  if (pumping && monitoring) return Category::Both;
  if (pumping) return Category::Pumping;
  if (monitoring) return Category::Monitoring;
  return Category::NotAssigned;  // active but neither pumping nor monitoring
}
}  // namespace

Category classify(const Model::WellStressAssignment* assignment) {
  return classifyFlags(assignment != nullptr, assignment && assignment->isActive(),
                       assignment && assignment->hasPumping(), assignment && assignment->isMonitoring());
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
