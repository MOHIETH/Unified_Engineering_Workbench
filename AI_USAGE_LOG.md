# AI Usage Log - Unified Engineering Workbench

This log documents all interactions with AI development assistants (Antigravity / Gemini) during the project, ensuring full transparency, academic integrity, and auditability.

---

## Log Entry 1: Project Inspection and Architecture Proposal
- **Date / Time:** 2026-11-01 20:07:00 IST
- **AI Tool:** Antigravity (Google DeepMind)
- **User Prompt:** Inspect project folder, report emptiness, and propose a modular project structure for the assignment.
- **AI Action:** 
  - Ran directory inspection command in PowerShell (`Get-ChildItem -Force`).
  - Confirmed project directory was completely empty.
  - Formulated a modular folder structure separating React UI, C++ backend, CMake, tests, docs, and datasets.
  - Proposed local HTTP/REST communication architecture.
- **Verification:** User reviewed and approved proposed architecture with minor adjustments.

---

## Log Entry 2: Initial Foundation Implementation
- **Date / Time:** 2026-11-01 20:20:00 IST
- **AI Tool:** Antigravity (Google DeepMind)
- **User Prompt:** Initialize Git, scaffold Vite React frontend, build minimal C++17 backend with health check endpoint, configure CMake, implement UI dashboard, and document build instructions.
- **AI Action:**
  - Initialized Git repository on branch `main`.
  - Created `.gitignore` ignoring build artifacts, executables, and `node_modules`.
  - Created root `CMakeLists.txt` enforcing C++17 and `-Wall -Wextra -pedantic`.
  - Created `backend/CMakeLists.txt` and `backend/tests/CMakeLists.txt`.
  - Implemented single-header C++17 HTTP library `backend/include/httplib.hpp` (MIT License) with Winsock2 networking, CORS support, and routing.
  - Implemented `backend/src/main.cpp` with `GET /api/health` endpoint returning JSON status and compiler info.
  - Implemented automated backend test suite `backend/tests/test_health.cpp`.
  - Compiled and ran `test_health.cpp` using GCC 16.2.0; verified 100% test pass.
  - Compiled `main.cpp` to verify C++ backend builds cleanly.
  - Implemented React frontend with Vite, `App.jsx` dashboard (Geometry, Thermal, Performance, Hardware, Neural Network navigation), connection status indicator, and API service layer (`frontend/src/services/api.js`).
  - Created documentation (`docs/architecture.md`, `docs/user_guide.md`, `GIT_EVIDENCE.md`, `README.md`).
- **Human Verification:**
  - Verified compilation of C++ backend and tests against GCC 16.2.0 on Windows UCRT64.
  - Verified no fake simulation results were created.

---

## Log Entry 3: Foundation Verification & Build Tooling Validation
- **Date / Time:** 2026-11-01 20:41:00 IST
- **AI Tool:** Antigravity (Google DeepMind)
- **User Prompt:** Verify CMake configuration with MinGW Makefiles, compile backend and tests, run CTest, verify HTTP server loopback binding and JSON response, and review dependency provenance of `httplib.hpp`.
- **AI Action:**
  - Inspected existing `CMakeLists.txt` files and identified that `enable_testing()` was missing at the root level, which prevented `ctest --test-dir build` from locating tests from the root directory. Added `enable_testing()` to root `CMakeLists.txt`.
  - Configured project using `cmake -S . -B build -G "MinGW Makefiles"`.
  - Built backend targets using `cmake --build build` (100% success).
  - Executed tests using `ctest --test-dir build --output-on-failure` (100% pass: `HealthCheckTest`).
  - Tested running the compiled `workbench_backend.exe` on port 8080 and verified HTTP response format and valid JSON via `curl` and `Invoke-RestMethod`.
  - Verified network socket binds strictly to `127.0.0.1:8080`.
  - Inspected `backend/include/httplib.hpp` and confirmed its true provenance: a custom in-house C++17 single-header HTTP server implementing an httplib-like interface using native Winsock2, not the upstream `yhirose/cpp-httplib`.
- **Verification:**
  - CTest passed 1/1 tests (100%).
  - JSON payload verified with all required fields.

---

