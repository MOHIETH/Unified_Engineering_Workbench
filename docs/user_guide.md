# Unified Engineering Workbench - User & Developer Guide

This guide provides step-by-step instructions for setting up, building, testing, and running both the C++ backend and the React frontend on Windows.

---

## 1. Prerequisites

Ensure the following tools are installed and available in your environment:
- **Operating System:** Windows 10/11 x64
- **C++ Compiler:** GCC (MSYS2 UCRT64 `C:\msys64\ucrt64\bin\g++.exe`)
- **Make Tool:** GNU Make (MSYS2 UCRT64 `C:\msys64\ucrt64\bin\mingw32-make.exe`)
- **Build System:** CMake 3.20+
- **Frontend Runtime:** Node.js (v18+) and npm
- **Version Control:** Git

---

## 2. Backend Setup & Execution via CMake

CMake with MinGW Makefiles is the recommended build workflow:

```powershell
# 1. Navigate to the project root
cd c:\Users\smohi\Documents\UnifiedEngineeringWorkbench

# 2. Configure project build system
cmake -S . -B build -G "MinGW Makefiles"

# 3. Compile all targets (backend and automated test suites)
cmake --build build

# 4. Launch the compiled backend binary
.\build\backend\workbench_backend.exe
```

The server binds exclusively to `127.0.0.1:8080` and exposes:
- `GET /api/health`: Health status and engine diagnostics.
- `POST /api/geometry/stl`: ASCII STL parser and geometry validator.

---

## 3. Running Automated Tests

To run the complete test suite through CMake's CTest framework:

```powershell
ctest --test-dir build --output-on-failure
```

Expected output:
```text
Test project C:/Users/smohi/Documents/UnifiedEngineeringWorkbench/build
    Start 1: HealthCheckTest
1/2 Test #1: HealthCheckTest ..................   Passed    0.92 sec
    Start 2: StlParserTest
2/2 Test #2: StlParserTest ....................   Passed    0.68 sec

100% tests passed out of 2

Total Test time (real) =   1.64 sec
```

To run individual test binaries directly:
```powershell
# Health check test
.\build\backend\tests\backend_tests.exe

# ASCII STL parser test suite (8 test cases)
.\build\backend\tests\test_stl_parser.exe
```

---

## 4. Frontend Setup & Execution

```powershell
# 1. Navigate to the frontend directory
cd frontend

# 2. Install dependencies (React 18, Three.js, Vite)
npm install

# 3. Start the Vite development server
npm run dev
```

The frontend will start at `http://localhost:5173`. Open this URL in your web browser.

---

## 5. Using the 3D Geometry Viewer (Task B)

1. Open `http://localhost:5173` in your browser.
2. Ensure the top-right status badge displays **C++ Backend Online** (green).
3. In the sidebar, select the **Geometry** module.
4. **Loading Models:**
   - **Sample Cube:** Click **Load Sample Cube** to instantly load the bundled 12-triangle benchmark model (`data/input/sample_cube_ascii.stl`).
   - **Custom Model:** Click **📁 Select ASCII STL File** and pick any valid ASCII `.stl` file (maximum upload size: 20 MB).
5. **3D Viewport Controls:**
   - **Rotate:** Left-click and drag across the viewport.
   - **Pan:** Right-click and drag, or hold Shift + Left-click and drag.
   - **Zoom:** Scroll the mouse wheel up or down.
   - **Reset View:** Click **Reset View** to reposition the camera and target the center of the bounding box.
   - **Wireframe Mode:** Toggle the **Wireframe** checkbox to inspect triangle tessellation.
6. **Geometry Diagnostics:**
   Once parsed by the C++ engine, the diagnostics card displays:
   - Model Solid Name
   - Triangle Count
   - Bounding Box Dimensions ($L_x \times L_y \times L_z$)
   - Bounding Box Min and Max coordinates
   - Geometric Center $(C_x, C_y, C_z)$
   - Physical units disclaimer (unitless scalars until specified).

---

## 6. Supported STL Formats & Error Handling

| Scenario | Behavior |
| :--- | :--- |
| **Valid ASCII STL** | Parsed in C++, verified, returned as JSON, and rendered in 3D. |
| **Binary STL** | Automatically detected and rejected: `Binary STL format detected. Only ASCII STL files are supported.` |
| **Empty File** | Rejected: `STL file is empty.` |
| **Malformed Syntax** | Rejected with line number: e.g. `Malformed STL on line X: expected 'facet' or 'endsolid'`. |
| **Incomplete Triangle** | Rejected: `Incomplete triangle on line X: expected 3 vertices, got Y.` |
| **NaN or Infinity** | Rejected: `Invalid numeric value (NaN, infinity, or non-number) in vertex coordinate on line X.` |
| **Zero Triangles** | Rejected: `ASCII STL contains no triangles (empty geometry).` |
| **Exceeds 20 MB** | Rejected: `File size (X bytes) exceeds maximum upload limit of 20 MB.` |
