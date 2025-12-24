# Groundwater FEA - Student Edition

A **finite element analysis (FEA) GUI application** for groundwater numerical simulation, designed for educational purposes. Built with **Qt6** and **VTK 9.5** on Windows/MSVC, using linear hexahedral elements.

---

## 🎯 Features

### Core Capabilities
- **3D Structured Grid Generation**: Create uniform hexahedral meshes with custom dimensions
- **Interactive 3D Visualization**: Rotate, zoom, and navigate the model in real-time
- **Boundary Condition Assignment**: Define pumping wells, recharge flux, and constant head boundaries
- **Material Properties Management**: Create geological units with hydraulic conductivity and specific storage
- **Multi-Layer Cell Selection**: Assign materials to cell layers in X, Y, or Z directions
- **Scalar Field Visualization**: Display computed head distribution
- **Section Plane Clipping**: Slice through the model to inspect internal structure

### Selection & Interaction
- **Face Picking**: Select individual boundary faces for BC assignment
- **Node Picking**: Pick specific nodes for well locations
- **Cell Picking**: Select volumetric cells for material assignment
- **Face Grouping Tools**: Quickly select all faces on Top, Bottom, XMin, XMax, YMin, YMax
- **Multi-Selection**: Shift-append and Ctrl-remove selection behavior
- **Info Panel**: Real-time display of selected entity ID and coordinates

### User Interface
- **Three-Panel Layout**:
  - **Left**: Input panels (Materials, Properties, Results/Model, Section Planes)
  - **Center**: 3D VTK viewport
  - **Right**: BC Manager and color legends
  - **Bottom Dock**: Info panel for selection details
- **Customizable Legends**: Click to change colors for BCs and materials

## 🏗️ Architecture

### Three-Layer Architecture

This project follows a **clean three-layer architecture** for maintainability and testability:

```
┌─────────────────────────────────┐
│   PRESENTATION LAYER (UI)       │
│   MainWindow, Panels, VTKView   │
└────────────┬────────────────────┘
             │ Observer Pattern
             ▼
┌─────────────────────────────────┐
│   BUSINESS LOGIC LAYER          │
│   ProjectManager, Validators    │
└────────────┬────────────────────┘
             │ CRUD Operations
             ▼
┌─────────────────────────────────┐
│   DATA LAYER                    │
│   GridData, MaterialData, BCData│
└─────────────────────────────────┘
```

**See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for detailed architecture documentation.**

### Technology Stack
- **Qt 6.10.1** - GUI framework
- **VTK 9.5** - 3D visualization and data processing
- **C++20** - Modern C++ standard
- **CMake 3.24+** - Build system
- **Ninja** - Build generator
- **MSVC 2022** - Compiler

## 🔧 Building the Project

### Prerequisites
- **Visual Studio 2022** with MSVC compiler
- **CMake 3.24+**
- **Qt 6.10.1** (MSVC 2022 64-bit kit)
- **VTK 9.5** (built with Qt6 support and OpenGL backend)

### Build Steps

1. **Clone the repository**:
2. **Configure CMake**: 
3. **Build**:
4. **Run**:


### CMake Configuration Notes
- Vulkan support is **disabled** by default (OpenGL rendering used)
- `CMAKE_AUTOMOC`, `CMAKE_AUTOUIC`, and `CMAKE_AUTORCC` are enabled for Qt
- Qt6 components: `Widgets`, `OpenGL`
- VTK 9.5 components: `CommonCore`, `CommonDataModel`, `FiltersCore`, `FiltersGeometry`, `FiltersModeling`, `FiltersExtraction`, `FiltersGeneral`, `InteractionStyle`, `InteractionWidgets`, `RenderingCore`, `RenderingOpenGL2`, `RenderingUI`, `GUISupportQt`

## 📐 Architecture Overview

### Component Hierarchy

**MainWindow** (QMainWindow)
- Central coordinator connecting all panels and the 3D view
- Manages menus, toolbar, status bar

**VTKView** (QWidget)
- 3D visualization using VTK render window
- Manages grid, selection, clipping pipeline
- Emits picking signals

**SelectionManager**
- Handles face/node/cell selections
- Creates visual overlays
- Face grouping and layer selection

**Panel Components**
- **BCManagerPanel**: Boundary condition UI
- **MaterialsPanel**: Material library and assignment
- **PropertiesPanel**: Global hydraulic properties
- **ResultsPanel**: Solver settings and scalar visualization
- **ClippingPanel**: Section plane controls
- **LegendPanel**: Color legends for BCs and materials
- **InfoPanel**: Real-time selection info display

**Utilities**
- **GridBuilder**: Static methods for hex grid generation
- **Types.h**: Enums and data structures

## 📋 Quick Start Guide

### 1. Create a Grid
**File → New Grid** → Enter dimensions (nx, ny, nz) and cell sizes (dx, dy, dz)

### 2. Define Materials
- **Materials tab** → Add Material → Set properties (Kx, Ky, Kz, Ss)
- Enable **Cell Picking** → Select cells → Assign material

### 3. Set Boundary Conditions
- **Face Picking**: Click faces → Set BC type (Flux/No-Flow/Head)
- **Node Picking**: Click nodes → Set wells or head BCs
- Use **Face Groups** for quick selection (Top, Bottom, sides)

### 4. Visualize Results
- Toggle **Materials** view in toolbar
- Use **Section Planes** to clip model
- View **Head** scalar field (Results tab)

---

## 🚀 Future Enhancements

- FEA solver integration (steady/transient flow)
- Import/Export (MODFLOW, VTK formats)
- Time-varying boundary conditions
- Particle tracking and streamlines
- Non-uniform mesh refinement

---

## 📄 License

This project is intended for **educational purposes only**.

---

## 🤝 Contributing

Contributions welcome! Please fork, create a feature branch, and submit a PR.

---

## 🙏 Acknowledgments

- **Qt Project** - Excellent GUI framework
- **Kitware/VTK** - Powerful 3D visualization
- Educational community for feedback

---

**Enjoy exploring groundwater simulation! 🌊💧**