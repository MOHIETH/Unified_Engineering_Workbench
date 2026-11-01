# Unified Engineering Workbench - System Architecture

## 1. System Overview

The **Unified Engineering Workbench** is an integrated CAD, thermal simulation, and engineering analysis platform developed for the PASS Science Works R&D Internship 2026–2027 assignment.

The application follows a strict decoupled architecture:
- **Presentation Layer (Frontend):** React (JavaScript + Vite) handles user interaction, form inputs, dynamic dashboards, and visualization.
- **Computation Layer (Backend):** Native C++17 handles all heavy mathematical workloads, numerical solvers, multi-threading/concurrency, and file parsing.
- **Communication Layer:** Local REST API over HTTP (`127.0.0.1:8080`), ensuring complete modularity and language independence.

```
+-------------------------------------------------------------+
|                Unified Engineering Workbench                |
|                                                             |
|   +--------------------------+                              |
|   |      React Frontend      |  (Runs in Browser / WebView) |
|   |  - Dashboard Navigation  |                              |
|   |  - Visual Charts & Forms |                              |
|   |  - Connection Status     |                              |
|   +--------------------------+                              |
|                 │                                           |
|                 ▼ HTTP REST Requests (JSON)                 |
|            http://127.0.0.1:8080/api/...                    |
|                 ▲                                           |
|                 │ HTTP JSON Responses                       |
|   +--------------------------+                              |
|   |     C++17 Core Engine    |  (Native Windows x64 Executable)
|   |  - Lightweight HTTP API  |                              |
|   |  - Thermal Solvers (FDM) |                              |
|   |  - Multi-threaded Pool   |                              |
|   |  - File Processing / I/O |                              |
|   +--------------------------+                              |
+-------------------------------------------------------------+
```

---

## 2. Component Breakdown

### Frontend (`frontend/`)
- **Framework:** React 18 with Vite.
- **Role:** Pure presentation and user experience. It receives user inputs, dispatches requests to the C++ backend via `src/services/api.js`, and visualizes returned results.
- **Rule:** No numerical simulation or physics modeling is performed in JavaScript.

### Backend (`backend/`)
- **Language Standard:** C++17 (enforced via CMake `CMAKE_CXX_STANDARD 17` and GCC flags `-std=c++17`).
- **Compiler:** GCC 16.2.0 (MSYS2 UCRT64).
- **Libraries:**
  - Standard C++ Library (`<iostream>`, `<string>`, `<vector>`, `<thread>`, `<atomic>`).
  - Windows Sockets 2 (`ws2_32.lib`) for native OS-level TCP networking.
  - `backend/include/httplib.hpp`: Single-header, lightweight C++17 HTTP server implementation providing routing, CORS handling, and JSON response delivery.
- **License of `httplib.hpp`:** MIT License.

---

## 3. Communication Protocol

1. **Protocol:** HTTP 1.1 over localhost (`127.0.0.1`).
2. **Data Format:** JSON (`application/json`).
3. **CORS Support:** The backend automatically attaches standard CORS headers (`Access-Control-Allow-Origin: *`, `Access-Control-Allow-Methods: GET, POST, OPTIONS`) and handles `OPTIONS` preflight requests so the React frontend can communicate with it from any origin or port.
4. **Vite Development Proxy:** In development mode, Vite proxies `/api` calls directly to `http://127.0.0.1:8080`, avoiding cross-origin issues during hot-reloading.

### Initial Implemented Endpoint

| Endpoint | Method | Purpose | Response Format |
| :--- | :--- | :--- | :--- |
| `/api/health` | `GET` | Health check and engine diagnostics | JSON containing `status`, `service`, `version`, `cpp_standard`, `compiler` |

---

## 4. Packaging Strategy

To meet the requirement of a standalone Windows x64 application launching without a terminal window:
- In production, the C++ executable can be built using `-mwindows` (or `WinMain`) to suppress the console window.
- The React UI build (`frontend/dist/`) will be packaged alongside the native binary, hosted via Windows WebView2 or a lightweight native desktop container.
