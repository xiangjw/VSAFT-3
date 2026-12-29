# Product

<!-- impeccable:product-schema 1 -->

<!-- ## Platform is deliberately omitted: VSAFT3 is a Windows Qt6 desktop app and the schema has no desktop value. See Capabilities and Constraints. -->

## Users

Graduate students in hydrogeology. They use VSAFT3 to learn and practise 3D groundwater numerical modeling: building a model, running forward simulations, and estimating aquifer parameters by inverse modeling against observed data.

## Product Purpose

VSAFT3 is a finite element analysis (FEA) application for 3D groundwater simulation with inverse modeling. It lets a student go from a structured hexahedral grid, through materials, boundary conditions, wells and time stepping, to a solver run and its results, without writing solver input files by hand.

## Positioning

Grid building, random-field heterogeneity, forward simulation and inverse parameter estimation in one desktop GUI.

## Operating Context

- Runs locally on a Windows workstation.
- Writes solver input files and runs the bundled solver, then reads the results back for viewing.
- Projects are saved as `.vsp` files. Example projects ship in `Examples/`.

## Capabilities and Constraints

- **Platform:** Windows desktop application built with Qt 6, VTK 9.6 and Intel MKL (FFT, PARDISO, LAPACK), using MSVC-compatible toolchains. There is no web or mobile version.
- 3D structured hexahedral grids with uniform or variable spacing, and refinement in X, Y or Z.
- Interactive 3D view with face, node and cell picking, face groups and layer selection.
- Materials with hydraulic properties, homogeneous or heterogeneous (FFT-based random fields with exponential, Gaussian or spherical covariance).
- Boundary conditions across multiple stress periods: pumping wells, monitoring wells with observations, constant head, flux and no-flow.
- Initial conditions, time stepping with user-defined output times, and hard data for inverse problems.
- Parameter estimation for inverse modeling.
- Terminology follows `GLOSSARY.md`.

## Brand Commitments

Product name: VSAFT3.

## Evidence on Hand

- `README.md`: feature overview.
- `VSAFT3_Manual.pptx`: user manual.
- `Examples/`: sample projects.
- No testimonials, user studies or usage data are on hand; do not invent them.

## Product Principles

- Teach the modeling workflow: each step a student takes should map to a recognisable hydrogeology concept.
- Keep forward and inverse modeling in one place, so calibration is part of the same project.
- Inputs the solver reads must be correct and inspectable; the GUI guards ranges and reports why a value is rejected.
