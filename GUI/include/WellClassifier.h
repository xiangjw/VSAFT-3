#pragma once

#include <QString>

namespace Model {
class Stress;
class WellStressAssignment;
}

/** Pure well classification, shared by the 3D view and the legend toggles (no VTK, no widgets). */
namespace WellClassifier {

enum class Category { NotAssigned = 0, Pumping = 1, Monitoring = 2, Both = 3 };

/** A well is NotAssigned unless it is present in the stress, active, and pumps and/or monitors. */
Category classify(bool present, bool active, bool pumping, bool monitoring);

/** The one place assignment flags become a category; null assignment = NotAssigned. */
Category classify(const Model::WellStressAssignment* assignment);

/** The category of well `wellId` in `stress`; NotAssigned when there is no stress or no assignment. */
Category classify(const Model::Stress* stress, int wellId);

/** Status-line text for a well: "No Active Stress" when `stress` is null, else label(classify(...)). */
QString hoverLabel(const Model::Stress* stress, int wellId);

/** Name shown to the user ("Not Assigned", "Pumping", "Monitoring", "Pumping & Monitoring"). */
QString label(Category category);

/** Key persisted in the project's well-type visibility map. Do not change: it is in saved projects. */
QString visibilityKey(Category category);

struct Counts {
  int notAssigned{0};
  int pumping{0};
  int monitoring{0};
  int both{0};
  void add(Category category);
};

}  // namespace WellClassifier
