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
│       │   ├── ThermalAnalysis.jsx  # 1D Thermal FEA solver dashboard with SVG profile
│       │   ├── MeshConvergence.jsx  # ASME V&V 20 grid refinement study (10, 20, 40, 80 elements)
│       │   ├── EmbeddedHardwareViewer.jsx # Simulated MCU, FPGA, and JTAG telemetry & fault injection
│       │   ├── PerformanceBenchmark.jsx # Multicore parallel scaling dashboard & Amdahl's Law charts
│       │   ├── HardwareViewer.jsx   # CPU detection, cache hierarchy & memory stride dashboard
│       │   ├── NeuralSurrogateViewer.jsx # Neural network physics surrogate dashboard & comparison
│       │   └── ScalarBackpropagationViewer.jsx # Task F scalar backpropagation benchmark (100-step trajectory)
│       ├── styles/
│       │   └── App.css         # Modern engineering dashboard styling
│       └── services/
│           └── api.js          # HTTP API client layer (all REST endpoints)
│
├── backend/                    # C++17 computational core
│   ├── CMakeLists.txt          # Backend build definition
│   ├── include/
│   │   ├── httplib.hpp         # Lightweight C++17 HTTP server (MIT License)
│   │   ├── stl_parser.hpp      # ASCII STL parser and geometry validator header
│   │   ├── csv_parser.hpp      # Temperature point-cloud CSV parser header
│   │   ├── thermal_fem.hpp     # 1D Thermal FEM solver & analytical benchmark header
│   │   ├── parallel_benchmark.hpp # Multicore CPU benchmark & thread pool header
│   │   ├── hardware_info.hpp   # CPUID hardware detection & cache benchmark header
│   │   ├── embedded_workbench.hpp # Simulated MCU, FPGA, and JTAG mock adapters header
│   │   ├── neural_surrogate.hpp# C++17 MLP neural surrogate inference engine header
│   │   └── neural_training.hpp # Physics training pipeline & lifecycle manager header
│   ├── src/
│   │   ├── main.cpp            # Backend entry point and REST API routes
│   │   ├── stl_parser.cpp      # Strict ASCII STL parser implementation
│   │   ├── csv_parser.cpp      # Strict Temperature CSV parser implementation
│   │   ├── thermal_fem.cpp     # 1D Thermal FEM solver implementation (Gaussian elimination)
│   │   ├── parallel_benchmark.cpp # CPU parallel benchmark harness & atomic dispatcher
│   │   ├── hardware_info.cpp   # CPUID detection & memory access stride benchmark
│   │   ├── neural_surrogate.cpp# Multilayer perceptron forward inference implementation
│   │   └── neural_training.cpp # Backpropagation, Adam optimizer & API serialization
│   └── tests/
│       ├── CMakeLists.txt      # Test build configuration
│       ├── test_health.cpp     # Backend health endpoint unit test
│       ├── test_stl_parser.cpp # Automated test suite for STL validation
│       ├── test_csv_parser.cpp # Automated test suite for CSV validation (15 tests)
│       ├── test_thermal_fem.cpp# Automated test suite for Thermal FEM (13 tests)
│       ├── test_parallel_benchmark.cpp # Automated test suite for Multicore Benchmarking (12 tests)
│       ├── test_hardware.cpp   # Automated test suite for Hardware Detection & Benchmarking (11 tests)
│       ├── test_neural_surrogate.cpp # Unit tests for MLP forward propagation & activations (8 tests)
│       ├── test_neural_training.cpp # Unit tests for FEM training pipeline & Adam optimizer (6 tests)
│       └── test_neural_api.cpp # Integration tests for neural REST API & thread safety (7 tests)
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

### 5. `POST /api/performance/benchmark`
Executes reproducible multicore CPU parallel benchmarking of independent thermal simulation cases in C++.
- **Request:** Optional JSON configuration object (`Content-Type: application/json`):
  ```json
  {
    "cases": 100,
    "elements": 40,
    "repetitions": 5,
    "warmup_runs": 1,
    "seed": 42,
    "worker_counts": [1, 2, 4]
  }
  ```
  *(Omit body or pass `{}` to run standard benchmark configuration)*
