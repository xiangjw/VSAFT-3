# Architecture reviews

Record the branch and commit under review. Use recent Git activity to choose where to look. Read the decision index in [docs/adr/README.md](docs/adr/README.md) before proposing anything, and drop or reframe any candidate it already decides.

Before recommending a change, trace the current callers and tests, and check related merged and open PRs and issues. Treat commits in the same PR as one change. Cite the relevant prior work and identify the specific defect, testing difficulty, or maintenance cost that remains. Link work already covered by a PR or issue to that item. Each candidate cites the PRs and issues it checked (or "none found") and the test that covers the area; a candidate without those citations is not ready to present. A missing test or repeated guard is reported only with the grep that shows it, quoted. If no new gap is supported, report that outcome.

Each candidate card lists the ADR numbers it checked ("none apply" counts). A candidate in an area an ADR covers quotes that ADR's decision and says why the friction still warrants revisiting it. Quote every count with the grep that produced it.

When a candidate is dropped after exploring, update the whole report in the same edit: its badge, outcome, diagram and the Top recommendation.

Before presenting a candidate, re-read every file and line it cites yourself, whoever found it. A sub-agent's account of a guard or a missing check is a lead, not a fact.

Save the report to `.scratch/architecture-candidates/architecture-review-YYYYMMDD.html` in the repo as well as the OS temp folder, and name that repo path in the final message. The temp copy may be cleaned up; the repo copy is the record.

When the user names a candidate by its number (the `N.` prefix of its heading in the report), open the newest report in `.scratch/architecture-candidates/` (highest YYYYMMDD in its file name) and find that candidate there. In the final message, name the report's repo path.