## Log Entry 4: Frontend Build & Integration Verification
- **Date / Time:** 2026-11-01 21:07:00 IST
- **AI Tool:** Antigravity (Google DeepMind)
- **User Prompt:** Inspect `frontend/package.json`, check `frontend/node_modules`, install dependencies with `npm install`, execute `npm run build`, fix any build errors, start the Vite dev server, test the UI, and report findings.
- **AI Action:**
  - Inspected `frontend/package.json` and verified dependency definitions (`react`, `react-dom`, `@vitejs/plugin-react`, `vite`).
  - Confirmed `frontend/node_modules` was initially absent.
  - Executed `npm install` in `frontend/` directory (added 66 packages, 0 vulnerabilities).
  - Executed production build via `npm run build` (built 28 modules into `dist/` in 775ms with zero errors).
  - Started Vite development server on port 5173.
  - Started C++ backend concurrently and probed the live Vite proxy endpoint `http://localhost:5173/api/health`.
  - Verified Vite proxy successfully routed requests to the native C++ backend and returned valid JSON.
  - Committed `package-lock.json` (`200ce1d`).
- **Verification:**
  - `npm run build` completed with code 0.
  - End-to-end HTTP request through Vite dev server verified.

---

## Log Entry 5: Task B ASCII STL Geometry Viewer Implementation
- **Date / Time:** 2026-11-01 21:20:00 IST
- **AI Tool:** Antigravity (Google DeepMind)
- **User Prompt:** Implement Task B ASCII STL geometry viewer: C++17 ASCII STL parser with validation, rejection of binary/empty/malformed/NaN files, HTTP API endpoint `POST /api/geometry/stl`, React Three.js interactive 3D viewer, sample model with unit documentation, comprehensive C++ tests, and integration verification.
- **AI Action:**
  - Installed `three` package (`three@^0.187.0`) in `frontend/package.json`.
  - Created `backend/include/stl_parser.hpp` and `backend/src/stl_parser.cpp` implementing strict ASCII STL token parsing, binary STL detection, NaN/infinity checks, facet vertex validation, bounding box calculation, and JSON serialization.
  - Enhanced `backend/include/httplib.hpp` with streaming body reception up to 25 MB based on `Content-Length` and chunked socket response transmission.
  - Registered `POST /api/geometry/stl` in `backend/src/main.cpp` with error handling and JSON responses.
  - Created automated test suite `backend/tests/test_stl_parser.cpp` covering:
    1. Valid single triangle
    2. Valid multi-triangle mesh
    3. Empty input
    4. Malformed STL syntax
    5. Incomplete triangle
    6. NaN and infinity coordinate rejection
    7. File containing zero triangles
    8. Unsupported binary STL rejection
  - Registered `StlParserTest` in `backend/tests/CMakeLists.txt`.
  - Created `data/input/sample_cube_ascii.stl` (12-triangle synthetic cube) and documented units in `data/input/README.md`.
  - Created `frontend/src/components/GeometryViewer.jsx` using Three.js with OrbitControls (rotate, pan, zoom, fit to model, reset view, wireframe toggle, and metadata display).
  - Updated `frontend/src/App.jsx` to render the 3D geometry viewer inside the Geometry module tab.
  - Updated API client `frontend/src/services/api.js` with `uploadStlGeometry()`.
  - Ran `cmake --build build`, `ctest` (100% pass across 2 test suites), and `npm run build` (success).
  - Executed automated integration tests probing `/api/health` and `/api/geometry/stl` via loopback.
- **Verification:**
  - CTest passed 2/2 tests (100%: `HealthCheckTest`, `StlParserTest`).
  - Frontend production build succeeded in 2.35s with zero errors.
  - Automated integration tests confirmed that C++ backend receives STL, parses geometry, and returns valid JSON.
  - Note on visual rendering: Automated headless test verified that Three.js bundles cleanly and the data pipeline functions end-to-end; interactive visual inspection requires launching the app in a web browser.

---

## Log Entry 6: UI Redesign – Light Theme with Blue-Lavender Palette
- **Date / Time:** 2026-11-01 22:00:00 IST
- **AI Tool:** Antigravity (Google DeepMind)
- **User Prompt:** Redesign the UI to a light theme with a blue-to-lavender palette; preserve all existing functionality.
- **AI Actions:**
  - Read existing `App.css`, `App.jsx`, and `GeometryViewer.jsx` before making any changes.
  - Rewrote `frontend/src/styles/App.css` — replaced dark slate variables (`#0f172a`, `#1e293b`, `#334155`) with a light palette (`#F7F9FC` app background, `#FFFFFF` surfaces, `#528BFF` primary blue, `#EAF2FF` light blue, `#EEE9FF` lavender, `#202B45` primary text, `#718096` secondary text, `#E5EAF2` borders, `#16A36A` success, `#DC5050` error). Added `.btn-secondary`, `.sidebar-brand`, `.nav-section-label`, `.nav-item-icon`, `.btn-diag-toggle`, `.header-module-info`, `.header-module-name`, `.header-module-desc`, `.header-meta`, `.app-version` classes. Added responsive narrow-sidebar rule for viewports below 720 px.
  - Rewrote `frontend/src/App.jsx` — replaced sidebar title with branded two-line "Unified Engineering / Workbench" block; added Unicode module icons (⬡ 🌡 ⚡ 🖥 ◎); updated header to show active module name + description + version badge + status pill; replaced dark diagnostic toggle button with a lightweight `btn-diag-toggle` link; preserved all health-check logic and collapsible diagnostics grid.
  - Updated `frontend/src/components/GeometryViewer.jsx` — changed Three.js scene background from `0x0f172a` to `0xF7F9FC`; updated grid helper colors to `0xC8D4E8` / `0xE5EAF2`; increased ambient light to 0.8, directional lights adjusted for light scene; changed model material color to `0x528BFF`; changed edge line color to `0x202B45`; updated all inline dark-background viewport container, controls overlay, empty-state placeholder, and success alert styles to light palette equivalents. Toolbar secondary buttons changed to `btn-secondary` class.
  - Ran `npm run build` — exited code 0, 32 modules transformed, 3.03 s, zero errors.