- **Success Response (HTTP 200):**
  ```json
  {
    "status": "ok",
    "service": "Multicore Thermal FEM Benchmark",
    "configuration": {
      "cases": 100,
      "elements": 40,
      "repetitions": 5,
      "warmup_runs": 1,
      "seed": 42,
      "worker_counts": [1, 2, 4]
    },
    "system_info": {
      "hardware_concurrency": 8,
      "compiler": "GCC 16.2.0",
      "cpp_standard": "C++201703",
      "os": "Windows x64",
      "build_mode": "Debug"
    },
    "serial_timing": {
      "worker_count": 0,
      "median_ms": 52.1862,
      "min_ms": 50.6720,
      "max_ms": 55.3428,
      "speedup": 1.0,
      "efficiency": 1.0,
      "raw_times_ms": [55.3428, 52.1862, 53.0009, 50.6720, 52.0266]
    },
    "parallel_timings": [
      {
        "worker_count": 1,
        "median_ms": 49.7477,
        "min_ms": 48.1589,
        "max_ms": 51.5311,
        "speedup": 1.0490,
        "efficiency": 1.0490,
        "raw_times_ms": [51.5311, 50.2845, 48.1589, 49.4379, 49.7477]
      },
      {
        "worker_count": 2,
        "median_ms": 25.0337,
        "min_ms": 24.2029,
        "max_ms": 26.2468,
        "speedup": 2.0846,
        "efficiency": 1.0423,
        "raw_times_ms": [24.2029, 25.0337, 24.5194, 26.2468, 25.2096]
      },
      {
        "worker_count": 4,
        "median_ms": 12.1114,
        "min_ms": 10.6997,
        "max_ms": 13.7576,
        "speedup": 4.3088,
        "efficiency": 1.0772,
        "raw_times_ms": [13.7576, 12.8767, 11.5470, 10.6997, 12.1114]
      }
    ],
    "verification": {
      "passed": true,
      "cases_checked": 100,
      "max_temperature_diff_C": 0.0,
      "tolerance_C": 1e-8,
      "error_message": ""
    },
    "sample_cases": [ ... ]
  }
  ```
- **Error Response (HTTP 400):**
  ```json
  {
    "status": "error",
    "error": "Invalid case count: must be between 1 and 2000 cases (got 0)."
  }
  ```

---

## 7. Multicore CPU Parallel Benchmarking (Task D)

### Empirical Concurrency Architecture
The workbench implements reproducible multicore benchmarking comparing sequential execution against CPU thread pools running independent 1D steady-state thermal FEM simulations.

1. **Deterministic Case Generation:**
   - Independent simulation cases are generated with a deterministic pseudo-random seed (`std::mt19937`, default seed `42`).
   - Physical parameter variation ranges:
     - Thermal conductivity $k \in [2.0, 40.0]\text{ W/(m}\cdot\text{K)}$
     - Volumetric heat generation $q \in [2000.0, 40000.0]\text{ W/m}^3$
     - Boundary conditions: $T(0) = 100.0^\circ\text{C}$, $T(L) = 20.0^\circ\text{C}$, $L = 1.0\text{ m}$, $A = 10^{-4}\text{ m}^2$

2. **C++17 Thread Pool & Work Dispatch:**
   - Uses `std::thread` worker pool bounded strictly by `std::thread::hardware_concurrency()`.
   - **Dynamic Atomic Dispatch:** Workers fetch tasks via `std::atomic<size_t> next_case_idx{0}` without global locks in the simulation loop.
   - **Thread Safety & Zero Shared Mutable State:** Each FEM problem instance is completely re-entrant and thread-isolated.
   - **Deterministic Output Order:** Solved results are placed directly into preallocated slots (`results[idx]`), preserving identical ordering regardless of thread scheduling.
   - **Clean Worker Joining:** All worker threads are joined synchronously before returning results.

