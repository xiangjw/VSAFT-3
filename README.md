# VSAFT3 - Groundwater FEA Application

A **finite element analysis (FEA) GUI application** for 3D groundwater numerical simulation with inverse modeling capabilities. Built with **Qt6**, **VTK 9.5**, and **Intel MKL (FFTW3)** on Windows/MSVC, using hexahedral elements.

---

## 🎯 Key Features

### Core Capabilities
- **3D Structured Grid Generation**: Create uniform and variable-spacing hexahedral meshes
- **Grid Refinement**: Adaptive mesh refinement in X, Y, or Z directions
- **Interactive 3D Visualization**: Rotate, zoom, and navigate the model in real-time with VTK
- **Material Properties Management**: 
  - Define materials with 20 hydraulic properties
  - Homogeneous or heterogeneous (random field) properties
  - Parameter estimation for inverse modeling
- **Boundary Condition Management**: 
  - Multiple stress scenarios
  - Pumping wells with time-varying rates
  - Constant head, flux, and no-flow boundaries
  - Monitoring wells with observation data
- **Random Field Generation**: 
  - FFT-based spatial correlation (using Intel MKL)
  - Exponential, Gaussian, and Spherical covariance models
  - Anisotropic correlation lengths
- **Initial Conditions**: Node-by-node specification of head, flux, concentration
- **Time Stepping**: Adaptive time step control with user-defined output times
- **Hard Data Integration**: Field measurements for inverse problems

### Selection & Interaction
- **Face Picking**: Select individual boundary faces for BC assignment
- **Node Picking**: Pick specific nodes for well locations
- **Cell Picking**: Select volumetric cells for material assignment
- **Face Grouping Tools**: Quickly select all faces on Top, Bottom, XMin, XMax, YMin, YMax
- **Layer Selection**: Select cell layers in X, Y, or Z directions
- **Multi-Selection**: Shift-append and Ctrl-remove selection behavior
- **Info Panel**: Real-time display of selected entity ID and coordinates

### Inverse Modeling (NEW)
- **Parameter Estimation**: Estimate hydraulic conductivity, storage, porosity, and more
- **Hard Data Constraints**: Incorporate field measurements
- **Observation Data**: Head, flux, moisture content, and concentration measurements
- **ROSLE Algorithm**: Reduced Order Successive Linear Estimator
- **Ensemble Kalman Filter**: Advanced data assimilation

### User Interface
- **Five-Tab Layout**:
  - **Grid**: Grid generation and refinement
  - **Materials**: Material properties and cell assignment
  - **Boundaries**: BC management and stress scenarios
  - **Control**: Wells, stresses, and solver settings
  - **Initial**: Initial conditions and time stepping
- **Right Dock**: BC Manager and color legends
- **Bottom Dock**: Info panel for selection details
- **Customizable Legends**: Click to change colors for BCs and materials

## 🏗️ Architecture

### Three-Layer Clean Architecture

This project follows a **three-layer architecture** for maintainability and testability:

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
- **Qt 6.12.1** - GUI framework
- **VTK 9.5** - 3D visualization and data processing
- **C++20** - Modern C++ standard
- **CMake 3.24+** - Build system
- **Ninja** - Build generator
- **MSVC 2022** - Compiler
- **Intel MKL** - Math Kernel Library for FFT and linear algebra

## 🔧 Building the Project

### Prerequisites
- **Visual Studio 2022** with MSVC compiler
- **CMake 3.24+**
- **Qt 6.12.1** (MSVC 2022 64-bit kit, expected at `../Qt/6.12.1/msvc2022_64`)
- **VTK 9.5** (built with Qt6 support and OpenGL backend)
- **Intel MKL** (FFT and linear algebra routines)

### Build Steps

1. **Clone the repository**:
2. **Configure CMake**: 
3. **Build**:
4. **Run**:


### CMake Configuration Notes
- **Vulkan Support**: Disabled by default (uses OpenGL2 rendering)
- **Qt Auto Tools**: `CMAKE_AUTOMOC`, `CMAKE_AUTOUIC`, `CMAKE_AUTORCC` enabled
- **Qt6Components**: `Widgets`, `OpenGL`, `Charts`
- **VTK 9.5 Components**:
- Core: `CommonCore`, `CommonDataModel`
- Filters: `FiltersCore`, `FiltersGeometry`, `FiltersModeling`, `FiltersExtraction`, `FiltersGeneral`
- Interaction: `InteractionStyle`, `InteractionWidgets`
- Rendering: `RenderingCore`, `RenderingOpenGL2`, `RenderingUI`
- Qt Integration: `GUISupportQt`
- **C++ Standard**: Set to C++20 (`CMAKE_CXX_STANDARD 20`)
- **MKL Support**: `USE_INTEL_MKL` option for enabling Intel MKL features

