# Unified Engineering Workbench

[![C++ Standard](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://isocpp.org/)
[![Compiler](https://img.shields.io/badge/GCC-16.2.0%20(MSYS2)-green.svg)](https://www.msys2.org/)
[![Frontend](https://img.shields.io/badge/Frontend-React%20%2B%20Vite-61dafb.svg)](https://vitejs.dev/)

An integrated computational workbench for engineering simulation, finite-difference thermal analysis, CAD discretization, and performance profiling, developed for the **PASS Science Works R&D Internship 2026–2027**.

---

## 1. Project Philosophy & Architecture

The workbench enforces a strict separation of concerns:
- **C++17 Engine (`backend/`):** Executes all numerical computation, finite-difference thermal analysis, multi-threading, file parsing, and business logic.
- **React Frontend (`frontend/`):** Dedicated exclusively to presentation, dashboard navigation, simulation parameter controls, and visualization.
- **Local HTTP API:** The frontend and backend communicate via a local REST API running on `http://127.0.0.1:8080`, allowing independent testing, debugging, and deployment.

For detailed design notes, see [`docs/architecture.md`](docs/architecture.md).

---

## 2. Directory Layout

```text
UnifiedEngineeringWorkbench/
├── .gitignore                  # Git ignore rules for build and cache artifacts
├── README.md                   # Project overview and quickstart
├── AI_USAGE_LOG.md             # Transparent log of AI development interactions
├── GIT_EVIDENCE.md             # Git commit log and milestone evidence
├── CMakeLists.txt              # Root CMake configuration (C++17, compiler flags)
│
├── frontend/                   # React presentation layer
│   ├── package.json            # Node.js dependencies (React, Vite)
│   ├── vite.config.js          # Vite build config with backend API proxy
│   ├── index.html              # HTML shell
│   └── src/
│       ├── main.jsx            # React root mount point
│       ├── App.jsx             # Top-level engineering dashboard UI
│       ├── styles/
│       │   └── App.css         # Modern engineering dashboard styling
│       └── services/
│           └── api.js          # API service layer communicating with C++ backend
│
├── backend/                    # C++17 computational core
│   ├── CMakeLists.txt          # Backend build definition
│   ├── include/
│   │   └── httplib.hpp         # Lightweight C++17 HTTP server (MIT License)
│   ├── src/
│   │   └── main.cpp            # Backend entry point and GET /api/health endpoint
│   └── tests/
│       ├── CMakeLists.txt      # Test build configuration
│       └── test_health.cpp     # Backend foundation unit test suite
│
├── data/                       # Input datasets and validation benchmarks
│   ├── input/                  # Example problem definitions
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
    ├── architecture.md         # System architecture and data flow
    └── user_guide.md           # Developer setup and operational guide
```

---

## 3. Quickstart Guide

### Step 1: Compile & Run C++ Backend
In a PowerShell terminal:

```powershell
# Compile the backend
g++ -std=c++17 backend/src/main.cpp -Ibackend/include -lws2_32 -o backend/workbench_backend.exe

# Start the backend server
.\backend\workbench_backend.exe
```

The backend starts listening on `http://127.0.0.1:8080` with the `GET /api/health` endpoint active.

### Step 2: Run Automated Tests
In a separate terminal:

```powershell
# Compile tests
g++ -std=c++17 backend/tests/test_health.cpp -Ibackend/include -lws2_32 -o backend/tests/test_health.exe

# Run tests
.\backend\tests\test_health.exe
```

### Step 3: Run React Frontend
In a new terminal:

```powershell
cd frontend
npm install
npm run dev
```

Open `http://localhost:5173` in your browser. The connection status indicator will turn green (`C++ Backend Online`), showing live engine diagnostics.

For full developer instructions, see [`docs/user_guide.md`](docs/user_guide.md).

---

## 4. Dependencies & Licensing

- **C++ Standard Library:** ISO C++17.
- **Networking Library:** `httplib.hpp` (single header, MIT License, included in `backend/include/`).
- **Operating System Socket Library:** Microsoft Windows Sockets 2 (`ws2_32.lib`).
- **Frontend Framework:** React 18 & Vite (MIT License).
