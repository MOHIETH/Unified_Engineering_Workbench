# Unified Engineering Workbench

[![C++ Standard](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/)
[![Compiler](https://img.shields.io/badge/GCC-16.2.0%20(MSYS2)-green.svg)](https://www.msys2.org/)
[![Frontend](https://img.shields.io/badge/Frontend-React%2018%20%2B%20Three.js-61dafb.svg)](https://threejs.org/)

An integrated computational workbench for engineering simulation, finite-difference thermal analysis, CAD discretization, and performance profiling, developed for the **PASS Science Works R&D Internship 2026–2027**.

---

## 1. Project Philosophy & Architecture

The workbench enforces a strict separation of concerns:
- **C++17 Engine (`backend/`):** Executes all numerical computation, finite-difference thermal analysis, file parsing, geometry validation, and business logic.
- **React Frontend (`frontend/`):** Dedicated exclusively to presentation, dashboard navigation, interactive 3D rendering (via Three.js), and visualization.
- **Local HTTP API:** The frontend and backend communicate via a local REST API running on `http://127.0.0.1:8080`, allowing independent testing, debugging, and deployment.

For detailed design notes, see [`docs/architecture.md`](docs/architecture.md).

---

## 2. Directory Layout

```text
UnifiedEngineeringWorkbench/
├── .gitignore                  # Git ignore rules for build, binaries, and node_modules
├── README.md                   # Project overview, API reference, and quickstart
├── AI_USAGE_LOG.md             # Transparent log of AI development interactions
├── GIT_EVIDENCE.md             # Git commit log and milestone evidence
├── CMakeLists.txt              # Root CMake configuration (C++17, compiler flags, CTest)
│
├── frontend/                   # React presentation layer (Vite + Three.js)
│   ├── package.json            # Node.js dependencies (React 18, Three.js, Vite)
│   ├── package-lock.json       # Exact locked dependency tree
│   ├── vite.config.js          # Vite build config with backend API proxy (/api -> :8080)
│   ├── index.html              # HTML shell
│   ├── public/                 # Static assets
│   │   └── data/               # Public test sample assets (STL cube & temperature CSV)
│   └── src/
│       ├── main.jsx            # React root mount point
│       ├── App.jsx             # Top-level engineering dashboard UI
│       ├── components/
│       │   ├── GeometryViewer.jsx   # Three.js interactive 3D CAD/STL viewer
│       │   ├── TemperatureViewer.jsx# Three.js 3D temperature point-cloud viewer
│       │   └── ThermalAnalysis.jsx  # 1D Thermal FEM dashboard with SVG charts
│       ├── styles/
│       │   └── App.css         # Modern engineering dashboard styling
│       └── services/
│           └── api.js          # HTTP API client layer
│
├── backend/                    # C++17 computational core
│   ├── CMakeLists.txt          # Backend build definition
│   ├── include/
│   │   ├── httplib.hpp         # Lightweight C++17 HTTP server (MIT License)
│   │   ├── stl_parser.hpp      # ASCII STL parser and geometry validator header
│   │   ├── csv_parser.hpp      # Temperature point-cloud CSV parser header
│   │   └── thermal_fem.hpp     # 1D Thermal FEM solver & analytical benchmark header
│   ├── src/
│   │   ├── main.cpp            # Backend entry point and REST API routes
│   │   ├── stl_parser.cpp      # Strict ASCII STL parser implementation
│   │   ├── csv_parser.cpp      # Strict Temperature CSV parser implementation
│   │   └── thermal_fem.cpp     # 1D Thermal FEM solver implementation (Gaussian elimination)
│   └── tests/
│       ├── CMakeLists.txt      # Test build configuration
│       ├── test_health.cpp     # Backend health endpoint unit test
│       ├── test_stl_parser.cpp # Automated test suite for STL validation
│       ├── test_csv_parser.cpp # Automated test suite for CSV validation (15 tests)
│       └── test_thermal_fem.cpp# Automated test suite for Thermal FEM (13 tests)
│
├── data/                       # Input datasets and validation benchmarks
│   ├── input/                  # Example problem definitions
│   │   ├── README.md           # Dataset provenance and units documentation
│   │   └── sample_cube_ascii.stl # Synthetic 12-triangle sample cube
│   └── validation/             # Benchmark solutions for numerical verification
│
├── results/                    # Computed simulation outputs and figures
│   ├── raw/                    # Raw simulation outputs (.csv, .json)
│   └── plots/                  # Visual plots (.png, .svg)
│
├── packaging/                  # Standalone Windows packaging assets
│   └── windows/                # Windowed launcher scripts & manifest
│
└── docs/                       # Comprehensive documentation
    ├── architecture.md         # System architecture, protocol, and data formats
    └── user_guide.md           # Developer setup and operational guide
```

---

## 3. Quickstart Guide

### Step 1: Configure & Build Backend via CMake
In a PowerShell terminal:

```powershell
# Configure CMake with MinGW Makefiles
cmake -S . -B build -G "MinGW Makefiles"

# Build all targets (backend + tests)
cmake --build build

# Run automated test suites (Health check + STL parser validation)
ctest --test-dir build --output-on-failure
```

### Step 2: Start C++ Backend Engine
```powershell
# Run the compiled backend binary
.\build\backend\workbench_backend.exe
```
The backend starts listening on `http://127.0.0.1:8080`.

### Step 3: Run React Frontend
In a second terminal:

```powershell
cd frontend
npm run dev
```

Open `http://localhost:5173` in your browser.

---

## 4. Geometry & Thermal Visualization Modules (Task B)

The workbench provides two interactive 3D inspection viewers under the **Geometry** and **Thermal Analysis** sections:

### A. 3D ASCII STL Geometry Viewer (Part 1)
- **File Input:** Click **📁 Select ASCII STL File** to load any ASCII STL file up to **20 MB**.
- **Quick Sample Test:** Click **Load Sample Cube** to instantly load the bundled 12-triangle benchmark model (`data/input/sample_cube_ascii.stl`).
- **3D Viewport Controls:**
  - **Rotate:** Left-click and drag.
  - **Pan:** Right-click and drag, or Shift + Left-click and drag.
  - **Zoom:** Mouse wheel.
  - **Reset View:** Restores initial camera angle and framing.
  - **Wireframe Toggle:** Switch between smooth CAD shading and polygonal mesh edges.
- **Diagnostics Display:** Displays solid name, triangle count, and exact bounding box coordinates ($L_x \times L_y \times L_z$).

### B. 3D Temperature Point-Cloud Viewer (Part 2)
- **Navigation:** Accessible under **Geometry** (via the **🌡 3D Temperature Point Cloud (CSV)** sub-tab) and directly under **Thermal Analysis**.
- **File Input:** Click **📁 Upload Temperature CSV** to load custom scalar temperature point clouds.
- **Sample Dataset:** Click **Load Sample Dataset (125 Nodes)** to instantly load `data/input/sample_temperature.csv`.
- **Expected CSV Format:**
  ```csv
  node_id,x_m,y_m,z_m,temperature_C
  1,0.000,0.000,0.000,20.00
  2,0.250,0.000,0.000,38.67
  ...
  ```
- **Physical Units:**
  - Coordinates ($x, y, z$): **Metres** ($\text{m}$).
  - Temperature: **Degrees Celsius** ($^\circ\text{C}$).
  - `node_id`: **Positive integer** (unique identifier).
- **Supported Limits:**
  - Maximum upload file size: **10 MB**.
  - Maximum dataset node count: **50,000 nodes**.
- **Validation Engine:** All parsing and validation is performed in C++17:
  - Rejects missing or out-of-order header columns.
  - Rejects empty files and header-only files.
  - Rejects duplicate `node_id` entries.
  - Rejects non-finite numbers (`NaN`, `inf`, `-inf`), invalid text, and malformed rows.
  - Safely handles constant-temperature fields without division by zero.
- **Interactive Features:**
  - **Cool-to-Hot Colormap:** Blue ($20^\circ\text{C}$) $\to$ Cyan $\to$ Green $\to$ Orange $\to$ Red ($100^\circ\text{C}$) matching a calibrated horizontal legend.
  - **Click-to-Inspect:** Click on any 3D node to highlight it with a spatial marker and view its Node ID, coordinates ($X, Y, Z$ in metres), and temperature in $^\circ\text{C}$.
  - **Point Size Adjustment:** Slider dynamically scales point visual diameter (6 px to 24 px).
  - **Responsive 3D Viewport:** Orbit controls (rotate, pan, zoom) with animated camera auto-fit.

---

## 5. 1D Steady-State Thermal FEM Solver (Task C)

Under **Thermal Analysis**, the workbench provides a complete, analytically verified 1D steady-state finite element solver:

### Physical Problem
- **Governing Equation:**
  $$\frac{d}{dx}\left(k A \frac{dT}{dx}\right) + q A = 0 \iff -k \frac{d^2T}{dx^2} = q$$
- **Parameters:**
  - Length $L = 1.0\text{ m}$
  - Cross-sectional Area $A = 1.0 \times 10^{-4}\text{ m}^2$
  - Thermal Conductivity $k = 10.0\text{ W/(m}\cdot\text{K)}$
  - Volumetric Heat Generation $q = 10000.0\text{ W/m}^3$
  - Left Boundary Temperature $T(0) = 100.0^\circ\text{C}$
  - Right Boundary Temperature $T(L) = 20.0^\circ\text{C}$

### Finite Element Formulation
- **Elements:** Uniform two-node linear elements ($N_e$ elements, $N = N_e + 1$ nodes).
- **Element Stiffness Matrix:**
  $$K^e = \frac{k A}{h} \begin{bmatrix} 1 & -1 \\ -1 & 1 \end{bmatrix}$$
- **Element Heat Generation Load Vector:**
  $$F^e = \frac{q A h}{2} \begin{bmatrix} 1 \\ 1 \end{bmatrix}$$
- **Linear Solver:** Gaussian elimination with partial pivoting (dense $N \times N$, zero external libraries).
- **Exact Analytical Benchmark Solution:**
  $$T(x) = 100 - 80\frac{x}{L} + \frac{q}{2k} x (L - x) = 100 - 80x + 500x(1-x)$$
  Peak temperature occurs at $x = 0.42\text{ m}$ with $T_{\text{max}} = 188.2^\circ\text{C}$.

### Mesh Convergence Verification
Because linear shape functions model linear variation exactly, nodal values are superconvergent. The maximum absolute midpoint error is strictly:
$$\Delta T_{\text{mid}} = \frac{q}{8k} h^2 = 125 \cdot h^2$$
As mesh resolution doubles, the midpoint error decreases by a factor of exactly $4.00$, confirming second-order quadratic convergence ($O(h^2)$):

| Mesh Elements ($N_e$) | Node Count ($N$) | Element Length $h$ (m) | Max Midpoint Error ($^\circ\text{C}$) | Error Ratio ($E_{k-1}/E_k$) | Observed Order ($p$) |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **10** | 11 | 0.1000 | 1.25000000 | — | — |
| **20** | 21 | 0.0500 | 0.31250000 | 4.000 | 2.000 |
| **40** | 41 | 0.0250 | 0.07812500 | 4.000 | 2.000 |
| **80** | 81 | 0.0125 | 0.01953125 | 4.000 | 2.000 |

### Interactive Frontend Features
- **Physical Controls:** Live parameter inputs with validation.
- **Mesh Selector:** Fast switching between 10, 20, 40, and 80 elements.
- **Interactive SVG Charts:** Dual visual charts comparing FEM vs. analytical profiles, with hover tooltips and convergence plots.
- **CSV Export:** One-click download of all computed nodal values and midpoint errors.

---

## 6. REST API Specification

### 1. `GET /api/health`
Health check and engine status.
- **Response (HTTP 200):**
  ```json
  {
    "status": "ok",
    "service": "Unified Engineering Workbench Backend",
    "version": "0.1.0",
    "cpp_standard": 201703,
    "compiler": "GCC 16.2.0"
  }
  ```

### 2. `POST /api/geometry/stl`
Parses and validates an ASCII STL file in C++.
- **Request:** Raw ASCII STL file content (`Content-Type: text/plain`).
- **Maximum File Size:** 20 MB.

### 3. `POST /api/geometry/temperature-csv`
Parses and validates a temperature point-cloud CSV in C++.
- **Request:** Raw CSV file content (`Content-Type: text/plain`).
- **Maximum File Size:** 10 MB | **Maximum Nodes:** 50,000.

### 4. `POST /api/thermal/solve`
Solves the 1D steady-state thermal FE problem and generates the convergence study in C++.
- **Request:** Optional JSON configuration object (`Content-Type: application/json`):
  ```json
  {
    "length": 1.0,
    "area": 0.0001,
    "conductivity": 10.0,
    "heat_generation": 10000.0,
    "t_left": 100.0,
    "t_right": 20.0,
    "elements": 40
  }
  ```
  *(Omit body or pass `{}` to solve standard benchmark parameters)*
- **Success Response (HTTP 200):**
  ```json
  {
    "status": "ok",
    "parameters": { ... },
    "selected_mesh": {
      "element_count": 40,
      "node_count": 41,
      "element_length_m": 0.025,
      "max_absolute_error_C": 0.078125,
      "nodes": [ ... ],
      "midpoints": [ ... ]
    },
    "convergence": [
      {"elements": 10, "nodes": 11, "h_m": 0.1, "max_error_C": 1.25, "convergence_rate": null},
      {"elements": 20, "nodes": 21, "h_m": 0.05, "max_error_C": 0.3125, "convergence_rate": 2.0},
      {"elements": 40, "nodes": 41, "h_m": 0.025, "max_error_C": 0.078125, "convergence_rate": 2.0},
      {"elements": 80, "nodes": 81, "h_m": 0.0125, "max_error_C": 0.01953125, "convergence_rate": 2.0}
    ]
  }
  ```
- **Error Response (HTTP 400):**
  ```json
  {
    "status": "error",
    "error": "Invalid parameter: Thermal conductivity k must be a positive finite number (got -10.000000 W/(m K))."
  }
  ```

---

## 7. Current Limitations & Roadmap
1. **ASCII Formats Only:** Only plain text ASCII STL and CSV files are accepted.
2. **1D Conduction Only:** Thermal FEM currently supports 1D steady-state conduction in uniform cross-sections.
3. **Pending Tasks:** Multi-threaded solver performance metrics (Task D), hardware optimization (Task E), and neural network surrogates (Task F) will be integrated in subsequent milestones.
