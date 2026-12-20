# Coding standards

Read during review. Mechanical rules belong in a check (`check.bat`, lint-ui, or CI), not here.

## Judgement rules

- **Solver mirrors cite the solver.** An export or eligibility rule that mirrors a solver input check names the line in `solver/src code/check_input.for` it mirrors, and has a regression test that fails before the rule exists.
- **A removed guard names what still covers it.** A change that deletes a reset, check or early return lists every path that relied on it and shows each still gets the same result. Reviewers check this by tracing the paths, not by the diff alone.
- **A changed expectation cites its spec.** A regression test whose expected value is edited to match the output names the spec or solver behaviour that justifies it, in the test or the PR body.
- **Shared rules have one owner.** A check that applies to Run, export and Save lives in `SimulationEligibility`, not in each caller.
- **GUI changes leave a smoke record.** Every change touching GUI, Module or Model code has one result-log row in `docs/SMOKE_TEST.md` naming the exact commit, driver and delivery mode, observed checks, and unverified paths.