3. **Strict Numerical Verification:**
   - Every benchmark run validates parallel solutions against the serial baseline node-by-node.
   - **Verification Threshold:** Maximum absolute temperature difference must satisfy:
     $$\Delta T_{\max} = \max_{c, i} |T^{\text{serial}}_{c, i} - T^{\text{par}}_{c, i}| \le 1.0 \times 10^{-8}\,^\circ\text{C}$$
   - Any violation triggers an immediate verification failure badge in the dashboard.

4. **Timing Methodology & Statistical Rigor:**
   - High-resolution timing measured strictly in C++ using `std::chrono::steady_clock`.
   - Excludes frontend rendering, network latency, and case generation time.
   - Supports initial untimed warm-up passes (default 1) to eliminate CPU cache cold-start effects.
   - Measures multiple timed repetitions (default 5) and computes the **median runtime** to eliminate operating system scheduling jitter.
   - **Speedup:** $S = T_{\text{serial\_median}} / T_{\text{par\_median}}$
   - **Parallel Efficiency:** $E = S / W$

### Measured Benchmark Results
The following empirical measurements were captured on the development environment (**8-core CPU, GCC 16.2.0, Windows x64**) with 100 cases, 40 mesh elements per case, 1 warm-up run, and 5 timed repetitions:

| Execution Mode | Worker Threads ($W$) | Median Runtime (ms) | Min (ms) | Max (ms) | Speedup ($S$) | Efficiency ($E$) | Numerical Agreement ($\Delta T_{\max}$) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **Serial Baseline** | 1 | **52.19** | 50.67 | 55.34 | **1.00x** | 100.0% | Baseline |
| **Parallel Pool** | 1 | **49.75** | 48.16 | 51.53 | **1.05x** | 104.9% | $0.00^\circ\text{C} \le 10^{-8}$ |
| **Parallel Pool** | 2 | **25.03** | 24.20 | 26.25 | **2.08x** | 104.2% | $0.00^\circ\text{C} \le 10^{-8}$ |
| **Parallel Pool** | 4 | **12.11** | 10.70 | 13.76 | **4.31x** | 107.7% | $0.00^\circ\text{C} \le 10^{-8}$ |

### Scalability & Amdahl's Law
According to **Amdahl's Law**, speedup is governed by:
$$S(W) = \frac{1}{(1 - p) + \frac{p}{W}}$$
Because individual thermal FEM cases are embarrassingly parallel with zero cross-case dependencies, the parallel fraction $p \approx 0.99$. The superlinear efficiency observed at 4 workers is typical of L1/L2 cache locality enhancement when subdividing 100 cases across separate CPU core caches.

---

## 8. Hardware Capability & Cache Optimization (Task E)

### CPU Feature Detection & Cache Hierarchy Inspection
The workbench directly queries host processor architecture, topology, and SIMD instruction capabilities via native x86/x64 `__cpuid` intrinsics and Windows system queries:
- **Processor Identification:** Vendor string, processor model, architecture (`x86_64`), logical core count (`std::thread::hardware_concurrency()`), and physical core count.
- **Cache Hierarchy:** L1 Data Cache, L1 Instruction Cache, L2 Cache, L3 Shared Cache, and cache line size (64 bytes).
- **SIMD Vector Extensions:** Detection of SSE, SSE2, SSE3, SSSE3, SSE4.1, SSE4.2, AVX, AVX2, FMA3, and AVX-512 extensions.

### Memory Access Stride Benchmark
Quantifies the memory hierarchy performance cliff when striding across memory:
- **Sequential Access (Stride 1):** Maximizes spatial locality and hardware prefetcher efficiency (~1.8–2.5 GB/s).
- **Strided Access (Strides 2, 4, 8, 16, 32, 64):** As stride size increases beyond the 64-byte cache line boundary, cache line utilization drops, resulting in measured 3x–6x latency increases and bandwidth degradation.
- **Interactive SVG Dashboard:** Live bandwidth comparison bar chart, latency curve, and CSV export.

---

## 9. Neural Network Physics Surrogate (Task F)

