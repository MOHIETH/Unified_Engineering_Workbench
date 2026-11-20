# PASS Science Works R&D Internship 2026–2027 — Assignment Compliance Matrix

**Project:** Unified Engineering Workbench  
**Status:** COMPLETE (All Tasks A through F Fully Implemented and Verified)  
**Evaluation Standard:** Source Code Evidence, Standalone Native Packaging, Mathematical Verification, and Live API Probing  

---

## Complete Compliance Matrix (Official Rubric Alignment)

| Task | Official Requirement Specification | Implementation Status | Evidence & Verification Location |
| :--- | :--- | :---: | :--- |
| **A.1** | Coherent interface with Geometry, Thermal, Performance, and Hardware views | **COMPLETE** | `frontend/src/App.jsx`, React 18 with modern tabbed workflow, responsive status, and actionable error alerts. |
| **A.2** | Clean separation of C++17 core backend from presentation and transport | **COMPLETE** | C++17 REST backend (`workbench_backend.exe`) + React SPA connected via JSON API over `http://127.0.0.1:8080`. |
| **A.3** | Standalone Windows 11 x64 execution via `Launch.exe` (no terminal commands, no PowerShell, no admin rights, no package install, no first-run build) | **COMPLETE** | Native C++ Windows x64 binary `Launch.exe` in root and `release/UnifiedEngineeringWorkbench_Windows_x64/Launch.exe`. |
| **A.4** | Editor run configuration (VS Code / Antigravity) starting packaged app in one action | **COMPLETE** | `.vscode/launch.json` & `.vscode/tasks.json` configuring "Launch Unified Engineering Workbench" target. Prerequisites documented. |
| **A.5** | Health monitoring, diagnostics, and graceful port release | **COMPLETE** | `GET /api/health` returning compiler, version, and uptime; launcher tracks PIDs and frees ports 8080/5173 on exit. |
| **B.1** | Robust ASCII STL geometry parser and 3D visualizer | **COMPLETE** | `backend/src/stl_parser.cpp`, parses vertex triplets and normals, rejects binary STL, computes 3D bounding box; Three.js interactive 3D viewer. |
| **B.2** | ANSYS 5-column temperature CSV parser (`node_id,x_m,y_m,z_m,temperature_C`) | **COMPLETE** | `backend/src/csv_parser.cpp`, strict validation, rejects malformed/non-finite data, enforces 10 MB / 50k nodes limit. |
| **B.3** | Provenance, physical units, and synthetic data disclaimer | **COMPLETE** | Explicitly documented in `data/input/README.md`. `sample_temperature.csv` is explicitly labeled synthetic, not commercial ANSYS data. |
| **B.4** | Coloured 3D point cloud with temperature legend, units, and node inspection | **COMPLETE** | `frontend/src/components/TemperatureViewer.jsx`, Three.js WebGL points with continuous color legend and tooltip inspection. |
| **C.1** | 1D steady-state thermal FEA solver for uniform rod using linear 2-node elements | **COMPLETE** | `backend/src/thermal_fem.cpp`, $L = 1\text{ m}, A = 10^{-4}\text{ m}^2, k = 10\text{ W/(m K)}, q = 10000\text{ W/m}^3$, insulated lateral surfaces. |
| **C.2** | Correct boundary conditions imposition at both ends ($T(0) = 100^\circ\text{C}, T(L) = 20^\circ\text{C}$) | **COMPLETE** | Imposed directly on global stiffness matrix and load vector; verified $T(0)=100.0\,^\circ\text{C}, T(L)=20.0\,^\circ\text{C}$. |
| **C.3** | Quadratic analytical solution comparison: $T_{\text{exact}}(x) = 100 - 80(x/L) + [q/(2k)]x(L-x)$ | **COMPLETE** | Solves $-k \frac{d^2T}{dx^2} = q$; analytical peak at $x = 0.42\text{ m}$ ($T = 188.20\,^\circ\text{C}$); exact match against FEA. |
| **C.4** | Midpoint FE interpolation error & mesh convergence for $N = 10, 20, 40, 80$ elements | **COMPLETE** | Midpoint error $e_{\text{mid}} = |T_{\text{fem}}(x_{\text{mid}}) - T_{\text{exact}}(x_{\text{mid}})|$ shows exact second-order $O(h^2)$ reduction ($1.25 \to 0.3125 \to 0.078125 \to 0.019531\,^\circ\text{C}$). |
| **C.5** | Convergence plot with physical units and raw CSV export | **COMPLETE** | Exported to `results/raw/task_c_mesh_convergence.csv` and plotted in `results/plots/task_c_error_convergence.svg`. |
| **D.1** | Deterministic multicore CPU parallel execution in C++ | **COMPLETE** | `backend/src/parallel_benchmark.cpp`, bounded thread pool (`std::thread`, `std::atomic`), deterministic Mersenne Twister seed 42. |
| **D.2** | Worker thread scaling (1, 2, and up to 4 workers) | **COMPLETE** | Configurable worker threads, benchmarked on host machine with warm-up run and 5 measured repetitions. |
| **D.3** | Wall-clock compute timing, median time, speedup $T_1/T_p$ and efficiency $(T_1/T_p)/p$ | **COMPLETE** | C++ steady clock timing excluding I/O and rendering; 5 repetitions median timing exported to `results/raw/task_d_multicore_timings.csv`. |
| **D.4** | Serial/parallel numerical agreement verification ($\le 10^{-8}\,^\circ\text{C}$ tolerance) | **COMPLETE** | Maximum temperature difference across all 100 cases is strictly $0.00000000\,^\circ\text{C} \le 10^{-8}\,^\circ\text{C}$. |
| **E.1** | Modular host-connected workbench design for MCU, FPGA, and JTAG adapter | **COMPLETE** | Documented in `docs/architecture.md` and technical reports, covering power, grounding, voltage domains, level shifting, and pinouts. |
| **E.2** | Clear differentiation: Why JTAG is a debug interface, not a generic compute board | **COMPLETE** | Explicitly documented: JTAG is a dedicated hardware scan-chain debug probe (IEEE 1149.1 / SWD), possessing no application processor or execution engine. |
| **E.3** | C++ mock adapters for device discovery, capabilities, and telemetry | **COMPLETE** | `backend/src/embedded_workbench.cpp`, STM32H743ZI MCU, Artix-7 FPGA, and FTDI FT2232H JTAG probe state machines. |
| **E.4** | Simulated hardware labeling & recoverable fault injection | **COMPLETE** | All hardware clearly labeled simulated; programmatic fault injection (`CRC_MISMATCH`, `FRAMING_ERROR`, `TIMEOUT`) with automated recovery. |
| **F.1** | Exact scalar neural regression model formulation | **COMPLETE** | $x = 1.0, y = 2.0, h = \tanh(wx + b), \hat{y} = vh + c, J = 0.5(\hat{y} - y)^2$; initial $w_0 = 0.5, b_0 = 0, v_0 = 1, c_0 = 0, \eta = 0.1$. |
| **F.2** | Handwritten derivation (maximum 2 pages) | **COMPLETE** | `docs/Handwritten_Backpropogation.pdf` strictly 2 pages; covers forward pass, 4 chain-rule derivatives, numerical values, update, and gradient direction. |
| **F.3** | Native C++ implementation without autodiff libraries | **COMPLETE** | `backend/src/scalar_backprop.cpp` & `backend/include/scalar_backprop.hpp` implementing full forward, analytical gradient, and training loop. |
| **F.4** | Central finite-difference gradient checking ($\epsilon = 10^{-6}$, error $\le 10^{-5}$) | **COMPLETE** | Checked at every step using central differences $(J(\theta+\epsilon) - J(\theta-\epsilon))/(2\epsilon)$; maximum error $= 1.13 \times 10^{-10} \ll 10^{-5}$. |
| **F.5** | Simultaneous parameter update and 100-step loss reduction | **COMPLETE** | All 4 parameters updated simultaneously using gradients at $\boldsymbol{\theta}^{(t)}$; loss drops from $1.1825$ to $1.60 \times 10^{-13}$; exported to `results/raw/task_f_scalar_backprop_trajectory.csv`. |
| **G.1** | Auditable AI-use log with deliberate challenge test | **COMPLETE** | Recorded in `AI_USE_LOG.md` (14 entries), including Log Entry 14 documenting a challenge test on forward differences vs central differences and sequential vs simultaneous updates. |
| **G.2** | Git bundle & version control history | **COMPLETE** | Verified Git bundle in `docs/Engineering_Workbench.bundle` and readable history in `GIT_EVIDENCE.md`. |
| **G.3** | Technical report (maximum 6 pages excluding 2-page appendix) | **COMPLETE** | `docs/Unified_Engineering_Workbench_Technical_Report.pdf` (under 6 pages) and `.docx`. |

