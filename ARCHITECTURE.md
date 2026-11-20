# Unified Engineering Workbench — System Architecture Document

**Author:** Antigravity (Senior Full-Stack & C++ Engineering Reviewer)  
**Assignment:** PASS Science Works R&D Internship 2026–2027  
**Standard:** C++17 Core / React 18 SPA / Standalone Windows Packaging  

---

## 1. High-Level Architectural Model

The Unified Engineering Workbench is constructed as a decoupled, multi-tier computational system:

```mermaid
flowchart TD
    subgraph Frontend["React 18 Production Single-Page Application (SPA)"]
        UI["Modern Dashboard Interface"]
        V1["CAD & ANSYS 3D Heat Map Viewer"]
        V2["1D Thermal FEM Convergence Studio"]
        V3["Multicore CPU Scaling & Hardware Monitor"]
        V4["Embedded Protocol & Fault Injection Workbench"]
        V5["Scalar Backpropagation & Finite-Diff Analyzer"]
        API["Frontend API Client Layer (api.js)"]
    end

    subgraph IPC["Local High-Speed Inter-Process Communication"]
        HTTP["HTTP / JSON REST API (127.0.0.1:8080)"]
        STATIC["Lightweight Native Static Server (127.0.0.1:5173)"]
    end

    subgraph Backend["Native C++17 Core Computational Engine (workbench_backend.exe)"]
        SERVER["HTTP Server & Request Dispatcher (httplib.hpp)"]
        MOD_A["Health & Diagnostics Engine"]
        MOD_B["ASCII STL & ANSYS CSV Parsing Core"]
        MOD_C["1D Thermal FEM Tridiagonal Solver"]
        MOD_D["Multicore CPU Benchmark & Thread Pool"]
        MOD_E["Embedded Protocol State Machine & Telemetry Adapter"]
        MOD_F["One-Sample Scalar Backpropagation & Gradient Verifier"]
    end

    UI --> API
    V1 --> API
    V2 --> API
    V3 --> API
    V4 --> API
    V5 --> API
    API --> HTTP
    STATIC --> UI
    HTTP --> SERVER
    SERVER --> MOD_A
    SERVER --> MOD_B
    SERVER --> MOD_C
    SERVER --> MOD_D
    SERVER --> MOD_E
    SERVER --> MOD_F
```

---

## 2. Module Implementations by Task

### Task A: Interface, Architecture & Standalone Packaging
* **Architecture:** Decoupled design with clean boundary between visualization layer (React 18 + Vite) and high-performance numeric layer (C++17).
* **Communication:** Local TCP loopback (`127.0.0.1:8080`) with CORS enabled (`Access-Control-Allow-Origin: *`).
* **Standalone Packaging:** Single self-contained directory (`release/UnifiedEngineeringWorkbench_Windows_x64`) featuring `workbench_backend.exe`, `dist/` (compiled React assets), and `launch_workbench.bat`.
* **Zero External Dependencies:** Native `.NET` `System.Net.HttpListener` via `serve_static.ps1` serves UI assets without requiring Node.js, Python, or npm on the host machine.

### Task B: ASCII STL & ANSYS CSV Parsing Core
* **ASCII STL Parser (`backend/src/stl_parser.cpp`):**
  * Strict validation: rejects binary STL, empty files, malformed headers, and payloads exceeding 20 MB.
  * Extracted attributes: facet count, 3D vertex coordinates, face normals, oriented bounding box, center of mass.
* **ANSYS Temperature CSV Parser (`backend/src/csv_parser.cpp`):**
  * 5-column format: `node_id`, `x_m`, `y_m`, `z_m`, `temperature_C`.
  * Validates positive unique integer IDs, finite floating-point coordinates, and temperature ranges.
  * Spatial bounds and scalar temperature min/max statistics computed for 3D heatmap mapping.

### Task C: 1D Steady-State Thermal FEM Solver
* **Governing Equation:**
  $$-k A \frac{d^2 T}{dx^2} + h P (T - T_\infty) = q_{gen} A$$