### Performance Considerations
- VTK filters use lazy evaluation - ensure `.Update()` is called before accessing outputs
- `vtkSmartPointer` is used exclusively for automatic memory management
- Thread safety: All VTK rendering calls are restricted to the main thread
- Observer pattern minimizes unnecessary UI updates
- Intel MKL provides optimized routines for linear algebra and FFT

## 📐 Architecture Overview

### Component Hierarchy

**MainWindow** (QMainWindow)
- Central coordinator connecting all panels and the 3D view
- Manages menus, toolbar, status bar
- Handles forward/inverse result visualization
- Integrates Tecplot data export

**VTKView** (QWidget)
- 3D visualization using VTK render window with OpenGL2 backend
- Manages grid, selection, clipping pipeline
- Uses `vtkOrientationMarkerWidget` for navigation aid
- Emits picking signals for face/node/cell selection

**WellAssignDialog** (QDialog)
- Time-series data management for wells
- Multi-tab interface for different data types
- Integrated Qt Charts for visual feedback
- Direct data binding to `Model::TimeValue` structures

**SelectionManager**
- Handles face/node/cell selections using VTK picking
- Creates visual overlays for selected entities
- Face grouping and layer selection algorithms
- Multi-selection with Shift (append) and Ctrl (remove) modifiers

**Panel Components**
- **BCManagerPanel**: Boundary condition UI and assignment workflow
- **MaterialsPanel**: Material library and cellassignment
- **PropertiesPanel**: Global hydraulic properties (Kx, Ky, Kz, Ss)
- **ResultsPanel**: Solver settings and scalar field visualization
- **ClippingPanel**: Section plane controls for model slicing
- **LegendPanel**: Color legends for BCs and materials
- **InfoPanel**: Real-time selection info display(entity ID, coordinates)

**Data Models**
- **GridData**: Stores `vtkUnstructuredGrid` with cell/point metadata
- **MaterialData**: Hydraulic property definitions per material ID
- **BCData**: Boundary condition assignments (flux, head, wells)
- **TimeValue**: Time-series data structure (time, value pairs)
- **WellAssignment**: Complete well definition with all time-series data

**Utilities**
- **GridBuilder**: Static methods for structured hex grid generation
- **Types.h**: Enums, structs, and typealiases for domain entities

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

### 4. Configure Wells (Optional)
- Select wellnodes → Open **Well Assignment Dialog**
- Define pumping schedules, injection rates, or observation data
- View time-series in interactive charts

### 5. Visualize Results
- Toggle **Materials** view in toolbar
- Use **Section Planes** to clip model
- View **Head** scalar field (Results → Forward → State Variable Process)
- Access inverse modeling results (Results → Inverse → Estimated Fields)

### 6. Export Data
- **File → Export** → Choose format (Tecplot, VTK, custom formats)
- Results → Help →Tecplot Directory for integration

---

## 🚀 Future Enhancements

- [ ] FEA solver integration (steady/transient flow equations)
- [ ] MODFLOW import/export compatibility
- [ ] Time-varying boundary conditions UI improvements
- [ ] Particle tracking and streamline visualization
- [ ] Non-uniform mesh refinement with adaptive meshing
- [ ] Multi-species contaminant transport
- [ ] GPU-accelerated visualization for large grids (>1M cells)
- [ ] Python scripting APIfor automation

---

## 🧪 Known Limitations

- **Grid Type**: Currently supports only structured hexahedral meshes
- **Solver**: External solver required (VSAFT3 integration pending)
- **Performance**: Large grids (>500k cells) may experience slower rendering
- **File Formats**: Limited to custom formats and VTK legacy
- **Platform**: Windows/MSVC only (cross-platform support planned)

---

## 📄 License

This project is intended for **educational purposes only**.  
Notlicensed for commercial use without explicit permission.

---

## 🤝 Contributing

Contributions welcome! Please:
1. Fork the repository
2. Create a feature branch (`git checkout -b feature/AmazingFeature`)
3. Follow the migration guide in `docs/MIGRATION_GUIDE.md`
4. Ensure all VTK pipelines call `.Update()` before accessing outputs
5. Use compile-time signal/slot connections (functor syntax)
6. Submit a Pull Request

**Coding Standards**:
- Use `vtkSmartPointer` for all VTK objects
- Follow three-layer architecture pattern
- Avoid Qt allocations in high-frequency loops
- KeepVTK rendering on the main thread

---

## 🙏 Acknowledgments

- **Qt Project** - Excellent GUI framework with powerful charting capabilities
- **Kitware/VTK** - Industry-standard 3D visualization toolkit
- **T.-C. JimYeh and Colleagues** - VSAFT3 groundwater modeling research
- Educational community for feedback and testing

---

## 📞 Support

- **Email**: yeh@hwr.arizona.edu
- **Web**: tian.hwr.arizona.edu
- **Issues**: Use GitHub issue tracker for bug reports

---

**Enjoy exploring groundwater simulation! 🌊💧**