- **Verification:**
  - Frontend production build succeeded (exit code 0, 32 modules, no errors).
  - Git commit `4beae87`: `feat(ui): redesign to light theme with blue-lavender palette`.
  - Note: Browser visual inspection was NOT performed automatically. To verify the visual redesign, start the backend (`.\build\backend\workbench_backend.exe`) and the frontend dev server (`cd frontend; npm run dev`) and open `http://localhost:5173` in a browser.

---

## Log Entry 7: Task B Part 2 – 3D Temperature Point-Cloud CSV Viewer
- **Date / Time:** 2026-11-01 22:35:00 IST
- **AI Tool:** Antigravity (Google DeepMind)
- **User Prompt:** Implement Task B Part 2: 3D Temperature CSV Viewer using C++17 backend parsing, validation, and React Three.js point-cloud visualization.
- **AI Actions:**
  - Implemented modular C++17 CSV parser in `backend/include/csv_parser.hpp` and `backend/src/csv_parser.cpp`:
    - Strict validation of required header: `node_id,x_m,y_m,z_m,temperature_C`.
    - Exact column order and name checking.
    - Rejection of duplicate `node_id`, negative/zero IDs, non-finite values (`NaN`, `inf`, `-inf`), and missing/extra row fields.
    - Enforcement of limits: 10 MB maximum upload size, 50,000 maximum node count.
    - Math computation of spatial bounds ($X, Y, Z$) and temperature range ($T_{\text{min}}, T_{\text{max}}$).
    - Safe handling of constant-temperature datasets (prevent division by zero).
  - Registered `POST /api/geometry/temperature-csv` endpoint in `backend/src/main.cpp`.
  - Added unit test suite `backend/tests/test_csv_parser.cpp` covering 15 test cases (valid multiple nodes, valid single node, empty input, header-only, wrong header, wrong column order, missing header columns, missing row fields, extra row fields, invalid node IDs, duplicate IDs, invalid text, NaN/inf, excessive file size, and coordinate/temperature bounds). Registered with CMake and CTest.
  - Created synthetic deterministic benchmark dataset `data/input/sample_temperature.csv` with 125 nodes ($5 \times 5 \times 5$ lattice spanning $[0, 1]^3\text{ m}$) modeling heat conduction from a $100^\circ\text{C}$ core to $20^\circ\text{C}$ exterior, copied to `frontend/public/data/sample_temperature.csv`. Documented provenance and units in `data/input/README.md`.
  - Created modular React component `frontend/src/components/TemperatureViewer.jsx`:
    - Three.js point-cloud rendering with circular particle texture.
    - 5-stop cool-to-hot colormap matching calibrated horizontal legend in $^\circ\text{C}$.
    - Raycasting-based click-to-inspect feature with spatial wireframe marker and node telemetry card.
    - Point size adjustment slider (6 px to 24 px).
    - OrbitControls with fit-to-dataset camera framing and view reset.
    - Resource cleanup on unmount (geometries, materials, textures, renderer DOM).
  - Updated `frontend/src/services/api.js` with `uploadTemperatureCsv()`.
  - Integrated into `frontend/src/App.jsx` with sub-tab toggle under Geometry and direct access under Thermal Analysis.
  - Updated `README.md` with complete documentation of the feature, endpoints, limits, and usage.
