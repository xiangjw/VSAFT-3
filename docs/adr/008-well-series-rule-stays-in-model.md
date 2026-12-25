# ADR 008: Well series rule stays in Model's WellSeries

Status: Accepted (2026-12-24). Found by an architecture review of `main` at 5114c20, candidate 2.

## Context

The Well series rule (time at least 0 and strictly ascending; injection concentration, moisture and
concentration at least 0) is applied on every route that writes Well rows:

- Typed edits: `TimeSeriesModel::setData` in `GUI/src/WellAssignDialog.cpp` calls `WellSeries::rowProblem`.
- Add Point: `TimeSeriesModel::addPoint` calls `rowProblem`.
- Remove Point: `WellAssignmentSession::problemAfterSetting`, which calls `WellStressAssignment::problemAfterSetting`
  for the rules that span series (injection needs pumping).
- Import CSV: `TimeSeriesCsv::parse` calls `WellSeries::repair` before the rows reach the table.
- Opening a tab: `WellAssignmentSession::loadSeries` returns repaired rows.
- `TimeSeriesModel::replaceRows` takes those already-repaired rows without a check.

The review proposed a second check inside `WellAssignmentSession` or the dialog, so that all write paths answer
"can these rows be set" in one place.

## Decision

The rule stays in `Model::WellStressAssignment::WellSeries` (`rowProblem`, `repair`) and in
`WellStressAssignment::problemAfterSetting`. Editor paths call them. `TimeSeriesModel::replaceRows` keeps trusting
its callers, and takes only rows that `repair` or the CSV parse has already cleaned. No second check is added in the
dialog or in `WellAssignmentSession`.

## Reasons

- **One rule, one owner.** `WellSeries` already decides every per-row question. A check in the session or the
  dialog would repeat it, and the two copies could drift.
- **Deletion test.** Removing the dialog's checks would let bad rows into the table. Removing the rule from `Model`
  would push the same checks into each caller. Complexity stays where it is in both cases.
- **Import cannot break the cross-series rule.** A file that yields no usable points stops at "Import Failed". The
  injection tab appears only while pumping is on (`WellClassifier::editorSeries`), so injection data is never added
  without pumping.
- **Tests already cover the paths.** `tst_well_series` covers the rule, `tst_time_series_csv` covers the import
  cleanup, `tst_well_assignment_session` covers the session, and `tst_stress_panel` covers the dialog wiring.

## Consequences

- A future review should not re-suggest a second Well series check in `WellAssignmentSession` or the dialog.
- `replaceRows` depends on its callers. If a new caller passes rows that were not repaired or checked, that caller
  is responsible for the check.

## Revisit when

- A new route writes Well rows without going through `WellSeries::repair` or `rowProblem`.
- Import starts accepting rows that have not been repaired.
- The injection-needs-pumping rule can be broken by a route that does not call `problemAfterSetting`.

## Related

- [ADR 004](004-legend-edits-stay-in-gui.md): the same reasoning for keeping thin GUI-side handling in the GUI.
- Architecture review of 2026-12-24, candidate 2 (dropped).
