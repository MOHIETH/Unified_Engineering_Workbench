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


---

## 6. Task E: Embedded System Integration & Hardware Emulation Architecture

> **[IMPORTANT] Simulated Hardware Scope:** All embedded hardware operations in this workbench are fully simulated via native C++ mock adapters (`backend/src/embedded_workbench.cpp`). Physical PCB fabrication, physical wiring, soldering, and hardware flashing are strictly outside project scope per assignment guidelines.

### 6.1 Architectural Role: Why JTAG is a Debug Interface, NOT a Compute Board
A critical distinction in embedded systems architecture is the functional separation between **compute targets** and **debug/diagnostic infrastructure**:
1. **JTAG Adapter (FTDI FT2232H / Segger J-Link):** A serial diagnostic bridge implementing the IEEE 1149.1 Standard Test Access Port (TAP) and ARM Serial Wire Debug (SWD) protocols. Its purpose is non-intrusive boundary scan, hardware breakpoint injection, CPU register interrogation, memory dumping, and non-volatile flash programming. It has **no application processor, no user-space OS, and no algorithmic execution capabilities**. It acts strictly as an external Master controlling slave debug ports.
2. **Microcontroller Board (STM32H743ZI):** Real-time embedded host executing C/C++ firmware on an ARM Cortex-M7 core (480 MHz, 2MB Flash, 1MB RAM). It controls physical actuators, samples analog sensors, and manages board telemetry.
3. **FPGA Board (AMD/Xilinx Artix-7 XC7A100T):** High-throughput spatial compute accelerator executing pipelined digital logic (101,440 logic cells, 240 DSP slices, 4,860 Kb Block RAM).

### 6.2 Electrical Architecture Block Diagram

```
+----------------------------------------------------------------------------------------------------+
|                                    HOST WORKBENCH WORKSTATION                                      |
|                               (Windows 11 x64 / C++ Core Engine)                                   |
+----------------------------------------------------------------------------------------------------+
                                      | USB 2.0 High-Speed (480 Mbps)
                                      v
+----------------------------------------------------------------------------------------------------+
|                         JTAG / UART DEBUG PROBE (FTDI FT2232H DUAL-CHANNEL)                        |
|                                                                                                    |
|   +----------------------------------+            +----------------------------------+             |
|   |   Channel A: MPSSE JTAG/SWD      |            |   Channel B: CDC Virtual COM     |             |
|   |   (TCK, TMS/SWDIO, TDI, TDO)     |            |   (UART TXD, RXD, RTS, CTS)      |             |
|   +----------------------------------+            +----------------------------------+             |
|                     |                                               |                              |
|   VBUS (+5.0V)      | Level Shifter Bank (TXS0108E)                 | Level Shifter (3.3V LVCMOS)  |
|   Digital GND       | 3.3V <-> 1.8V / 3.3V Domains                  | Bidirectional UART           |
+----------------------------------------------------------------------------------------------------+
            |                  |                                               |
            | Power Rail       | JTAG Scan Chain                               | UART Telemetry Bus
            |                  |                                               |
   +--------+------------------+-----------------------------------------------+----------+
   |                           |                                               |          |
   v                           v                                               v          v
+----------------------------------------------+        +----------------------------------------------+
|       MICROCONTROLLER (STM32H743ZI)          |        |          FPGA (XILINX ARTIX-7 XC7A100T)      |
|  - ARM Cortex-M7 @ 480 MHz, 2MB Dual Flash   |        |  - 101,440 Logic Cells, 240 DSP Slices       |
|  - Power Domain: 3.3V VDD, Common GND        |        |  - Power Domains: 1.0V VCCINT, 1.8V VCCAUX,  |
|  - SWD Header: PA13 (SWDIO), PA14 (SWCLK)    |        |    3.3V VCCO (Banks 14/15/34/35)             |
|  - UART Telemetry: USART3 PD8(TX), PD9(RX)   |        |  - JTAG Header: TCK, TMS, TDI, TDO (14-pin)  |
|  - Role: Real-time telemetry & supervisor    |        |  - Role: Parallel hardware FEA accelerator   |
+----------------------------------------------+        +----------------------------------------------+
   |                                                                                              ^
   +==================== Inter-Board Synchronous Bus (SPI / QSPI / FMC) ==========================+
```

### 6.3 Interface & Pin-Voltage Specification Table

