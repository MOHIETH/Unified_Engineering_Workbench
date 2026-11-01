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
