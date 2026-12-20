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
 * The one visible Well series lives in the dialog's table. The dialog explicitly saves that table before loading the
 * next series; loading returns repaired rows for display. The working copy is committed only by
 * ProjectManager::updateStress.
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

  using LoadSeriesResult = WellSeries::RepairResult;

  /** Loads and repairs `series` of `wellId` for display. An unknown well returns no rows.
   * The former nullable-series call only reset implicit tab state; callers now save explicitly before
   * `clearEditorTabs`, invalid-tab handling, or loading another tab, so those paths have no hidden state to reset. */
  LoadSeriesResult loadSeries(int wellId, const WellSeries& series);

  /** Saves explicit `rows` into `series` of `wellId`. An unknown well is ignored. */
  void saveSeries(int wellId, const WellSeries& series, const std::vector<Model::TimeValue>& rows);

  /** The reason `rows` would break the Well's rules once `series` of `wellId` holds them (other series included), or
   *  empty when they would not. An unknown well has no problem. */
  Model::WellStressAssignment::EditProblem problemAfterSetting(
      int wellId, const WellSeries& series, const std::vector<Model::TimeValue>& rows) const;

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
};

} // namespace Module
