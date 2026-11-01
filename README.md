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
│   │   └── data/               # Public test sample assets
│   └── src/
│       ├── main.jsx            # React root mount point
│       ├── App.jsx             # Top-level engineering dashboard UI
│       ├── components/
│       │   └── GeometryViewer.jsx # Three.js interactive 3D CAD/STL viewer
│       ├── styles/
│       │   └── App.css         # Modern engineering dashboard styling
│       └── services/
│           └── api.js          # HTTP API client layer
│
├── backend/                    # C++17 computational core
│   ├── CMakeLists.txt          # Backend build definition
│   ├── include/
│   │   ├── httplib.hpp         # Lightweight C++17 HTTP server (MIT License)
│   │   └── stl_parser.hpp      # ASCII STL parser and geometry validator header
│   ├── src/
│   │   ├── main.cpp            # Backend entry point and REST API routes
│   │   └── stl_parser.cpp      # Strict ASCII STL parser implementation
│   └── tests/
│       ├── CMakeLists.txt      # Test build configuration
│       ├── test_health.cpp     # Backend health endpoint unit test
│       └── test_stl_parser.cpp # Automated test suite for STL validation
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

## 4. Geometry Module & STL Viewer (Task B)

The workbench includes an interactive 3D geometry viewer in the **Geometry** section:
- **File Input:** Click **📁 Select ASCII STL File** to load any ASCII STL file up to **20 MB**.
- **Quick Sample Test:** Click **Load Sample Cube** to instantly load the bundled 12-triangle benchmark model (`data/input/sample_cube_ascii.stl`).
- **3D Viewport Controls:**
  - **Rotate:** Left-click and drag.
  - **Pan:** Right-click and drag, or Shift + Left-click and drag.
  - **Zoom:** Mouse wheel.
  - **Reset View:** Restores initial camera angle and framing.
  - **Wireframe Toggle:** Switch between smooth CAD shading and polygonal mesh edges.
- **Diagnostics Display:** Displays solid name, triangle count, and exact bounding box coordinates ($L_x \times L_y \times L_z$).

---

## 5. REST API Specification

### 1. `GET /api/health`
Health check and engine status.
- **Response:**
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
- **Maximum File Size:** 20 MB (enforced by parser and server).
- **Success Response (HTTP 200):**
  ```json
  {
    "status": "ok",
    "format": "ASCII STL",
    "name": "sample_cube",
    "triangle_count": 12,
    "bounding_box": {
      "min": [-5.0, -5.0, -5.0],
      "max": [5.0, 5.0, 5.0],
      "size": [10.0, 10.0, 10.0],
      "center": [0.0, 0.0, 0.0]
    },
    "vertices": [-5.0, -5.0, 5.0, ...],
    "normals": [0.0, 0.0, 1.0, ...]
  }
  ```
- **Error Response (HTTP 400 / 413):**
  ```json
  {
    "status": "error",
    "error": "Binary STL format detected. Only ASCII STL files are supported."
  }
  ```

---

## 6. Current Limitations
1. **ASCII Format Only:** Binary STL files are deliberately rejected with clear error messages.
2. **Physical Units:** STL files do not encode physical units; dimensions are unitless until configured in downstream simulation settings.
3. **Single Solid:** Multi-solid ASCII files are currently parsed as a unified geometric mesh under the primary solid identifier.
