#include "WellClassifier.h"

namespace WellClassifier {

Category classify(const bool present, const bool active, const bool pumping, const bool monitoring) {
  if (!present || !active) return Category::NotAssigned;
  if (pumping && monitoring) return Category::Both;
  if (pumping) return Category::Pumping;
  if (monitoring) return Category::Monitoring;
  return Category::NotAssigned;  // active but neither pumping nor monitoring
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