| Signal Name | Source (Master) | Destination (Slave) | Bus / Interface | Nominal Voltage | Voltage Domain | Level Shifter | Physical Connector & Pinout | Functional Description |
|:---|:---|:---|:---|:---|:---|:---|:---|:---|
| **USB_DP / DM** | Host PC | FT2232H | USB 2.0 Diff | 3.3V signaling | Host USB (5V bus) | Not required | Standard USB Type-C / Type-B | 480 Mbps high-speed data stream to host |
| **VBUS_5V** | Host USB | Power Subsystem | Power Supply | 5.0V &plusmn; 5% | Primary VBUS | Not required | USB Connector Pin 1 | System primary power feed (up to 2.5W) |
| **VDD_3V3** | LDO / Buck Reg | All Boards | Power Rail | 3.3V &plusmn; 2% | I/O & MCU Domain | Not required | Power Distribution Rail | Main digital logic supply for MCU and I/O |
| **VDD_1V8** | Buck Regulator | FPGA Bank/AUX | Power Rail | 1.8V &plusmn; 2% | FPGA Auxiliary | Not required | Power Distribution Rail | Supplies FPGA VCCAUX and clock managers |
| **VDD_1V0** | Buck Regulator | FPGA Core | Power Rail | 1.0V &plusmn; 2% | FPGA Core Domain | Not required | Power Distribution Rail | Supplies FPGA VCCINT configurable logic |
| **GND** | System Common | All Boards | Ground Reference | 0.0V Ref | Common Reference | Direct Plane Tie | Star ground tie point | Unified low-impedance ground plane |
| **JTAG_TCK** | FT2232H (Master)| FPGA / MCU | JTAG Test Clock | 1.8V / 3.3V | Debug Domain | TXS0108E Buffer | 14-pin Xilinx (Pin 4) / Cortex (Pin 4) | Synchronous test clock (up to 30 MHz) |
| **JTAG_TMS** | FT2232H (Master)| FPGA / MCU | JTAG Mode Select| 1.8V / 3.3V | Debug Domain | TXS0108E Buffer | 14-pin Xilinx (Pin 2) / Cortex (Pin 2) | Tap controller state machine transition |
| **JTAG_TDI** | FT2232H (Master)| FPGA (1st TAP) | JTAG Data In | 1.8V / 3.3V | Debug Domain | TXS0108E Buffer | 14-pin Xilinx (Pin 8) | Serial instruction and data shift-in |
| **JTAG_TDO** | FPGA (Last TAP) | FT2232H (Slave) | JTAG Data Out | 1.8V / 3.3V | Debug Domain | TXS0108E Buffer | 14-pin Xilinx (Pin 6) | Serial instruction and data shift-out |
| **MCU_SWCLK** | FT2232H (Master)| STM32 PA14 | ARM SWD Clock | 3.3V LVCMOS | MCU Domain (3.3V)| Direct / 100&Omega; damp | 10-pin Cortex Debug Header (Pin 4) | Serial wire debug clock line |
| **MCU_SWDIO** | Bidirectional | STM32 PA13 | ARM SWD Data | 3.3V LVCMOS | MCU Domain (3.3V)| Half-duplex pullup | 10-pin Cortex Debug Header (Pin 2) | Bidirectional debug data / trace line |
| **MCU_UART_TX**| STM32 (PD8) | FT2232H (RXD) | Serial Telemetry | 3.3V LVCMOS | MCU Domain (3.3V)| Direct connection | Samtec FTSH / Nucleo Morpho CN11 | MCU diagnostic stream (115200 baud) |
| **MCU_UART_RX**| FT2232H (TXD) | STM32 (PD9) | Serial Commands | 3.3V LVCMOS | MCU Domain (3.3V)| Direct connection | Samtec FTSH / Nucleo Morpho CN11 | Command ingestion from host workbench |
| **FPGA_SPI_SCK**| MCU (Master) | FPGA (Slave) | SPI Clock | 3.3V LVCMOS | Inter-board Bus | Series damping res | PMOD Header JA Pin 4 | High-speed inter-chip synchronous clock |
| **FPGA_SPI_MOSI**| MCU (Master) | FPGA (Slave) | SPI Master-Out | 3.3V LVCMOS | Inter-board Bus | Series damping res | PMOD Header JA Pin 2 | Configuration & parameter push to FPGA |
| **FPGA_SPI_MISO**| FPGA (Slave) | MCU (Master) | SPI Master-In | 3.3V LVCMOS | Inter-board Bus | Series damping res | PMOD Header JA Pin 3 | Hardware FEA result telemetry back to MCU |

### 6.4 Power Sequencing & Safe Integration Guidelines
1. **Power Sequence Enforcement:** FPGA Artix-7 requires strict power-up sequencing ($V_{\text{CCINT}} \rightarrow V_{\text{CCAUX}} \rightarrow V_{\text{CCO}}$) to avoid CMOS latch-up or excessive current surges.
2. **Galvanic Isolation & Star Grounding:** USB host is isolated via ADuM4160 or FTDI optical isolation when deploying in high-noise laboratory environments. All boards tie into a single star ground point.
3. **Fault Injection & Recovery Testing:** The C++ backend mock adapter implements programmatic failure modes:
   - `CRC_MISMATCH`: Emulates electrical noise corruption across the UART telemetry bus.
   - `FRAMING_ERROR`: Emulates baud-rate mismatch or clock jitter.
   - `TIMEOUT`: Emulates target lockup or power brownout.
   - The UI and backend demonstrate automated recovery: detecting missing packets, sending reset sequences via SWD/JTAG, and re-establishing synchronous communication.
