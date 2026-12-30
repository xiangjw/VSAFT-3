# VSAFT3 installation and getting started

## Requirements

- 64-bit Windows (built and tested on Windows 11).
- Administrator permission to install under Program Files.
- No separate Intel, Qt, VTK or Visual C++ installation is needed: the installer
  includes the Qt, VTK, Intel MKL and TBB runtime files and the MSVC x64 runtime.

## Install

1. Run `VSAFT3.msi` and follow the prompts. The installer may request
   administrator permission. If Windows warns that the installer is unsigned,
   verify its source before continuing.
2. The installed folder contains `VSaft3.exe` (the GUI), `RUNSLE3D.exe`,
   `SLE3D.dll` (the solver), the MKL runtime, the `Examples` folder, the
   user manual (`VSAFT3_Manual.pptx`, opened from Help), `README.md` and this
   file.

## Start VSAFT3

Launch VSAFT3 from its desktop shortcut.

Program Files is write-protected, so copy an example to a writable folder before
you edit or run it. Then use **File > Open** to open the copy:

- `Examples\test1.vsp`
- `Examples\test2.vsp`

The README describes the application's features and project structure.

## Example projects

Both examples are forward models on the same small grid and are meant for
trying the workflow and the solver, not as calibrated field studies. Values
below are as stored in the project files.

**Shared setup**
- Grid: 10 x 10 x 5 cells (500 cells, 726 nodes), each cell 1 x 1 x 1, origin at
  0,0,0, so the domain is 10 x 10 x 5. No grid refinement.
- Material 1 (`Material1`): Kx = Ky = 1e-5, Kz = 1e-6, Ss = 1e-5, porosity 0.3.
- Initial head: uniform 100 (no per-node overrides).
- Flow: Picard iteration, constant conductivity, up to 1000 iterations, head
  tolerance 1e-6, head given as pressure head.
- One stress period, `Stress01`.

### test1.vsp: steady-state flow between two fixed-head faces
- Project title: "VSAFT3 Test Project". Simulation type: steady-state flow.
- Materials: `Material1` on 455 cells and `Material2` on 45 cells. Both have the
  same property values, so you can use them to practise cell picking and
  assignment, and then change `Material2` to see its effect.
- Boundary conditions (type: head), 132 nodes in total:
  - `BC1`: head 100 on the x = 0 face (66 nodes).
  - `BC2`: head 200 on the x = 10 face (66 nodes).
- No wells. Flow runs along x, from the high-head face toward the low-head face.
- Use it first: it is the quickest check that the solver and the Solver
  dropdown work.

### test2.vsp: transient flow with a pumping well
- Project title: "VSAFT3 Project". Simulation type: transient flow.
- Material: `Material1` on all 500 cells.
- Boundary conditions: `BC1`, head 100, on all four lateral faces (240 nodes:
  x = 0 and 10, y = 0 and 10, all layers).
- Well: `Well1` at x = 5, y = 5, elevation z = 3, assigned as a pumping well in
  `Stress01` with rate -1 from time 0.
- Time stepping: initial step 0.01, maximum step 5, multiplier 1.01, total
  simulated time 100, up to 6 step reductions. No user-specified output times.
- The perimeter heads stay fixed at 100, so any change in head comes from the
  well. Check the sign convention for the rate in the Wells panel before
  interpreting the result.

To use either example: open the copy, check the **Control** tab, then **Run
Simulation**. Running the same example with different solver choices is a
useful consistency check.

## Run a simulation

1. Open or create a project and build the grid, materials, boundary conditions
   and wells.
2. Open the **Control** tab. Under **SLE Control**, check **Solver**:
   - **Intel MKL** (default): uses all CPU cores and is the
     fastest option for most models.
   - **Legacy**: the original solver code. Use it to compare results with
     earlier runs.
3. Click **Run Simulation** on the main toolbar.
4. Choose an empty or writable folder for the simulation files. VSAFT3 writes
   the input files there and runs the solver.
5. When the run finishes, the status bar reports whether the simulation
   succeeded. The solver's output files are in the simulation folder.

Your solver choice is saved and used the next time you start VSAFT3.

If a run fails, check the simulation folder for the log file (**Create LOG File**
is on by default in **Output Control**). VSAFT3 does not write `function.dat`,
which the solver needs. If you run an exported case outside VSAFT3, copy that
file into the case folder first.

## Uninstall

Uninstall VSAFT3 through **Windows Settings > Apps**.