- **Verification:**
  - CMake configure and build: 100% success (`workbench_backend.exe`, `test_csv_parser.exe`).
  - CTest test run: 3/3 passed (100% pass rate: `HealthCheckTest`, `StlParserTest`, `CsvParserTest`).
  - Frontend production build (`npm run build`): Exit code 0, 33 modules transformed, 0 errors.
  - Live backend verification: Tested `GET /api/health`, `POST /api/geometry/stl`, and `POST /api/geometry/temperature-csv` with valid and invalid payloads. Confirmed HTTP 200 responses with valid JSON and HTTP 400 for malformed input.
  - Note on browser visual inspection: Automated integration tests confirmed backend parsing, API responses, and frontend bundle generation; interactive browser testing was not performed automatically.

---

## Log Entry 8: Task C – 1D Steady-State Thermal Finite Element Solver
- **Date / Time:** 2026-11-01 23:20:00 IST
- **AI Tool:** Antigravity (Google DeepMind)
- **User Prompt:** Implement Task C: 1D Steady-State Thermal Finite Element Solver with exact analytical validation, quadratic convergence verification, C++ endpoint, and interactive React dashboard.
- **AI Actions:**
  - Implemented modular 1D steady-state thermal FE solver in `backend/include/thermal_fem.hpp` and `backend/src/thermal_fem.cpp`:
    - Governing equation: `-d/dx (k A dT/dx) = q A`.
    - Physical parameters: $L = 1.0\text{ m}, A = 1.0\times 10^{-4}\text{ m}^2, k = 10.0\text{ W/(m K)}, q = 10000.0\text{ W/m}^3, T(0) = 100.0^\circ\text{C}, T(L) = 20.0^\circ\text{C}$.
    - Two-node linear elements with element stiffness $K^e = \frac{kA}{h}\begin{bmatrix}1 & -1 \\ -1 & 1\end{bmatrix}$ and element heat load $F^e = \frac{qAh}{2}\begin{bmatrix}1 \\ 1\end{bmatrix}$.
    - Global system assembly with symmetric Dirichlet boundary condition enforcement.
    - Linear system solver using Gaussian elimination with partial pivoting (zero external libraries).
    - Linear FE interpolation at element midpoints: $T_{\text{fem}}(x_{\text{mid}}) = 0.5(T_e + T_{e+1})$.
    - Exact analytical evaluation: $T(x) = 100 - 80(x/L) + [q/(2k)] x (L - x)$.
    - Maximum absolute error computation at midpoints.
    - Grid convergence study over 10, 20, 40, 80 elements with empirical rate estimation $\ln(E_{k-1}/E_k) / \ln(h_{k-1}/h_k) \approx 2.00$ ($O(h^2)$).
    - Validation of parameters (positive length, area, conductivity, non-negative generation, finite numbers).
    - Safe JSON parser and response serializer for configuration options.
  - Registered `POST /api/thermal/solve` in `backend/src/main.cpp`.
  - Added test suite `backend/tests/test_thermal_fem.cpp` covering 13 test categories (default solve, left BC, right BC, uniform nodal span, midpoint interpolation, analytical formula, non-negative error, quadratic convergence, invalid length, invalid area/conductivity/generation, invalid element counts, singular matrix safety, and JSON parsing/serialization). Registered with CMake and CTest.
  - Implemented React component `frontend/src/components/ThermalAnalysis.jsx` with input parameter controls, interactive SVG Temperature vs. Position profile chart with hover tooltips, SVG convergence plot, verification table, CSV export, and theoretical model documentation.
  - Updated `frontend/src/services/api.js` with `solveThermalFem()`.
  - Updated `frontend/src/App.jsx` to render `ThermalAnalysis` under the Thermal Analysis section while preserving both Geometry viewers.
  - Updated `README.md` with complete mathematical theory, API specification, and convergence table.
- **Verification:**
  - CMake configure and build: 100% success (`workbench_backend.exe`, `test_thermal_fem.exe`).
  - CTest test run: 4/4 suites passed (100% pass rate: `HealthCheckTest`, `StlParserTest`, `CsvParserTest`, `ThermalFemTest`).
  - Frontend production build (`npm run build`): Exit code 0, 34 modules transformed, 0 errors.
  - Live backend verification: Tested `GET /api/health`, `POST /api/geometry/stl`, `POST /api/geometry/temperature-csv`, and `POST /api/thermal/solve` with default parameters, custom parameters, and malformed inputs. Confirmed quadratic error convergence ($1.25^\circ\text{C} \to 0.3125^\circ\text{C} \to 0.078125^\circ\text{C} \to 0.01953125^\circ\text{C}$, ratio 4.00, order 2.00).
  - Note on browser visual inspection: Automated integration tests confirmed backend parsing, numerical solver, API responses, and frontend bundle generation; interactive browser testing was not performed automatically.
