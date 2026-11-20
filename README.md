# Unified Engineering Workbench

[![C++ Standard](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/)
[![Compiler](https://img.shields.io/badge/GCC-16.2.0%20(MSYS2)-green.svg)](https://www.msys2.org/)
[![Frontend](https://img.shields.io/badge/Frontend-React%2018%20%2B%20Three.js-61dafb.svg)](https://threejs.org/)
[![Target OS](https://img.shields.io/badge/Platform-Windows%2011%20x64-blue.svg)](https://www.microsoft.com/windows)
[![Compliance](https://img.shields.io/badge/Assignment%20Status-Verified%20Complete-blue.svg)](ASSIGNMENT_COMPLIANCE.md)

An integrated computational workbench for engineering simulation, 1D finite-element thermal analysis, CAD geometry and temperature point-cloud visualization, multicore parallel scaling, embedded hardware simulation, and neural backpropagation verification, developed for the **PASS Science Works R&D Internship 2026–2027**.

---

## 1. Project Philosophy & Architecture

The workbench enforces a strict separation of concerns across a decoupled two-tier architecture:
- **C++17 Core Engine (`backend/`):** Executes all numerical computation, finite-element thermal solvers, Gaussian elimination, thread-pool concurrency, tokenized file parsing, simulated embedded hardware telemetry, and scalar neural backpropagation. Built with native Windows Sockets 2 (`ws2_32.lib`) and standard C++17 library components with zero heavy external frameworks.
- **React 18 Presentation Layer (`frontend/`):** Dedicated exclusively to user interaction, dashboard navigation, responsive WebGL 3D rendering (via Three.js), and visualization. Performs no numerical physics or backpropagation calculations in JavaScript.
- **Local REST API:** The frontend and backend communicate via a local REST API running on `http://127.0.0.1:8080`, allowing independent unit testing, headless verification, and clean modular maintenance.

For comprehensive design notes, see [`docs/architecture.md`](docs/architecture.md).

---

## 2. One-Click Execution & Quickstart Guide

### Option 1: Standalone One-Click Launch (`Launch.exe`) &mdash; Primary Delivery Gate
Double-clicking `Launch.exe` opens the complete working application on Windows 11 x64:
- **No terminal commands, no PowerShell prompts, no administrator rights, no npm/node package installation, and no first-run compilation required.**
- Automatically verifies backend executable (`workbench_backend.exe`) and frontend distribution assets (`dist/index.html`).
- Automatically inspects port availability (`8080` for C++ backend, `5173` for static UI server).
- Starts background processes cleanly, waits for backend health readiness (`/api/health`), and launches the default web browser to `http://127.0.0.1:5173`.
- Pressing any key or closing the launcher cleanly terminates child processes and deletes PID locks (`backend.pid`, `frontend.pid`).

*(Alternative script launcher: `launch_workbench.bat` is also provided in root and packaged folders).*

### Option 2: Editor Run Configuration (VS Code / Antigravity)
For evaluators running inside VS Code or Google Antigravity:
1. Open the extracted workbench workspace folder in VS Code or Antigravity.
2. Ensure the **C/C++** extension (`ms-vscode.cpptools`) is installed (prerequisite for debugging).
3. Open the **Run and Debug** view (`Ctrl+Shift+D`).
4. Select configuration: **"Launch Unified Engineering Workbench (Packaged Application)"** and press **F5** (or Run Without Debugging `Ctrl+F5`).
5. Alternatively, run the default build task (`Ctrl+Shift+B` or run task **"Run Workbench (Launch.exe)"** via `.vscode/tasks.json`).
6. *Note: The standalone launcher (`Launch.exe`) is completely independent and requires neither VS Code nor an internet connection.*

### Option 3: Developer Source Build Instructions (CMake + CTest)
To build both the C++ backend and the complete automated test suite from source:

```powershell
# Prerequisites: CMake 3.20+ and MinGW-w64 GCC (C++17 support)
# 1. Configure CMake with MinGW Makefiles
cmake -S . -B build -G "MinGW Makefiles"

# 2. Build all backend targets and unit tests
cmake --build build --config Release

# 3. Execute all automated C++ unit tests
ctest --test-dir build --output-on-failure

# 4. (Optional) Run frontend developer server
cd frontend
npm install
npm run dev
```

---

## 3. Directory Layout

```text
UnifiedEngineeringWorkbench/
├── Launch.exe                  # Primary Windows x64 native launcher binary
├── launch_workbench.bat        # Standalone Windows batch launcher script
├── serve_static.ps1            # Native lightweight static HTTP server (.NET HttpListener)
├── workbench_backend.exe       # Pre-compiled native C++17 REST backend executable
├── CMakeLists.txt              # Root CMake configuration (C++17, warnings, CTest)
├── README.md                   # Complete architectural, operational, and rubric reference
├── AI_USE_LOG.md               # Auditable log of AI interactions, edits & challenge test
├── GIT_EVIDENCE.md             # Git commit log and development provenance
├── OWNERSHIP_STATEMENT.md      # Legal ownership statement of original vs reused code
├── EFFORT_LOG.md               # Candidate effort breakdown (40-50 hours target)
├── .vscode/                    # Editor run and debug configurations
│   ├── launch.json             # VS Code / Antigravity launch targets
│   └── tasks.json              # Editor tasks (Run, Stop, Build, Test)
│
├── frontend/                   # React presentation layer (Vite + Three.js)
│   ├── package.json            # Frontend dependency manifest
│   ├── package-lock.json       # Exact locked dependency tree
│   ├── vite.config.js          # Vite configuration with /api proxy to :8080
│   └── src/                    # React components, Three.js viewers, and styling
├── dist/                       # Pre-built production frontend web assets
│
├── backend/                    # C++17 computational core
│   ├── CMakeLists.txt          # Backend build definition
│   ├── include/                # Modular C++ headers
│   │   ├── httplib.hpp         # In-house single-header HTTP server (MIT License)
│   │   ├── stl_parser.hpp      # Strict ASCII STL geometry parser
│   │   ├── csv_parser.hpp      # Temperature point-cloud CSV parser
│   │   ├── thermal_fem.hpp     # 1D Thermal FEA solver & analytical benchmark
│   │   ├── parallel_benchmark.hpp # Multicore CPU parallel benchmark & thread pool
│   │   ├── embedded_workbench.hpp # Simulated MCU, FPGA, and JTAG mock adapters
│   │   ├── scalar_backprop.hpp # Native C++ scalar backpropagation & gradient checking
│   │   └── hardware_info.hpp   # CPU detection & cache benchmark
│   ├── src/                    # C++ implementations
│   └── tests/                  # CTest automated test suites (positive, negative & numerical)
│
├── data/                       # Input datasets with documented provenance
│   ├── input/
│   │   ├── sample_cube_ascii.stl # Synthetic 12-triangle ASCII CAD model
│   │   └── sample_temperature.csv# Synthetic 125-node temperature point cloud
│   └── README.md               # Provenance, physical units, and synthetic data disclaimer
│
├── results/                    # Exported empirical evidence matching backend calculations
│   ├── raw/                    # Raw convergence, benchmark, and trajectory CSVs
│   │   ├── task_c_mesh_convergence.csv      # N=10, 20, 40, 80 midpoint errors & order p
│   │   ├── task_c_temperature_profiles.csv  # Exact vs FE nodal temperatures
│   │   ├── task_d_multicore_timings.csv     # 5 repetitions, median, speedup & efficiency
│   │   ├── task_d_benchmark_summary.json    # JSON benchmark output with 1e-8 C check
│   │   └── task_f_scalar_backprop_trajectory.csv # 100-step training trajectory
│   └── plots/                  # Publication-quality labeled vector figures
│       ├── task_c_temperature_profile.svg   # Temperature vs position & peak callout
│       ├── task_c_error_convergence.svg     # Log-log midpoint error slope O(h^2)
│       ├── task_d_speedup_scaling.svg       # Speedup scaling vs worker count
│       ├── task_d_efficiency.svg            # Parallel efficiency curve
│       └── task_f_loss_convergence.svg      # Loss J reduction over 100 steps
│
├── docs/                       # Technical documentation, evidence, and reports
│   ├── Handwritten_Backpropogation.pdf      # Strictly 2-page handwritten derivation
│   ├── Unified_Engineering_Workbench_Technical_Report.pdf  # Technical report (<= 6 pages)
│   ├── Unified_Engineering_Workbench_Technical_Report.docx # Editable report format
│   ├── DEMONSTRATION_WALKTHROUGH.md         # Walkthrough guide
│   ├── Demo_Evidence/          # 11 timestamped application screenshots & backend logs
│   ├── Task_F_Evidence/        # Scalar backpropagation validation evidence
│   └── Engineering_Workbench.bundle         # Verifiable standalone Git bundle
│
└── release/                    # Clean Windows x64 portable distribution bundle
```

---

## 4. Module-by-Module Technical Overview

### Task A: Coherent Interface, Backend Diagnostics & One-Click Delivery
- **Unified Interface:** Coherent tabs for Geometry, Thermal Analysis, Multicore Performance, Embedded Hardware, and Backpropagation.
- **Diagnostics & Status:** Real-time health indicator polling `/api/health`, showing compiler version, C++ standard (`C++17`), uptime, and active TCP ports.
- **Responsive Execution:** Heavy numerical tasks and benchmarks run asynchronously without blocking the UI.
- **Port Management:** PID tracking and graceful shutdown ensure all local ports (`8080`, `5173`) are released immediately on exit.

### Task B: CAD Geometry & Temperature Point-Cloud Visualization
- **ASCII STL Parser:** Validates solid header, normal vectors, vertex triplets, and endsolid tokens up to 20 MB. Computes exact axis-aligned bounding boxes ($L_x, L_y, L_z$) and renders 3D shaded meshes with Three.js (orbit, pan, zoom, fit-to-view, wireframe toggle).
- **ANSYS Temperature CSV Viewer:** Parses CSV nodal temperature results (`node_id,x_m,y_m,z_m,temperature_C`) up to 10 MB / 50,000 nodes. Renders a continuous 3D scalar point cloud with custom colormap shaders, dynamic color legend, and interactive node inspection.
- **Data Provenance & Synthetic Disclaimer:** In strict adherence to assignment requirements, `data/input/sample_temperature.csv` is explicitly labeled a **synthetic dataset** generated analytically from the 3D Poisson equation, and is **never** represented as actual commercial ANSYS export measurements.
- **Error Handling:** Robust C++ rejection of malformed tokens, missing header columns, non-finite values (`NaN`, `Inf`), and empty files.

### Task C: 1D Steady-State Thermal FEA & Interdisciplinary Convergence
- **Governing Physics:** Solves steady-state 1D heat conduction along a uniform rod with volumetric heat generation and insulated lateral surfaces:
  $$-\frac{d}{dx}\left(k A \frac{dT}{dx}\right) = q A \quad \Longrightarrow \quad -k \frac{d^2T}{dx^2} = q$$
- **Benchmark Parameters:** Length $L = 1.0\text{ m}$, area $A = 10^{-4}\text{ m}^2$, thermal conductivity $k = 10.0\text{ W/(m}\cdot\text{K)}$, volumetric generation $q = 10,000\text{ W/m}^3$.
- **Boundary Conditions:** Prescribed Dirichlet temperatures at both rod ends:
  $$T(0) = 100.0\,^\circ\text{C}, \quad T(L) = 20.0\,^\circ\text{C}$$
- **Exact Quadratic Analytical Benchmark:**
  $$T_{\text{exact}}(x) = T_{\text{left}} - (T_{\text{left}} - T_{\text{right}})\left(\frac{x}{L}\right) + \frac{q}{2k} x(L - x) = 100 - 80x + 500x(1-x)$$
  Peak temperature occurs at $x = 0.4200\text{ m}$ with $T_{\max} = 188.2000\,^\circ\text{C}$.
- **Finite Element Formulation:** Linear two-node elements ($N = 10, 20, 40, 80$). Global stiffness matrix assembled and solved via Gaussian elimination with partial pivoting.
- **Midpoint Error Evaluation:** Evaluates finite element linear interpolation $T_{\text{fem}}(x_{\text{mid}}) = 0.5(T_e + T_{e+1})$ against the exact solution at element midpoints, capturing the interior quadratic curvature.
- **Convergence Verification:**
  - $N=10$ ($h=0.1000\text{ m}$): Max midpoint error $= 1.250000\,^\circ\text{C}$
  - $N=20$ ($h=0.0500\text{ m}$): Max midpoint error $= 0.312500\,^\circ\text{C}$ (Ratio: $4.00$, $p = 2.00$)
  - $N=40$ ($h=0.0250\text{ m}$): Max midpoint error $= 0.078125\,^\circ\text{C}$ (Ratio: $4.00$, $p = 2.00$)
  - $N=80$ ($h=0.0125\text{ m}$): Max midpoint error $= 0.019531\,^\circ\text{C}$ (Ratio: $4.00$, $p = 2.00$)
  - Proves exact asymptotic second-order convergence $O(h^2)$. Results exported to `results/raw/task_c_mesh_convergence.csv` and plotted in `results/plots/task_c_error_convergence.svg`.

### Task D: Multicore CPU Parallel Execution & Scaling
- **Concurrency Architecture:** Bounded thread pool using standard C++ threads (`std::thread`, `std::atomic`) executing independent thermal solves across configurable worker counts (1, 2, and up to 4 threads).
- **Reproducible Batch Workload:** Deterministic Mersenne Twister batch generator (`std::mt19937`, fixed seed `42`), generating 100 independent cases with varied physical conductivity $k \in [5, 50]\text{ W/(m}\cdot\text{K)}$ and heat source $q \in [1000, 50000]\text{ W/m}^3$. Results collected in deterministic input order.
- **Fair Wall-Clock Timing:** C++ `std::chrono::steady_clock` timing excluding file I/O, compilation, and rendering. Measures 1 warm-up run and 5 measured repetitions per configuration, computing the median time.
- **Speedup & Efficiency:**
  - Serial ($p=1$ baseline): Median $= 32.81\text{ ms}$, Speedup $= 1.00\times$, Efficiency $= 100\%$
  - Parallel ($p=2$ workers): Median $= 21.83\text{ ms}$, Speedup $= 1.50\times$, Efficiency $= 75.1\%$
  - Parallel ($p=4$ workers): Median $= 13.75\text{ ms}$, Speedup $= 2.39\times$, Efficiency $= 59.6\%$
- **Numerical Correctness Verification:** Maximum absolute temperature difference between serial and multicore parallel solutions is strictly verified:
  $$\max |T_{\text{serial}} - T_{\text{parallel}}| = 0.00000000\,^\circ\text{C} \quad (\le 10^{-8}\,^\circ\text{C} \text{ tolerance strictly satisfied})$$
  Exported to `results/raw/task_d_multicore_timings.csv` and plotted in `results/plots/task_d_speedup_scaling.svg`.

### Task E: Embedded-System Integration Design (Simulated Mocks)
- **Simulated Hardware Disclaimer:** All embedded hardware operations are executed via C++ mock adapters (`backend/src/embedded_workbench.cpp`) with clear simulated labeling in the UI. Physical fabrication and wiring are outside scope.
- **Architectural Role Distinction: Why JTAG is a Debug Interface, NOT a Compute Board:**
  - The JTAG adapter (FTDI FT2232H) implements the IEEE 1149.1 Standard Test Access Port (TAP) and ARM SWD protocols. It is exclusively an external hardware diagnostic and programming bridge for boundary scan, register access, in-circuit emulation (ICE), and flash loading. It possesses **no application compute core, no execution memory, and does not run software workloads**.
  - In contrast, the **STM32H743ZI MCU** (ARM Cortex-M7 @ 480 MHz) executes real-time control firmware, and the **AMD/Xilinx Artix-7 XC7A100T FPGA** executes parallel spatial digital logic (101,440 logic cells).
- **Electrical Architecture:** Full block diagram and 16-signal interface table documented in `docs/architecture.md` and technical reports, detailing power rails (5V VBUS, 3.3V VDD, 1.8V VCCAUX, 1.0V VCCINT), ground planes, voltage level shifters (TXS0108E), and connector pinouts.
- **Mock Adapters & Fault Injection:** Demonstrates device discovery, capabilities, connection states, 3.3V operating telemetry, and simulated recoverable faults (`CRC_MISMATCH`, `FRAMING_ERROR`, `TIMEOUT`) with automated link recovery.

### Task F: Scalar Neural Backpropagation Engine
- **Regression Problem Formulation:**
  - Input sample $x = 1.0$, target $y = 2.0$.
  - Hidden activation $h = \tanh(wx + b)$, prediction $\hat{y} = vh + c$, squared loss $J = \frac{1}{2}(\hat{y} - y)^2$.
  - Initial parameters: $w_0 = 0.5, b_0 = 0.0, v_0 = 1.0, c_0 = 0.0$, learning rate $\eta = 0.1$.
- **Handwritten Derivation:** Complete 2-page appendix scan (`docs/Handwritten_Backpropogation.pdf`) showing forward pass, four chain-rule partial derivatives ($\frac{\partial J}{\partial v}, \frac{\partial J}{\partial c}, \frac{\partial J}{\partial w}, \frac{\partial J}{\partial b}$), Step 0 numerical values, one simultaneous gradient-descent update, and physical explanation of gradient direction.
- **Native C++ Implementation:** Pure C++17 implementation in `backend/src/scalar_backprop.cpp` without third-party autodiff libraries.
- **Central Finite Difference Gradient Checking:** Every analytical gradient is checked at every step using symmetric central differences with perturbation $\epsilon = 10^{-6}$:
  $$\frac{\partial J}{\partial \theta} \approx \frac{J(\theta + \epsilon) - J(\theta - \epsilon)}{2\epsilon}, \quad \text{Tolerance: } \left|\frac{\partial J}{\partial \theta}_{\text{analytical}} - \frac{\partial J}{\partial \theta}_{\text{numerical}}\right| \le 10^{-5}$$
  Actual measured maximum error: $1.1302 \times 10^{-10} \ll 10^{-5}$ (all 101 checks passed).
- **Simultaneous Parameter Update & Trajectory:** Updates all 4 parameters simultaneously using gradients evaluated at $\boldsymbol{\theta}^{(t)}$. Over 100 training steps, loss drops monotonically from $1.1825$ to $1.60 \times 10^{-13}$. Full trajectory exported to `results/raw/task_f_scalar_backprop_trajectory.csv` and plotted in `results/plots/task_f_loss_convergence.svg`.

---

## 5. Verification & Test Suite Summary

All automated C++ unit tests run via CTest and standalone test suite runners:

| Test Suite Executable | Source File | Tests | Focus Area | Status |
| :--- | :--- | :---: | :--- | :---: |
| `HealthCheckTest` (`backend_tests.exe`) | `test_health.cpp` | 3 | REST server health ping, socket loopback & compiler metadata | **PASS (3/3)** |
| `StlParserTest` (`test_stl_parser.exe`) | `test_stl_parser.cpp` | 8 | Positive & negative ASCII STL syntax, boundaries & normal vectors | **PASS (8/8)** |
| `CsvParserTest` (`test_csv_parser.exe`) | `test_csv_parser.cpp` | 15 | Temperature CSV validation, headers, non-finite values & limits | **PASS (15/15)** |
| `ThermalFemTest` (`test_thermal_fem.exe`)| `test_thermal_fem.cpp` | 13 | 1D FE assembly, Gaussian solver, $O(h^2)$ midpoint convergence | **PASS (13/13)** |
| `ParallelBenchmarkTest` (`test_parallel_benchmark.exe`) | `test_parallel_benchmark.cpp` | 12 | Thread pool, 5 repetitions, $\le 10^{-8}\,^\circ\text{C}$ numerical agreement | **PASS (12/12)** |
| `HardwareTest` (`test_hardware.exe`) | `test_hardware.cpp` | 11 | CPUID detection, cache hierarchy & memory access stride | **PASS (11/11)** |
| `NeuralSurrogateTest` (`test_neural_surrogate.exe`) | `test_neural_surrogate.cpp` | 8 | MLP forward inference, activations & physical normalization | **PASS (8/8)** |
| `NeuralTrainingTest` (`test_neural_training.exe`) | `test_neural_training.cpp` | 6 | FEM surrogate training pipeline & Adam optimizer convergence | **PASS (6/6)** |
| `NeuralApiTest` (`test_neural_api.exe`) | `test_neural_api.cpp` | 7 | Neural surrogate REST endpoints & concurrent request handling | **PASS (7/7)** |
| `EmbeddedWorkbenchTest` (`test_embedded_workbench.exe`) | `test_embedded_workbench.cpp` | 20 | Tri-device mock states, telemetry streams & fault recovery | **PASS (20/20)** |
| `ScalarBackpropTest` (`test_scalar_backprop.exe`) | `test_scalar_backprop.cpp` | 9 | Forward pass, chain rule, central difference check & 100 steps | **PASS (9/9)** |
| `ScalarBackpropApiTest` (`test_scalar_backprop_api.exe`) | `test_scalar_backprop_api.cpp` | 8 | REST endpoints `/api/neural/scalar-backprop`, JSON serialization | **PASS (8/8)** |

**Total Automated C++ Tests: 12 Test Suites, 120 Individual Tests &mdash; 120/120 (100%) Passing.**

---

## 6. AI Usage & Critical Evaluation Summary

In accordance with the assignment disclosure policy:
- **AI Assistants Employed:** Google Antigravity & Gemini 3.8 Flash/Pro models.
- **Log Location:** Complete auditable interaction log recorded in [`AI_USE_LOG.md`](AI_USE_LOG.md) and [`docs/AI_USE_LOG.md`](docs/AI_USE_LOG.md).
- **Documented Deliberate Challenge Test:** Conducted a documented challenge test in Log Entry 14 where an AI tool suggested forward finite differences ($O(\epsilon)$ truncation error) and in-place sequential parameter updates. The candidate critically identified the flaws, rejected the unrigorous code, and enforced symmetric central differences ($O(\epsilon^2)$) and simultaneous parameter updates, achieving $1.13 \times 10^{-10}$ agreement.

---

## 7. Known Limitations & Technical Notes

1. **ASCII Data Formats:** Geometry and temperature point-cloud parsers accept standard ASCII STL and CSV files. Binary STL files are detected and rejected with actionable error messages.
2. **1D Thermal Conduction Scope:** Thermal FE analysis models 1D steady-state heat conduction along a uniform rod with constant thermal properties and Dirichlet boundary conditions.
3. **Simulated Hardware Boundaries:** Embedded MCU, FPGA, and JTAG adapters run as native C++ mock state machines for diagnostic modeling; physical hardware programming and physical FPGA bitstreams are outside project scope.
4. **Local Single-User Operation:** The REST API binds strictly to localhost loopback (`127.0.0.1`), intended for secure single-workstation engineering analysis without external network exposure.
