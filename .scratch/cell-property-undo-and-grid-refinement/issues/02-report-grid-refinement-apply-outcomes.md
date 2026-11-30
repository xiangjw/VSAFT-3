# 02: Report the actual outcome of grid refinement Apply

**What to build:** A project editor can submit the subdivision counts displayed in GridPanel and get feedback that reflects the outcome. Module interprets the requested counts and reports the result. GridPanel presents the outcome and keeps rejected input available for correction.

**Blocked by:** None (can start immediately)

**Status:** done (verified locally on the integration branch)

**Verification:** Project edit and headless GridPanel tests cover rejected, unchanged, and applied requests, a legacy project round trip, and distinct Apply feedback. `check.bat` passed on `b766d5a`.

- [x] An unchanged displayed subdivision can be kept while changing spacing or another layer, including when the unchanged split in a supported legacy project exceeds the limit for a new split.
- [x] Invalid sizes or subdivision counts identify the offending row. Entering 1 on a refined layer identifies that row and explains that removing its split through Apply is unsupported. Validate submitted integer counts before narrowing them to the stored representation.
- [x] GridPanel distinguishes a refined-grid size limit from unrepresentable coordinates. Other edit failures get general failure feedback. Rejected input remains in the table.
- [x] Applying spacing and refinement together creates one undo step. Feedback reflects the changes made, and assignments, node conditions, and view refresh follow the existing edit behavior.
- [x] Rejected and unchanged requests preserve the Grid, dirty state, and pending redo history. Existing callers of the lower-level edit operation retain the meaning of 1 as keeping the current split.
- [x] Verify interpretation and transaction outcomes through ProjectManager. Through GridPanel Apply, verify spacing beside an unchanged legacy split and distinct feedback for size-limit and coordinate refusals.
