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

---

## 7. Using the 3D Temperature Point-Cloud Viewer (Task B.2)

1. Navigate to the **Geometry** module.
2. In the top sub-navigation, click **🌡 3D Temperature Point Cloud (CSV)**.
3. Click **Load Sample CSV** or upload a custom CSV file containing `x, y, z, temperature` columns.
4. The 3D viewport renders each coordinate as an illuminated thermal point colored by its temperature using an engineering false-color heatmap (blue $\to$ green $\to$ yellow $\to$ red).
5. Hover over any point to inspect its 3D coordinate and exact temperature reading.

---

## 8. Using the 1D Thermal FEM Solver (Task C)

1. Select the **Thermal Analysis** tab in the sidebar navigation.
2. Adjust the physical parameters:
   - Rod length $L$ (m)
   - Cross-sectional area $A$ ($m^2$)
   - Thermal conductivity $k$ (W/(m K))
   - Volumetric heat generation $q$ ($W/m^3$)
   - Boundary temperatures $T(0) = T_{\text{left}}$ and $T(L) = T_{\text{right}}$
   - Selected mesh resolution ($10, 20, 40, 80$ elements)
3. Click **Compute FEM Solution**.
4. Inspect the interactive SVG temperature distribution curve plotted against the exact analytical solution.
5. Review the **Mesh Convergence Table** verifying quadratic $O(h^2)$ error reduction as mesh spacing $h \to 0$.
6. Click **Export CSV** to download the nodal solution.

---

## 9. Using the Multicore Performance Benchmark (Task D)

1. Select the **Performance** tab in the sidebar navigation.
2. Configure problem counts (e.g. 100 cases), mesh elements, and worker thread counts (1, 2, 4, 8).
3. Click **Run Multicore Benchmark**.
4. The C++ thread pool solves all cases concurrently using lock-free atomic dispatch.
5. Review the Speedup and Efficiency curves plotted against ideal linear scaling and Amdahl's Law predictions.
6. Check the **Numerical Verification Badge** confirming $\Delta T_{\max} \le 10^{-8}\,^\circ\text{C}$ between serial and parallel runs.

---

## 10. Using the Hardware & Cache Optimization Dashboard (Task E)

1. Select the **Hardware** tab in the sidebar navigation.
2. **CPU Architecture Inspection:** Displays real host CPU model, vendor, logical thread count, physical cores, and L1/L2/L3 cache sizes.
3. **SIMD Extensions:** Badges show detected instruction set extensions (SSE, AVX, AVX2, FMA).
4. **Memory Stride Benchmark:**
   - Select a buffer size (e.g. 8 MB).
   - Click **Run Memory Benchmark**.
   - Review the bandwidth and latency charts demonstrating the memory performance cliff as access strides cross the 64-byte cache line boundary.
   - Click **Export CSV** to save benchmark figures.

---

## 11. Using the Neural Network Physics Surrogate (Task F)

1. Select the **Neural Network** tab in the sidebar navigation.
2. **Initial State:** On initial startup or backend restart, the model status badge displays **Untrained Demonstration State**.
3. **Training the Model:**
   - Click **⚡ Train Neural Model Now**.
   - The C++ backend automatically generates 200 real physical problems using the 1D Thermal FEM solver and trains the MLP network via Backpropagation and Adam optimization (~2.5 seconds).
   - Upon completion, the status turns green (**Model Trained & Calibrated**) and displays validation accuracy metrics ($MAE$, $RMSE$, $R^2$, and relative error %).
4. **Running Predictions:**
   - Use the sliders or input boxes to adjust conductivity $k$, heat generation $q$, $T_{\text{left}}$, or $T_{\text{right}}$.
   - Click **▶ Run Prediction & Compare**.
   - The interactive SVG chart plots both the **C++ Thermal FEM Reference curve** (blue) and the **Neural Surrogate prediction** (dashed orange) across all 41 rod nodes.
   - Toggle to **Point Error** to view node-by-node absolute discrepancies.
   - Review the speedup metrics card comparing neural inference latency (~$22\ \mu\text{s}$) to FEM latency (~$405\ \mu\text{s}$).
5. **Technical Note:** The neural network weights reside in backend RAM. If the backend executable is closed and restarted, the model returns to its initial untrained state; simply click "Train Neural Model" to recalibrate.

---

## 12. Automated Test Commands & Verification

Run all automated test suites using CMake CTest:
```powershell
ctest --test-dir build --output-on-failure
```

Expected output:
```text
Test project C:/Users/smohi/Documents/UnifiedEngineeringWorkbench/build
    Start 1: HealthCheckTest
1/9 Test #1: HealthCheckTest ..................   Passed    0.04 sec
    Start 2: StlParserTest
2/9 Test #2: StlParserTest ....................   Passed    0.03 sec
    Start 3: CsvParserTest
3/9 Test #3: CsvParserTest ....................   Passed    0.04 sec
    Start 4: ThermalFemTest
4/9 Test #4: ThermalFemTest ...................   Passed    0.05 sec
    Start 5: ParallelBenchmarkTest
5/9 Test #5: ParallelBenchmarkTest ............   Passed    0.07 sec
    Start 6: HardwareTest
6/9 Test #6: HardwareTest .....................   Passed    0.06 sec
    Start 7: NeuralSurrogateTest
7/9 Test #7: NeuralSurrogateTest ..............   Passed    0.04 sec
    Start 8: NeuralTrainingTest
8/9 Test #8: NeuralTrainingTest ...............   Passed    8.79 sec
    Start 9: NeuralApiTest
9/9 Test #9: NeuralApiTest ....................   Passed    0.34 sec

100% tests passed out of 9
```

To run individual test executables directly:
```powershell
.\build\backend\tests\backend_tests.exe
.\build\backend\tests\test_stl_parser.exe
.\build\backend\tests\test_csv_parser.exe
.\build\backend\tests\test_thermal_fem.exe
.\build\backend\tests\test_parallel_benchmark.exe
.\build\backend\tests\test_hardware.exe
.\build\backend\tests\test_neural_surrogate.exe
.\build\backend\tests\test_neural_training.exe
.\build\backend\tests\test_neural_api.exe
```
