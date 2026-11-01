# Unified Engineering Workbench - User & Developer Guide

This guide provides step-by-step instructions for setting up, building, testing, and running both the C++ backend and the React frontend on Windows.

---

## 1. Prerequisites

Ensure the following tools are installed and available in your environment:
- **Operating System:** Windows 10/11 x64
- **C++ Compiler:** GCC (MSYS2 UCRT64 `C:\msys64\ucrt64\bin\g++.exe`)
- **Build System:** CMake 3.20+
- **Frontend Runtime:** Node.js (v18+) and npm
- **Version Control:** Git

---

## 2. Backend Setup & Execution

### Option A: Direct GCC Compilation (Quickest)
You can directly compile the C++17 backend without an external make tool using GCC:

```powershell
# 1. Navigate to the project root
cd c:\Users\smohi\Documents\UnifiedEngineeringWorkbench

# 2. Compile the backend executable
g++ -std=c++17 backend/src/main.cpp -Ibackend/include -lws2_32 -o backend/workbench_backend.exe

# 3. Launch the backend server
.\backend\workbench_backend.exe
```

**Explanation of command flags:**
- `-std=c++17`: Instructs the compiler to strictly enforce C++17 language rules.
- `-Ibackend/include`: Adds the header directory so `#include "httplib.hpp"` is located.
- `-lws2_32`: Links the Windows Sockets 2 library required for TCP/IP communication.
- `-o backend/workbench_backend.exe`: Specifies the output binary path.

### Option B: Building via CMake
When MSYS2 make or Ninja is installed in your MSYS2 environment:

```powershell
# 1. Create and enter a build directory
cmake -B build -G "MinGW Makefiles"

# 2. Compile the project
cmake --build build

# 3. Launch the compiled binary
.\build\backend\workbench_backend.exe
```

---

## 3. Running Backend Automated Tests

To run the automated foundation unit tests:

```powershell
# Compile the test suite
g++ -std=c++17 backend/tests/test_health.cpp -Ibackend/include -lws2_32 -o backend/tests/test_health.exe

# Execute tests
.\backend\tests\test_health.exe
```

Expected output:
```text
[Test Runner] Starting Backend Foundation Tests...
  [PASS] Test 1: Response data structure and headers validated.
  [PASS] Test 2: Server route registration verified.
  [PASS] Test 3: C++17 language standard requirement met (__cplusplus = 201703).
[Test Runner] All foundation tests passed successfully!
```

---

## 4. Frontend Setup & Execution

```powershell
# 1. Navigate to the frontend directory
cd frontend

# 2. Install dependencies (React and Vite)
npm install

# 3. Start the Vite development server
npm run dev
```

The frontend will start at `http://localhost:5173`. Open this URL in your web browser.

---

## 5. Verifying Frontend-Backend Communication

1. Open `http://localhost:5173` in your browser.
2. If the C++ backend (`workbench_backend.exe`) is running:
   - The status badge in the top right will show **C++ Backend Online** with a green indicator.
   - The diagnostic card displays the engine version, compiler info, and response latency.
3. If the backend is not running:
   - The status badge will show **Backend Offline** with a red indicator.
   - A friendly error message will guide you to start `workbench_backend.exe`.
4. Click the **Check Connection** button at any time to re-probe the backend.
