#include "WellClassifier.h"

#include "Stress.h"

#include <iterator>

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

namespace {

// One row per category, indexed by int(Category): the single place a new category must be described.
struct CategoryInfo {
  const char* label;        // hover text
  const char* legendLabel;  // legend row name
  int red, green, blue;
  const char* key;          // saved in projects: do not change
  int Counts::*countField;  // pointer to this category's field in Counts
};

constexpr CategoryInfo kInfo[] = {
    {"Not Assigned", "Not Assigned", 128, 128, 128, "NotAssigned", &Counts::notAssigned},
    {"Pumping", "Pumping Wells", 255, 0, 0, "Pumping", &Counts::pumping},
    {"Monitoring", "Monitoring Wells", 0, 0, 255, "Monitoring", &Counts::monitoring},
    {"Pumping & Monitoring", "Pumping & Monitoring", 255, 128, 0, "Both", &Counts::both},
};
// Row count only: row order and duplicates are pinned by the label, colour and key tests in tst_well_classifier.cpp.
static_assert(std::size(kInfo) == static_cast<int>(Category::Both) + 1, "one kInfo row per Category");

// Precondition: `category` is a named enumerator. Category is an enum class and nothing casts an int to it,
// so the old switches' fallback to NotAssigned is unreachable and the table needs no range check.
const CategoryInfo& info(const Category category) { return kInfo[static_cast<int>(category)]; }

}  // namespace

QString label(const Category category) { return info(category).label; }

QString legendLabel(const Category category) { return info(category).legendLabel; }

QColor color(const Category category) {
  const auto& i = info(category);
  return {i.red, i.green, i.blue};
}

QString visibilityKey(const Category category) { return info(category).key; }

void Counts::add(const Category category) { ++(this->*info(category).countField); }

int Counts::of(const Category category) const { return this->*info(category).countField; }

std::vector<const Model::WellStressAssignment::WellSeries*>
editorSeries(const Model::WellStressAssignment& assignment, bool hasTransport, bool isInverse) {
  using Assignment = Model::WellStressAssignment;
  const bool pumping = assignment.hasPumping();
  const bool monitoring = assignment.isMonitoring() && isInverse;
  std::vector<const Assignment::WellSeries*> series;
  for (const auto& entry : Assignment::series()) {
    const bool enabled = entry.role == Assignment::WellSeries::Role::Pumping ? pumping : monitoring;
    if (enabled && (hasTransport || !entry.requiresTransport)) series.push_back(&entry);
  }
  return series;
}

}  // namespace WellClassifier
