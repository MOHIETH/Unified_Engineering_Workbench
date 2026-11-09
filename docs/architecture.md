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
| `/api/csv/temperature` | `POST` | Raw CSV text content (`text/plain`) | `200 OK`: JSON with 3D coordinate arrays, temperature distributions, min/max/mean | `400 Bad Request` if invalid format or non-finite values |
| `/api/thermal/solve` | `POST` | JSON with thermal parameters (`k, q, t_left, t_right, elements`) | `200 OK`: JSON with 1D nodal solution and convergence rate table | `400 Bad Request` if invalid or non-physical parameters |
| `/api/performance/benchmark` | `POST` | JSON with thread count and problem size | `200 OK`: JSON with speedup, efficiency, and CPU scaling verification | `400 Bad Request` if invalid parameters |
| `/api/hardware/info` | `GET` | *None* | `200 OK`: JSON with CPU vendor, brand, cache hierarchy, SIMD features | Standard 500 if internal detection error |
| `/api/hardware/benchmark` | `POST` | JSON with buffer size in MB | `200 OK`: JSON with stride-by-stride bandwidth and latency | `400 Bad Request` if buffer size invalid |
| `/api/neural/status` | `GET` | *None* | `200 OK`: JSON with model readiness, architecture, supported ranges, last metrics | Standard 500 if error |
| `/api/neural/train` | `POST` | Optional JSON (`epochs, batch_size, learning_rate, train_count, val_count, seed`) | `200 OK`: JSON with loss history, training time, and unseen validation metrics | `400 Bad Request` if parameters invalid; `500` if training fails |
| `/api/neural/predict` | `POST` | JSON (`conductivity, heat_generation, t_left, t_right`) | `200 OK`: JSON with 41 nodal temperatures, FEM comparison, error, and latency | `400 Bad Request` if untrained or parameters missing/invalid |

### 4.1 Neural Network Physics Surrogate API (Task F)

The neural network physics surrogate is a standard C++17 Multilayer Perceptron (MLP) trained on 1D thermal finite element solutions to provide real-time inference ($~22\ \mu\text{s}$) with high physical fidelity.

#### 1. GET `/api/neural/status`
Returns the operational state, architecture, supported parameter envelopes, and the most recent training metrics.
```json
{
  "status": "ok",
  "is_trained": true,
  "is_training": false,
  "status_description": "Trained Neural Surrogate Model calibrated against FEM thermal solutions.",
  "architecture": {
    "input_dim": 4,
    "hidden_dims": [32, 32],
    "output_dim": 41,
    "hidden_activation": "ReLU",
    "output_activation": "Linear"
  },
  "supported_ranges": {
    "conductivity": {"min": 5.0, "max": 50.0, "unit": "W/(m K)"},
    "heat_generation": {"min": 0.0, "max": 25000.0, "unit": "W/m^3"},
    "t_left": {"min": 20.0, "max": 150.0, "unit": "°C"},
    "t_right": {"min": 10.0, "max": 80.0, "unit": "°C"}
  },
  "has_metrics": true,
  "last_metrics": {
    "mae_c": 6.869,
    "rmse_c": 9.810,
    "max_error_c": 50.152,
    "mean_relative_error_pct": 5.73,
    "r_squared": 0.9789,
    "avg_latency_us": 22.2
  }
}
```

#### 2. POST `/api/neural/train`
Triggers physics dataset generation using the 1D Thermal FEM solver and trains the network with Adam optimization.
- **Request Body (Optional, defaults apply if `{}`):**
```json
{
  "epochs": 250,
  "batch_size": 16,
  "learning_rate": 0.005,
  "train_count": 160,
  "val_count": 40,
  "seed": 42
}
```
- **Response (`200 OK`):** Returns training convergence history and unseen validation accuracy metrics.

#### 3. POST `/api/neural/predict`
Executes real-time forward prediction on user-specified physical parameters and returns 41 predicted nodal temperatures alongside a side-by-side FEM comparison.
- **Request Body:**
```json
{
  "conductivity": 10.0,
  "heat_generation": 10000.0,
  "t_left": 100.0,
  "t_right": 20.0
}
```
- **Response (`200 OK`):**
```json
{
  "status": "ok",
  "parameters": {
    "conductivity": 10.0,
    "heat_generation": 10000.0,
    "t_left": 100.0,
    "t_right": 20.0
  },
  "prediction": {
    "node_count": 41,
    "x_coordinates_m": [0.0, 0.025, "..."],
    "neural_temperatures": [100.0, "..."],
    "fem_temperatures": [100.0, "..."],
    "absolute_errors_c": [0.0, "..."],
    "max_error_c": 3.42,
    "mean_error_c": 1.25,
    "neural_latency_us": 22.23,
    "fem_latency_us": 405.13,
    "speedup_ratio": 18.22
  }
}
```
If called before training, it returns `400 Bad Request` with:
```json
{
  "status": "error",
  "error": "Neural surrogate model has not been trained yet. Please call POST /api/neural/train first."
}
```

---

## 5. Standalone Packaging Strategy

To package the application as a standalone Windows x64 executable that launches without a console window:
- The C++ backend can be built with `-mwindows` (or `WinMain`) to suppress terminal appearance.
- The compiled React build (`frontend/dist/`) will be packaged alongside the native binary, hosted via Windows WebView2.
