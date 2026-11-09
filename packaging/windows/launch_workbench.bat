@echo off
setlocal enabledelayedexpansion
title Unified Engineering Workbench Launcher

echo ============================================================================
echo        UNIFIED ENGINEERING WORKBENCH - SYSTEM LAUNCHER
echo        PASS Science Works R&D Internship 2026-2027
echo ============================================================================
echo.

set "SCRIPT_DIR=%~dp0"
set "ROOT_DIR=%SCRIPT_DIR%..\.."
pushd "%ROOT_DIR%"
set "ROOT_DIR=%CD%"
popd

echo [1/3] Verifying Backend C++ Executable...
set "BACKEND_EXE="
if exist "%ROOT_DIR%\build_ninja\backend\workbench_backend.exe" (
    set "BACKEND_EXE=%ROOT_DIR%\build_ninja\backend\workbench_backend.exe"
) else if exist "%ROOT_DIR%\build\backend\workbench_backend.exe" (
    set "BACKEND_EXE=%ROOT_DIR%\build\backend\workbench_backend.exe"
) else if exist "%ROOT_DIR%\backend\workbench_backend.exe" (
    set "BACKEND_EXE=%ROOT_DIR%\backend\workbench_backend.exe"
)

if "%BACKEND_EXE%"=="" (
    echo [ERROR] Could not find workbench_backend.exe.
    echo Please build the C++ backend first using:
    echo   cmake -B build_ninja -G Ninja
    echo   cmake --build build_ninja
    pause
    exit /b 1
)
echo    Found: %BACKEND_EXE%

echo.
echo [2/3] Starting C++ Backend REST Engine on http://127.0.0.1:8080...
start "Unified Workbench - C++ Engine" /min "%BACKEND_EXE%" 8080
timeout /t 2 /nobreak >nul

echo.
echo [3/3] Launching React Engineering Workbench Frontend...
cd /d "%ROOT_DIR%\frontend"
if not exist "node_modules" (
    echo    Installing frontend dependencies...
    call npm.cmd install
)

echo    Starting Vite development & visualization server...
start "Unified Workbench - Frontend Server" cmd /c "npm.cmd run dev"
timeout /t 3 /nobreak >nul

echo.
echo Opening browser to http://localhost:5173...
start http://localhost:5173

echo.
echo ============================================================================
echo WORKBENCH IS RUNNING:
echo   - C++ Backend REST API: http://127.0.0.1:8080
echo   - React UI Frontend:    http://localhost:5173
echo.
echo Press any key to stop both backend and frontend servers...
echo ============================================================================
pause >nul

echo.
echo Shutting down Unified Engineering Workbench servers...
taskkill /f /im workbench_backend.exe >nul 2>&1
echo Workbench shutdown completed successfully.

