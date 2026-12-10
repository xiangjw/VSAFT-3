#pragma once

#include <QString>
#include <vector>

namespace Model {
class Stress;
class WellStressAssignment;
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

/** Name shown to the user ("Not Assigned", "Pumping", "Monitoring", "Pumping & Monitoring"). */
QString label(Category category);

/** Key persisted in the project's well-type visibility map. Do not change: it is in saved projects. */
QString visibilityKey(Category category);

/** Indices of the editable time series, in the order the well dialog lists them. */
constexpr int kPumping = 0, kInjection = 1, kFlowFirst = 2, kTransportFirst = 7, kSeriesCount = 9;

/** The series tabs the well dialog shows, in order: pumping (+ injection with transport) when the well pumps, and
 *  the measured flow (+ transport) series when it monitors in an inverse model. Ignores the active flag. */
std::vector<int> editorSeries(const Model::WellStressAssignment& assignment, bool hasTransport, bool isInverse);

struct Counts {
  int notAssigned{0};
  int pumping{0};
  int monitoring{0};
  int both{0};
  void add(Category category);
};

}  // namespace WellClassifier
