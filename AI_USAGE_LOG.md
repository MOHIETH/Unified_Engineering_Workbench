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
