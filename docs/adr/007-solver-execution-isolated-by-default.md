# ADR 007: Solver execution is isolated by default

Status: Accepted (2026-12-20).

## Context

`SimulationRunner` needs to run SLE3D, show progress, report failures, and let
the user cancel a Simulation. The GUI previously handled two different
execution paths:

- injected `SolverRunner` implementations ran the DLL on a worker thread;
- the default path owned a `QProcess`, a completion marker, and the
  `--simulation-worker` protocol directly.

That split made the test seam different from the production path. It also left
process exit handling and cancellation in the GUI dialog.

## Decision

The `SolverExecution` module owns the solver execution contract and its
adapters. The contract reports progress and errors, accepts cancellation, and
returns `Completed`, `Failed`, or `Cancelled`.

The default GUI execution uses an isolated child process. The child process
uses the in-process DLL adapter to call SLE3D. DLL discovery, process output,
completion confirmation, and terminate/kill escalation stay inside the
execution module. `SimulationRunner` only runs the module on a worker thread
and renders its callbacks and outcome.

## Reasons

- A Fortran runtime failure or forced shutdown stays outside the GUI process.
- The GUI and tests use the same execution interface.
- Completion confirmation remains an execution rule instead of a dialog rule.
- The in-process adapter remains focused and reusable by the worker entrypoint.

## Consequences

- The default Simulation path has child-process startup and shutdown overhead.
- Adapter tests must cover process confirmation and cancellation escalation.
- The execution module is the single place to change solver lifecycle behavior.

## Revisit when

- SLE3D can report a reliable completion status without the worker marker.
- Child-process startup becomes a measured performance problem.
- A separately deployed solver worker is required.

## Related

- [GLOSSARY.md](../../GLOSSARY.md)
- [ARCHITECTURE.md](../ARCHITECTURE.md)
