# Build Instructions & Toolchain Guide

**Project:** Unified Engineering Workbench  
**Assignment:** PASS Science Works R&D Internship 2026–2027  
**Platform:** Windows 10 / Windows 11 (x64)

---

## 1. Prerequisites & Toolchain Requirements

To build the project from source, ensure the following developer tools are installed:

| Component | Minimum Version | Recommended Toolchain |
| :--- | :--- | :--- |
| **C++ Compiler** | C++17 compliant | MinGW-w64 GCC 16.2.0 (UCRT64) or MSVC v143 |
| **Build System** | CMake 3.20+ | CMake 3.31+ with Ninja or MinGW Makefiles |
| **Node.js runtime** | Node.js 18.0+ | Node.js v20+ with npm v10+ |
| **Windows OS** | Windows 10/11 x64 | PowerShell 5.1+ (included by default in Windows) |

---

## 2. Building the C++ Backend from Source

### Step 1: Configure Clean Build Directory
Always configure into a clean build directory (such as `build_clean`) to prevent file handle locking conflicts:
```powershell
cmake -B build_clean -S . -G "MinGW Makefiles"
```

### Step 2: Compile Core Backend Engine
Compile the native `workbench_backend` executable:
```powershell
cmake --build build_clean --target workbench_backend
```
The resulting executable will be located at:
`build_clean/backend/workbench_backend.exe`

### Step 3: Compile Unit Test Suites
Compile the CTest test executables:
```powershell
cmake --build build_clean --target test_scalar_backprop test_thermal_fem test_stl_parser test_csv_parser test_parallel_benchmark
```

---

## 3. Building the React Frontend from Source

### Step 1: Install Dependencies
```powershell
cd frontend
npm install
```

### Step 2: Produce Optimized Production Asset Bundle
```powershell
npm run build
```
This builds the production bundle into `frontend/dist/`:
* `dist/index.html` — Entry point HTML
* `dist/assets/index-*.js` — Minified React SPA bundle
* `dist/assets/index-*.css` — Minified stylesheet bundle
* `dist/data/` — Static sample datasets (STL and ANSYS CSV)

---

## 4. Assembling the Standalone Windows Package

To produce a self-contained submission directory that can be transferred and executed on any Windows machine without development prerequisites:

```powershell
# 1. Create target release folder
New-Item -ItemType Directory -Path release/UnifiedEngineeringWorkbench_Windows_x64 -Force

# 2. Copy C++ backend executable
Copy-Item build_clean/backend/workbench_backend.exe release/UnifiedEngineeringWorkbench_Windows_x64/

# 3. Copy frontend production assets
Copy-Item -Recurse frontend/dist release/UnifiedEngineeringWorkbench_Windows_x64/dist

# 4. Copy sample engineering datasets
Copy-Item -Recurse data release/UnifiedEngineeringWorkbench_Windows_x64/data

# 5. Copy launchers and static server
Copy-Item Launch.exe release/UnifiedEngineeringWorkbench_Windows_x64/
Copy-Item launch_workbench.bat release/UnifiedEngineeringWorkbench_Windows_x64/
Copy-Item serve_static.ps1 release/UnifiedEngineeringWorkbench_Windows_x64/

# 6. Copy project documentation
Copy-Item -Recurse docs release/UnifiedEngineeringWorkbench_Windows_x64/docs
Copy-Item README.md, ARCHITECTURE.md, TEST_REPORT.md, BUILD_INSTRUCTIONS.md, ASSIGNMENT_COMPLIANCE.md release/UnifiedEngineeringWorkbench_Windows_x64/
```

---

## 5. Troubleshooting & Known Platform Considerations

### 1. Linker Error `collect2.exe: error: ld returned 5 exit status`
* **Cause:** The target `workbench_backend.exe` file is held locked by an active process or background scanner (`ERROR_ACCESS_DENIED`).
* **Resolution:** Ensure all running instances of `workbench_backend.exe` are stopped before building, or configure and build into an alternate build directory such as `build_clean/`.

### 2. Windows 11 Smart App Control (SAC) Enforcement
* **Cause:** On Windows 11 systems where Smart App Control is enabled (`VerifiedAndReputablePolicyState = 1`), newly compiled, unsigned binaries that link networking sockets (`ws2_32`) can trigger:
  `Program '<name>.exe' failed to run: An Application Control policy has blocked this file`
* **Resolution:** 
  1. The pre-compiled standalone executable included in `release/UnifiedEngineeringWorkbench_Windows_x64/workbench_backend.exe` runs reliably and passed 100% of integration checks.
  2. Computational unit tests without socket bindings (such as `test_scalar_backprop.exe`) run without restriction.
