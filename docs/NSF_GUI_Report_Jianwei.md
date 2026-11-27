# Report on GUI Development for VSAFT3

Prepared for Professor Jianwei  
Date: July 17, 2026

## 1. Project Summary

As part of my NSF-supported work, I contributed to the development of the graphical user interface (GUI) for **VSAFT3**, a desktop application for 3D groundwater flow analysis and inverse modeling. The completed product is a Windows-based application that provides a modern visual environment for building simulation models, assigning hydrogeologic properties, defining boundary conditions, managing wells and stresses, preparing simulation inputs, and visualizing the model interactively in 3D.

The GUI was developed in **C++20** using **Qt 6** for the desktop interface and **VTK 9** for 3D scientific visualization. The codebase is organized into separate **Model**, **Module**, and **GUI** layers to improve maintainability and future extension.

## 2. Work Completed

My work supported the design and implementation of the VSAFT3 user-facing software environment. Based on the completed repository, the delivered GUI includes the following major capabilities:

### A. Core desktop application

- Built the main Windows desktop application for VSAFT3 (`VSaft3.exe`).
- Implemented the main window, menus, toolbar, status bar, splash screen, and persistent application settings.
- Added project file support for creating, opening, saving, and reloading VSAFT3 project files (`.vsp`).

### B. 3D visualization and interaction

- Integrated a VTK-based 3D model viewer for interactive display of structured groundwater simulation grids.
- Implemented camera controls, view orientation changes, layer visibility, wireframe/edge display, and saved/restored view state.
- Added interactive picking and selection tools for cells, faces, and nodes.
- Added on-screen legends and information panels to help users interpret model assignments and selections.

### C. Grid generation and model setup

- Implemented grid creation tools for structured 3D hexahedral meshes.
- Added support for uniform and variable grid spacing.
- Added grid refinement tools and grid information panels.
- Connected the GUI to model data structures for storing grid geometry and metadata.

### D. Material and property management

- Implemented material definition and editing workflows.
- Added tools for assigning materials to selected cells.
- Added material legends, property legends, and usage tracking.
- Connected material assignments to hydrogeologic property sets used by the model.

### E. Boundary conditions, wells, and stresses

- Implemented boundary-condition management panels and definition dialogs.
- Added assignment tools for node- and face-based conditions.
- Implemented well definition, well visualization, and well assignment dialogs.
- Added stress-period/stress-scenario management for organizing simulation conditions over time.
- Added support for pumping, monitoring, and observation-related well workflows.

### F. Initial conditions, hard data, and simulation preparation

- Added initial-condition panels and table-based editing tools.
- Added hard-data management support for inverse-modeling workflows.
- Added simulation preparation/export support through the project manager and simulation runner components.
- Integrated the GUI with the existing VSAFT3/SLE3D computational modules and supporting libraries.

### G. Packaging and documentation

- Prepared a distributable Windows installation package (`VSAFT3.msi`).
- Included application resources such as icons, themes, and style sheets.
- Prepared user-facing documentation, including a manual (`VSAFT3_Manual.pptx`).
- Included example project files for demonstration and review.

## 3. Software Product Delivered

The current repository contains a complete set of software artifacts showing that the GUI product was built and packaged:

- **Application executable**: `F:\source\vsaft-copilot\Install\Dist\VSaft3.exe`
- **Windows installer**: `F:\source\vsaft-copilot\Install\bin\x64\Release\VSAFT3.msi`
- **User manual**: `F:\source\vsaft-copilot\VSAFT3_Manual.pptx`
- **Project source code**: `F:\source\vsaft-copilot`

The project version recorded in the repository is:

- **VSAFT3 version 0.1.0**

## 4. Example Files Provided

The repository includes example VSAFT3 project files that can be used to demonstrate the GUI and its workflow:

- `F:\source\vsaft-copilot\Examples\test1.vsp`
- `F:\source\vsaft-copilot\Examples\test2.vsp`

These examples can be opened in the application to show project loading, grid visualization, material assignment, boundary-condition workflows, and general navigation of the interface.

## 5. Technical Contribution Summary

In practical terms, my contribution was to help transform the VSAFT3 modeling workflow into a usable desktop interface. This work made it possible to:

- create and edit groundwater simulation projects through a GUI rather than relying only on manual file preparation,
- inspect model geometry and assignments visually in 3D,
- manage materials, wells, stresses, and boundary conditions through dedicated interface panels,
- prepare simulation-related project data in a more structured and user-friendly way, and
- distribute the software as a packaged Windows product with examples and documentation.

## 6. Significance of the Work

The GUI development improved the usability and accessibility of VSAFT3 for research and educational use. Instead of interacting only with lower-level model inputs, users can now set up and inspect models through a visual workflow. This reduces setup difficulty, improves transparency during model preparation, and creates a stronger foundation for future development of simulation and inverse-modeling tools.

## 7. Closing Statement

In summary, the NSF-supported work resulted in a functional GUI product for VSAFT3, including source code, compiled application artifacts, installer packaging, documentation, and example projects. The delivered software demonstrates a substantial implementation effort in interface design, data management, visualization, and integration with the underlying groundwater modeling framework.
