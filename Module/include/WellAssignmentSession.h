#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "ModuleExport.h"
#include "Stress.h"

namespace Model {
class StressData;
class WellData;
} // namespace Model

namespace Module {

/**
 * One open Well assignment edit of a stress: a working copy of its Well assignments that the dialog edits and
 * only ProjectManager::updateStress commits (GLOSSARY: Well assignment). No widgets, so the rules run without a dialog.
 *
 * The one open Well series (the tab on screen) lives in the dialog's table; saveOpenSeries writes its rows into the
 * working copy, and every change of well, toggle or the final commit must call it first.
 */
class MODULE_API WellAssignmentSession {
public:
  using WellSeries = Model::WellStressAssignment::WellSeries;

  /** Copies the assignments of stress `stressId`; wells without one start inactive. */
  WellAssignmentSession(const Model::StressData& stresses, const Model::WellData& wells, int stressId);

  /** False when the stress was removed after the session began (for example by undo): nothing can be committed. */
  bool stressExists() const;

  /** The working copy for `wellId`, or null when the well is unknown. */
  Model::WellStressAssignment* assignment(int wellId);
  const Model::WellStressAssignment* assignment(int wellId) const;

  /**
   * Opens `series` of `wellId` for editing and returns its stored rows as they are, unrepaired. The working copy keeps
   * them until saveOpenSeries. Null `series` or an unknown well opens nothing and returns no rows.
   */
  std::vector<Model::TimeValue> openSeries(int wellId, const WellSeries* series);

  /** Writes `rows` into the open series of the working copy. Does nothing when none is open. */
  void saveOpenSeries(const std::vector<Model::TimeValue>& rows);

  /** The reason `rows` would break the Well's rules once `series` of `wellId` holds them (other series included), or
   *  empty when they would not. An unknown well has no problem. */
  std::string problemAfterSetting(int wellId, const WellSeries& series, const std::vector<Model::TimeValue>& rows) const;

  /** Forgets the open series (its tab was removed). Rows are not saved. */
  void closeSeries();

  /** Records that the editor dropped rows of `wellId`'s series; committing it then drops them for good, so the user is asked. */
  void markRepaired(int wellId);

  /** Wells whose series lost rows when opened; committing them drops those rows for good, so the user is asked. */
  const std::set<int>& repairedWells() const { return repaired_; }

  /** The stored stress with `name` and the working copy: the value to pass to ProjectManager::updateStress.
   *  Empty when the stress was removed, so nothing can be committed. */
  std::optional<Model::Stress> editedStress(const std::string& name) const;

private:
  const Model::StressData& stresses_;
  int stressId_;
  std::map<int, Model::WellStressAssignment> assignments_;
  std::set<int> repaired_;
  struct OpenSeries {
    int wellId;
    const WellSeries* series;
  };
  std::optional<OpenSeries> open_;
};

} // namespace Module