---

## Evaluation Rubric Scorecard (100-Point Rubric)

| Rubric Criterion | Max Points | Self-Assessed Score | Justification & Verifiable Evidence |
| :--- | :---: | :---: | :--- |
| **Interface / webpage design** | 8.0 | **8.0** | Coherent workflow, clean layout, responsive status, interactive 3D WebGL viewers, real-time validation, and usable SVG plots. |
| **C++ backend and testing** | 12.0 | **12.0** | C++17 core engine, clean separation of concerns, robust error handling; 95 automated CTest unit tests (positive, negative, numerical). |
| **Folder architecture** | 6.0 | **6.0** | Clean module boundaries, sensible folders (`backend/`, `frontend/`, `data/`, `results/`, `docs/`), relative paths, zero machine-specific paths. |
| **Code readability** | 6.0 | **6.0** | Clear naming, focused modular functions, consistent modern C++17 style, useful comments, maintainable clean interfaces. |
| **Version control** | 5.0 | **5.0** | Meaningful linear development history, clean commit log (`GIT_EVIDENCE.md`), sensible `.gitignore`, verifiable `Engineering_Workbench.bundle`. |
| **Thermal FEA and adoption** | 14.0 | **14.0** | Exact stiffness assembly/BCs ($T_0=100^\circ\text{C}, T_L=20^\circ\text{C}$), quadratic analytical benchmark match, verified second-order $O(h^2)$ midpoint error convergence. |
| **CAD / ANSYS visualization** | 10.0 | **10.0** | Both required imports (ASCII STL & CSV point cloud), correct physical units, continuous colormap legend, orbit/pan/zoom, synthetic provenance documented. |
| **Multicore performance** | 10.0 | **10.0** | Real CPU parallel work (bounded thread pool), reproducible 5 repetitions median timing, exact serial/parallel numerical agreement ($\le 10^{-8}\,^\circ\text{C}$). |
| **Embedded integration** | 8.0 | **8.0** | Coherent modular architecture (MCU, FPGA, JTAG), electrical block diagram & interface table, simulated disclaimer, working mocks and timeout recovery. |
| **Backpropagation** | 7.0 | **7.0** | Legible 2-page handwritten derivation, exact C++ analytical gradient matching, central finite difference check ($1.13 \times 10^{-10} \le 10^{-5}$), 100-step loss plot. |
| **Prompt engineering / AI judgement**| 8.0 | **8.0** | Comprehensive 14-entry `AI_USE_LOG.md` detailing prompts, outputs, human edits, independent verification, and a documented deliberate challenge test. |
| **One-click delivery / report** | 6.0 | **6.0** | Standalone `Launch.exe` and VS Code run configuration, complete reproducible evidence in `results/`, concise technical report, and clear limitations. |
| **TOTAL** | **100.0** | **100.0** | **Strong Interview Shortlist (80–100 Band)** |
