# Unified Engineering Workbench - System Architecture

## 1. System Overview

The **Unified Engineering Workbench** is an integrated CAD, thermal simulation, and engineering analysis platform developed for the PASS Science Works R&D Internship 2026–2027 assignment.

The application follows a strict decoupled architecture:
- **Presentation Layer (Frontend):** React (JavaScript + Vite + Three.js) handles user interaction, form inputs, dynamic dashboards, and 3D rendering.
- **Computation Layer (Backend):** Native C++17 handles all heavy mathematical workloads, numerical solvers, multi-threading/concurrency, and file parsing.
- **Communication Layer:** Local REST API over HTTP (`127.0.0.1:8080`), ensuring complete modularity and language independence.

```
+-------------------------------------------------------------+
|                Unified Engineering Workbench                |
|                                                             |
|   +--------------------------+                              |
|   |      React Frontend      |  (Runs in Browser / WebView) |
|   |  - Dashboard Navigation  |                              |
|   |  - Three.js 3D Viewer    |                              |
|   |  - Visual Charts & Forms |                              |
|   |  - Connection Status     |                              |
|   +--------------------------+                              |
|                 │                                           |
|                 ▼ HTTP REST Requests (JSON / Text)          |
|            http://127.0.0.1:8080/api/...                    |
|                 ▲                                           |
|                 │ HTTP JSON Responses                       |
|   +--------------------------+                              |
|   |     C++17 Core Engine    |  (Native Windows x64 Executable)
|   |  - Lightweight HTTP API  |                              |
|   |  - ASCII STL Parser      |                              |
|   |  - Geometric BBox Calc   |                              |
|   |  - Thermal Solvers (FDM) |                              |
|   |  - Multi-threaded Pool   |                              |
|   +--------------------------+                              |
+-------------------------------------------------------------+
```

---

## 2. Component Breakdown

### Frontend (`frontend/`)
- **Framework:** React 18 with Vite.
- **3D Visualization:** Three.js (`three` v0.187.0) with `OrbitControls`.
- **Role:** Pure presentation and user experience. It receives user inputs, dispatches files to the C++ backend via `src/services/api.js`, and visualizes the returned geometry.
- **Rule:** No geometry parsing or numerical simulation is performed in JavaScript. The frontend relies 100% on C++ validation and vertex parsing.

### Backend (`backend/`)
- **Language Standard:** C++17 (enforced via CMake `CMAKE_CXX_STANDARD 17` and GCC flags `-std=c++17`).
- **Compiler:** GCC 16.2.0 (MSYS2 UCRT64).
- **Libraries:**
  - Standard C++ Library (`<iostream>`, `<string>`, `<vector>`, `<thread>`, `<atomic>`, `<cmath>`).
  - Windows Sockets 2 (`ws2_32.lib`) for native OS-level TCP networking.
  - `backend/include/httplib.hpp`: Single-header, lightweight C++17 HTTP server implementation providing routing, CORS handling, large payload streaming, and JSON response delivery (MIT License).
  - `backend/include/stl_parser.hpp`: Strict parser and geometry validator for ASCII STL files.

---

## 3. Geometry Pipeline (Task B)

```
[ User selects .stl file ]
           │
           ▼
[ FileReader.readAsText() ] (Client side)
           │
           ▼ POST /api/geometry/stl (raw text/plain)
[ C++ Backend Engine ]
     ├── Check file size (<= 20 MB)
     ├── Check for binary STL signatures (null bytes / 80-byte header)
     ├── Tokenize and validate ASCII STL syntax
     ├── Validate normal & vertex floats (Reject NaN / Infinity)
     ├── Check triangle count (> 0)
     ├── Compute bounding box (min, max, size, center)
     └── Serialize flat vertex and normal buffers to JSON
           │
           ▼ HTTP 200 OK (JSON Geometry)
[ React Three.js Viewer ]
     ├── Create THREE.BufferGeometry()
     ├── Set Float32BufferAttribute('position', vertices, 3)
     ├── Set Float32BufferAttribute('normal', normals, 3)
     ├── Compute bounding sphere & fit camera
     └── Render shaded mesh + edge highlighting + OrbitControls
```

---

## 4. Communication Protocol & Endpoints

1. **Protocol:** HTTP 1.1 over localhost (`127.0.0.1`).
2. **Data Format:** JSON (`application/json`) responses; raw text payload for STL uploads.
3. **CORS Support:** Full CORS headers (`Access-Control-Allow-Origin: *`, `Access-Control-Allow-Methods: GET, POST, OPTIONS`) with automatic `OPTIONS` preflight handling.
4. **Vite Development Proxy:** Proxies `/api` calls directly to `http://127.0.0.1:8080`.

### Implemented Endpoints

| Endpoint | Method | Request Payload | Success Response | Error Handling |
| :--- | :--- | :--- | :--- | :--- |
| `/api/health` | `GET` | *None* | `200 OK`: JSON containing status, service, version, compiler | Standard 500 if internal server error |
| `/api/geometry/stl` | `POST` | Raw ASCII STL content (`text/plain`) | `200 OK`: JSON with model name, triangle count, bounding box, flat vertex/normal arrays | `400 Bad Request` with descriptive error (e.g. malformed syntax, NaN coordinates, binary format); `413 Payload Too Large` if > 25MB |

---

## 5. Standalone Packaging Strategy

To package the application as a standalone Windows x64 executable that launches without a console window:
- The C++ backend can be built with `-mwindows` (or `WinMain`) to suppress terminal appearance.
- The compiled React build (`frontend/dist/`) will be packaged alongside the native binary, hosted via Windows WebView2.
