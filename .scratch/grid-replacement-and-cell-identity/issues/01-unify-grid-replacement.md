# 01: Unify uniform and variable grid replacement

**What to build:** When a project editor creates a uniform or variable replacement grid, both paths use one project policy to install the mesh, clear data tied to the old grid, and preserve the definitions and uniform values that carry over.

**Blocked by:** None (can start immediately)

**Status:** resolved locally, verified at `681817a`

- [x] Uniform and variable creation use the same replacement policy after validation and mesh construction. Each accepts the same inputs as before and installs the requested dimensions, spacing, and origin.
- [x] A successful replacement resets refinement, clears Undo and Redo, assigns Material 1 to every new cell, clears old random field samples, and initializes cell properties without carrying over manual overrides.
- [x] Node-to-BC assignments clear across all stresses, and per-node initial-condition overrides clear. Uniform head and concentration, material and BC definitions, well definitions, and well assignments carry over.
- [x] Assignment notifications expose the updated mesh and assignments. The project ends dirty, and replacing an already dirty grid does not emit a transient clean state.
- [x] Rejected input preserves the open grid, assignments, dirty state, and pending history.
- [x] Verify both creation paths through the existing ProjectManager grid operations and project undo stack. Reuse the existing validation and dirty-state regressions.