### Deep Learning Architecture & Mathematical Formulation
A lightweight, pure C++17 Multilayer Perceptron (MLP) serving as a high-speed surrogate model for 1D steady-state thermal simulations:
- **Architecture:** 4 input features ($k, q, T_{\text{left}}, T_{\text{right}}$) $\to$ 2 hidden layers with 32 neurons each (LeakyReLU/ReLU) $\to$ 41 linear output neurons representing rod nodal temperatures.
- **Physical Normalization:** Safe Min-Max scaling with $\epsilon = 10^{-9}$ zero-division guards ensures inputs and outputs are scaled to $[0.0, 1.0]$ without numerical instability.
- **Backpropagation & Adam Optimizer:** In-memory gradient backpropagation with Adam optimization ($m_t, v_t$ running moments) achieving >99.9% loss reduction in ~2.5 seconds.
- **Unseen Generalization:** Evaluated on 40 strictly separated validation cases, achieving:
  - Mean Absolute Error ($MAE$): $\approx 6.87^\circ\text{C}$
  - Root Mean Squared Error ($RMSE$): $\approx 9.81^\circ\text{C}$
  - Coefficient of Determination ($R^2$): $0.9789$
  - Relative Error: $5.73\%$
- **Empirical Speedup:**
  - Neural Surrogate Latency: $\approx 22\ \mu\text{s}$
  - Thermal FEM Solver Latency: $\approx 405\ \mu\text{s}$
  - Measured Speedup: $\approx 18.2\times$ faster than numerical solver.

---

## 10. Milestone Completion Status

All required assignment milestones (Tasks A through F) are fully implemented, tested, and verified:

| Milestone | Module Name | Backend Engine | Frontend Presentation | Test Verification |
| :--- | :--- | :--- | :--- | :--- |
| **Task A** | System Foundation & Health | C++17 REST Server (`/api/health`) | App Header Status Pill | `HealthCheckTest` (100% pass) |
| **Task B.1** | CAD Geometry Discretization | ASCII STL Parser (`/api/geometry/stl`) | Three.js 3D Mesh Viewer | `StlParserTest` (8 tests pass) |
| **Task B.2** | Thermal Point-Cloud Viewer | Temperature CSV Parser (`/api/geometry/temperature-csv`) | Three.js Heatmap Viewer | `CsvParserTest` (15 tests pass) |
| **Task C** | 1D Thermal FEM Simulation | Gaussian Elimination & Convergence (`/api/thermal/solve`) | SVG Mesh Solution & Convergence Table | `ThermalFemTest` (13 tests pass) |
| **Task D** | Multicore CPU Parallel Scaling | C++ Thread Pool & Atomic Dispatch (`/api/performance/benchmark`) | SVG Speedup & Efficiency Curves | `ParallelBenchmarkTest` (12 tests pass) |
| **Task E** | Hardware & Cache Optimization | CPUID Detection & Stride Benchmark (`/api/hardware/info`, `/benchmark`) | Hardware Dashboard & Cache Charts | `HardwareTest` (11 tests pass) |
| **Task F** | Neural Physics Surrogate | MLP Engine, Adam Training & Live API (`/api/neural/*`) | Neural Comparison Dashboard & Curves | `NeuralSurrogateTest`, `NeuralTrainingTest`, `NeuralApiTest` (21 tests pass) |

---

## 11. Known Limitations & Technical Notes

1. **ASCII Formats Only:** Geometry and point clouds require standard plain text ASCII STL and CSV files (binary STL is rejected with a descriptive error).
2. **1D Conduction Only:** The physical simulation solves 1D steady-state thermal conduction with uniform area $A$ and Dirichlet boundary conditions.
3. **In-Memory Neural Model:** The neural network weights and scalers reside in backend memory. If the backend server process is restarted, the model initializes to an untrained state; click **"Train Neural Model Now"** in the UI to recalibrate it in ~2 seconds.
4. **Surrogate Approximation:** The neural network provides an approximation suitable for instant exploration and interactive digital twins. The C++ Thermal FEM solver remains the gold standard for high-precision verification.
