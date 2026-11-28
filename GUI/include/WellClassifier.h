#pragma once

#include <QString>

/** Pure well classification, shared by the 3D view and the legend toggles (no VTK, no widgets). */
namespace WellClassifier {

enum class Category { NotAssigned = 0, Pumping = 1, Monitoring = 2, Both = 3 };

/** A well is NotAssigned unless it is present in the stress, active, and pumps and/or monitors. */
Category classify(bool present, bool active, bool pumping, bool monitoring);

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
