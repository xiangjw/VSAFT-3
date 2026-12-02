# Coding standards

Read during review. Mechanical rules belong in a check (`check.bat`, lint-ui, or CI), not here.

## Judgement rules

- **Solver mirrors cite the solver.** An export or eligibility rule that mirrors a solver input check names the line in `solver/src code/check_input.for` it mirrors, and has a regression test that fails before the rule exists.
- **Shared rules have one owner.** A check that applies to Run, export and Save lives in `SimulationEligibility`, not in each caller.
