#pragma once

#include <QColor>
#include <QString>
#include <vector>
#include "WellStressAssignment.h"

namespace Model {
class Stress;
}

/** Pure well classification, shared by the 3D view and the legend toggles (no VTK, no widgets). */
namespace WellClassifier {

enum class Category { NotAssigned = 0, Pumping = 1, Monitoring = 2, Both = 3 };

/** The one place assignment flags become a category: NotAssigned unless the well is present in the stress,
 *  active, and pumps and/or monitors (null assignment = NotAssigned). */
Category classify(const Model::WellStressAssignment* assignment);

/** The category of well `wellId` in `stress`; NotAssigned when there is no stress or no assignment. */
Category classify(const Model::Stress* stress, int wellId);

/** Status-line text for a well: "No Active Stress" when `stress` is null, else label(classify(...)). */
QString hoverLabel(const Model::Stress* stress, int wellId);

/** Name in hover text ("Not Assigned", "Pumping", "Monitoring", "Pumping & Monitoring"). */
QString label(Category category);

/** Row name in the well legend ("Not Assigned", "Pumping Wells", "Monitoring Wells", "Pumping & Monitoring"). */
QString legendLabel(Category category);

/** Colour of the category in the 3D view and the legend. */
QColor color(Category category);

/** Key persisted in the project's well-type visibility map. Do not change: it is in saved projects. */
QString visibilityKey(Category category);

/** Entries from the Model series table for the well dialog, in table order. Ignores the active flag. */
std::vector<const Model::WellStressAssignment::WellSeries*>
editorSeries(const Model::WellStressAssignment& assignment, bool hasTransport, bool isInverse);

struct Counts {
  int notAssigned{0};
  int pumping{0};
  int monitoring{0};
  int both{0};
  void add(Category category);
  int count(Category category) const;
  int total() const { return notAssigned + pumping + monitoring + both; }
};

}  // namespace WellClassifier