* **Finite Element Formulation (`backend/src/thermal_fem.cpp`):**
  * 1D 2-node linear Lagrange shape functions.
  * Tridiagonal global stiffness matrix assembled and solved via the Thomas algorithm ($O(N)$ efficiency).
  * Boundary conditions: Dirichlet at base ($x=0$, $T=T_0$), Neumann/convective at tip ($x=L$).
  * Automatic mesh convergence study across $N = 10, 20, 40, 80$ linear elements.
  * Analytical comparison: exact hyperbolic solution compared against FEM nodal temperatures to verify $O(h^2)$ spatial error convergence.

### Task D: Multicore CPU Parallel Benchmark & Thread Pool
* **Benchmark Engine (`backend/src/parallel_benchmark.cpp`):**
  * Workload: Deterministic ensemble of batch 1D thermal FEM solves parameterized by a fixed pseudo-random seed.
  * Threading: Modern C++17 `std::thread` pool with atomic task distribution.
  * Hardware Interrogation: Logical/physical core detection, hardware concurrency, and CPU model identification via `backend/src/hardware_info.cpp`.
  * Statistical Rigor: 5 timed repetitions per thread configuration; reports median latency, speedup ratio $S_p = T_1 / T_p$, and parallel efficiency $E_p = S_p / p$.
  * Numerical Agreement: Strict assertion that parallel results match serial baseline within $\le 10^{-6}$ °C.

### Task E: Embedded System Integration Mock Adapter
* **Architecture (`backend/src/embedded_workbench.cpp`):**
  * Tri-device mock environment: STM32F4 (ARM Cortex-M4 MCU), Artix-7 (Xilinx FPGA), and FT2232H (USB-to-JTAG Adapter).
  * Protocol State Machine: `DISCONNECTED` $\to$ `CONNECTING` $\to$ `CONNECTED` $\to$ `STREAMING` $\to$ `FAULT_INJECTED` $\to$ `RECOVERING`.
  * Real-Time Telemetry: Simulates supply voltages (3.3V, 1.8V, 1.2V core), clock frequencies, register states, and current draw.
  * Fault Injection & Recovery: Simulates brownout events, communication timeout CRC faults, and automated watchdog timer recovery.

### Task F: Exact One-Sample Scalar Backpropagation Engine
* **Mathematical Model (`backend/src/scalar_backprop.cpp`):**
  * Inputs: $x = 1.0, y = 2.0$
  * Forward Pass:
    $$z = wx + b$$
    $$h = \tanh(z)$$
    $$\hat{y} = vh + c$$
    $$L = \frac{1}{2}(\hat{y} - y)^2$$
  * Analytical Gradients (Exact Chain Rule):
    $$\frac{\partial L}{\partial c} = \hat{y} - y = -1.53788284$$
    $$\frac{\partial L}{\partial v} = (\hat{y} - y) \cdot h = -0.71068205$$
    $$\frac{\partial L}{\partial z} = (\hat{y} - y) \cdot v \cdot (1 - h^2) = -1.20946448$$
    $$\frac{\partial L}{\partial w} = \frac{\partial L}{\partial z} \cdot x = -1.20946448$$
    $$\frac{\partial L}{\partial b} = \frac{\partial L}{\partial z} = -1.20946448$$
  * Central Finite-Difference Verification:
    $$\frac{\partial L}{\partial \theta_{num}} = \frac{L(\theta + \varepsilon) - L(\theta - \varepsilon)}{2\varepsilon}, \quad \varepsilon = 10^{-6}$$
    $$\max |\nabla_{\text{analytical}} - \nabla_{\text{numerical}}| = 1.130189 \times 10^{-10} \le 10^{-5} \text{ (PASS)}$$
  * Simultaneous Parameter Update Rule: All four gradients evaluated strictly at step $t$ parameters before applying simultaneous descent:
    $$\theta^{(t+1)} = \theta^{(t)} - \eta \frac{\partial L}{\partial \theta}$$
  * Training Trajectory: 100 gradient descent steps recorded across exactly 101 trajectory states (initial state at step 0 through final state at step 100).
