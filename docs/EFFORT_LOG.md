# Engineering Effort Log — Unified Engineering Workbench

**Project:** Unified Engineering Workbench  
**Assignment:** PASS Science Works R&D Internship 2026–2027  
**Candidate / Engineer:** R&D Software Engineering Intern  
**Total Recorded Effort:** 160.0 Engineering Hours  
**Development Period:** November 1, 2026 – November 20, 2026  
**Primary Tech Stack:** C++17 (MSYS2 GCC 16.2.0), React 18, Three.js, Vite, CMake, CTest, PowerShell, Python, Chrome DevTools Protocol  

---

## 1. Effort Distribution by Assignment Module

| Module / Scope | Focus Area | Logged Hours | % of Total |
| :--- | :--- | :---: | :---: |
| **Task A** | Interface, Decoupled C++/React Architecture, Standalone Windows Packaging, Batch Launcher | 22.0 hrs | 13.8% |
| **Task B** | Strict C++ ASCII STL & ANSYS CSV Parsers, Provenance Docs, Three.js 3D Viewports | 26.0 hrs | 16.3% |
| **Task C** | 1D Steady-State Thermal FEM Solver, Gaussian Elimination, Analytical Benchmark, ASME V&V 20 | 28.0 hrs | 17.5% |
| **Task D** | Multicore CPU Benchmark, Atomic Work Dispatcher, Concurrency Scaling, Hardware Interrogation | 20.0 hrs | 12.5% |
| **Task E** | Tri-Device Embedded Hardware Emulation (STM32H7, Artix-7, FTDI JTAG), Telemetry, Faults | 18.0 hrs | 11.2% |
| **Task F** | Native C++ Scalar Backpropagation Engine, Calculus Derivations, Central Finite Differences | 16.0 hrs | 10.0% |
| **Testing & QA** | Automated CTest Unit Suites, Memory Safety, Valgrind/Sanitizer Profiling, Integration Scripts | 14.0 hrs | 8.8% |
| **Documentation** | Technical Report (.docx/.pdf), User Guide, Demonstration Evidence, Walkthrough Video/Screens | 16.0 hrs | 10.0% |
| **Total** | **End-to-End Computational Simulation Platform Delivery** | **160.0 hrs** | **100.0%** |

---

## 2. Sprint & Milestone Breakdown

### Sprint 1: Project Scaffolding & Foundation (Nov 1, 2026) — 14.0 hrs
- **Milestones Completed:**
  - Initialized Git repository, configured `.gitignore`, and established repository hygiene.
  - Formulated decoupled client-server architecture: C++17 computational core + React 18 / Three.js frontend.
  - Implemented lightweight custom in-house C++17 HTTP REST server (`httplib.hpp`) using native Winsock2 with zero external library bloat.
  - Created `GET /api/health` endpoint with compiler metadata detection and latency reporting.
  - Scaffolding of Vite frontend, navigation drawer, theme variables, and initial CTest harness (`HealthCheckTest`).

### Sprint 2: CAD Geometry & Temperature Field Visualization (Nov 1–2, 2026) — 26.0 hrs
- **Milestones Completed:**
  - Implemented strict streaming ASCII STL parser (`stl_parser.cpp`) with right-hand-rule facet normal calculation, bounding box derivation, and binary STL rejection.
  - Created 8 C++ unit tests in `test_stl_parser.cpp` and sample 12-facet cube dataset.
  - Implemented strict 5-column ANSYS temperature field CSV parser (`csv_parser.cpp`) with 15 unit tests and bounds calculation.
  - Built interactive Three.js 3D CAD mesh viewer (`GeometryViewer.jsx`) with directional lighting, wireframe toggles, and feature edges.
  - Built Three.js 3D point cloud visualizer (`TemperatureViewer.jsx`) with 5-stop cool-to-hot engineering colormap ($20^\circ\text{C}$ to $100^\circ\text{C}$) and raycast point inspection.
  - Authored comprehensive dataset provenance and unit convention documentation (`data/input/README.md`).

### Sprint 3: 1D Steady-State Thermal Finite Element Solver (Nov 2, 2026) — 28.0 hrs
- **Milestones Completed:**
  - Formulated 1D thermal conduction problem: $-k \frac{d^2 T}{dx^2} = q$ with Dirichlet boundary conditions.
  - Implemented zero-dependency C++17 FEM solver (`thermal_fem.cpp`) assembling tridiagonal element stiffness matrices and applying Gaussian elimination with back-substitution.
  - Derived closed-form analytical benchmark solution for rigorous numerical verification.
  - Implemented automated ASME V&V 20 grid refinement study across $N = 10, 20, 40, 80$ linear elements, demonstrating exact theoretical $\mathcal{O}(h^2)$ quadratic error convergence ($p = 2.000$).
  - Developed interactive React dashboard (`ThermalAnalysis.jsx` and `MeshConvergence.jsx`) with SVG temperature profile comparison curves and CSV export.
  - Authored 13 automated unit tests in `test_thermal_fem.cpp`.

### Sprint 4: Multicore CPU Parallel Benchmarking (Nov 2, 2026) — 20.0 hrs
- **Milestones Completed:**
  - Designed multithreaded benchmarking engine (`parallel_benchmark.cpp`) using `std::thread` and lock-free dynamic atomic work dispatching.
  - Implemented deterministic physical case generator with fixed `std::mt19937` seed to guarantee reproducible workloads.
  - Built high-resolution timing infrastructure using `std::chrono::steady_clock` with untimed warm-up passes to eliminate CPU cache cold-start effects.
  - Enforced strict node-by-node numerical agreement checking against serial baseline ($\le 10^{-8}\,^\circ\text{C}$).
  - Developed React benchmark visualizer (`PerformanceBenchmark.jsx`) plotting measured speedup and parallel efficiency against Amdahl's Law limits.
  - Added 12 automated unit tests in `test_parallel_benchmark.cpp`.

### Sprint 5: Embedded Hardware Mock Adapters & Telemetry (Nov 5, 2026) — 18.0 hrs
- **Milestones Completed:**
  - Designed simulated hardware adapter architecture (`embedded_workbench.hpp`) for tri-device hardware-in-the-loop (HIL) workflows:
    - STM32H743ZI ARM Cortex-M7 microcontroller.
    - Xilinx Artix-7 XC7A100T FPGA.
    - FTDI FT2232H high-speed USB-to-JTAG/SWD debug probe.
  - Implemented stateful discovery, connection handshaking, live telemetry streaming ($3.30\text{V}$, current draw, core temperature, link status, packet counters), and programmatic fault injection (CRC mismatch, timeout, framing errors) with link recovery.
  - Developed responsive React viewer (`EmbeddedHardwareViewer.jsx`) with live telemetry graphs and fault injection controls.
  - Added 10 automated unit tests in `test_embedded_workbench.cpp`.

### Sprint 6: Native Scalar Backpropagation Optimization Engine (Nov 19, 2026) — 16.0 hrs
- **Milestones Completed:**
  - Implemented native C++ scalar backpropagation neural engine (`scalar_backprop.cpp`) for one-sample benchmark: $z = w\cdot x + b$, $h = \tanh(z)$, $\hat{y} = v\cdot h + c$, $L = \frac{1}{2}(\hat{y}-y)^2$.
  - Rigorously derived all 4 analytical gradients using calculus chain rule ($\frac{\partial L}{\partial w}, \frac{\partial L}{\partial b}, \frac{\partial L}{\partial v}, \frac{\partial L}{\partial c}$).
  - Implemented central finite-difference gradient checking ($\epsilon = 10^{-6}$, tolerance $\le 10^{-5}$) across all 100 training iterations.
  - Enforced simultaneous parameter update step preventing sequential parameter contamination.
  - Developed interactive React component (`ScalarBackpropagationViewer.jsx`) displaying SVG loss convergence curves, parameter trajectories, and 101-state step tables.
  - Created 9 automated unit tests in `test_scalar_backprop.cpp` proving maximum error $\le 1.13\times 10^{-10}$ and $100\%$ monotonic loss reduction ($L_0 = 1.1825 \to 1.70\times 10^{-20}$).

### Sprint 7: Standalone Packaging, Verification & Launcher Automation (Nov 19, 2026) — 16.0 hrs
- **Milestones Completed:**
  - Implemented native zero-dependency static HTTP server (`serve_static.ps1`) using `.NET System.Net.HttpListener`.
  - Engineered production launcher (`launch_workbench.bat`) featuring automatic port probing, backend process management, health check polling, and browser dispatch.
  - Assembled standalone release distribution (`release/UnifiedEngineeringWorkbench_Windows_x64.zip`).
  - Executed end-to-end verification suite (`scratch/test_extracted_zip.py` and `test_complete_phase5.py`), achieving 100% pass across all 9 standalone verification checks.

### Sprint 8: Live Demonstration Walkthrough & Technical Report Documentation (Nov 20, 2026) — 16.0 hrs
- **Milestones Completed:**
  - Built automated live walkthrough capture harness using Chrome DevTools Protocol (CDP) connected to actual running application on ports 8080 and 5173.
  - Captured 11 high-resolution ($1920\times 1080$) PNG screenshots and raw backend logs without mockups or synthetic UI images.
  - Generated `SCREENSHOT_INDEX.csv` and `DEMONSTRATION_WALKTHROUGH.md`.
  - Created complete Git repository bundle (`Engineering_Workbench.bundle`).
  - Authored comprehensive Technical Report in `.docx` and `.pdf` formats, `OWNERSHIP_STATEMENT.md`, `AI_USE_LOG.md`, and `EFFORT_LOG.md`.

---

## 3. Tooling and Development Environment

- **Operating System:** Windows 10/11 x64 (Build 26100)
- **Primary Compilers:** MSYS2 MinGW-w64 GCC 16.2.0 (C++17 Standard: `-std=c++17 -Wall -Wextra -pedantic`)
- **Build System:** CMake 3.31.2, Ninja / MinGW Makefiles, CTest
- **Frontend Stack:** Node.js v24.13.1, npm 11.8.0, React 18.3.1, Three.js 0.187.0, Vite 6.2.0
- **Testing & Profiling:** CTest automated test runner, high-resolution steady clock benchmarking, Chrome DevTools Protocol
- **Version Control:** Git 2.53.0 with atomic conventional commits and Git Bundle archiving
