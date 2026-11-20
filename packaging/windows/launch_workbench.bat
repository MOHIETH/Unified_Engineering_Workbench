@echo off
setlocal enabledelayedexpansion
title Unified Engineering Workbench - Launcher

echo ============================================================================
echo        UNIFIED ENGINEERING WORKBENCH - STANDALONE LAUNCHER
echo        PASS Science Works R^&D Internship 2026-2027
echo ============================================================================
echo.

set "SCRIPT_DIR=%~dp0"
if "%SCRIPT_DIR:~-1%"=="\" set "SCRIPT_DIR=%SCRIPT_DIR:~0,-1%"
cd /d "%SCRIPT_DIR%"

set "WE_STARTED_BACKEND=0"
set "WE_STARTED_FRONTEND=0"

:: ----------------------------------------------------------------------------
:: Step 1: Check Pre-requisites
:: ----------------------------------------------------------------------------
echo [1/4] Verifying Standalone Package Files...
if not exist "%SCRIPT_DIR%\workbench_backend.exe" (
    echo [ERROR] workbench_backend.exe not found in %SCRIPT_DIR%!
    echo Please ensure the standalone package was extracted completely.
    pause
    exit /b 1
)

if not exist "%SCRIPT_DIR%\dist\index.html" (
    echo [ERROR] Production frontend assets not found in %SCRIPT_DIR%\dist!
    echo Missing dist\index.html.
    pause
    exit /b 1
)
echo    Found C++ backend executable: workbench_backend.exe
echo    Found production UI assets:   dist\index.html

:: ----------------------------------------------------------------------------
:: Step 2: Port Status & Process Start
:: ----------------------------------------------------------------------------
echo.
echo [2/4] Inspecting Port Status (Backend: 8080, Frontend: 5173)...

netstat -ano -p tcp | findstr /R /C:":8080 .*LISTENING" >nul 2>&1
if errorlevel 1 (
    echo    Port 8080 is available. Starting native C++ backend engine...
    powershell -NoProfile -Command "$p = Start-Process -FilePath '%SCRIPT_DIR%\workbench_backend.exe' -ArgumentList '8080' -WindowStyle Minimized -PassThru; $p.Id | Set-Content '%SCRIPT_DIR%\backend.pid' -Force" >nul 2>&1
    set "WE_STARTED_BACKEND=1"
) else (
    echo    [NOTE] Port 8080 is already active [LISTENING].
    echo           Reusing existing active backend engine.
    set "WE_STARTED_BACKEND=0"
)

netstat -ano -p tcp | findstr /R /C:":5173 .*LISTENING" >nul 2>&1
if errorlevel 1 (
    echo    Port 5173 is available. Starting native static UI server...
    powershell -NoProfile -Command "$p = Start-Process -FilePath 'powershell.exe' -ArgumentList '-NoProfile -ExecutionPolicy Bypass -File \"\"%SCRIPT_DIR%\serve_static.ps1\"\" -DistPath \"\"%SCRIPT_DIR%\dist\"\" -Port 5173' -WindowStyle Minimized -PassThru; $p.Id | Set-Content '%SCRIPT_DIR%\frontend.pid' -Force" >nul 2>&1
    set "WE_STARTED_FRONTEND=1"
) else (
    echo    [NOTE] Port 5173 is already active [LISTENING].
    echo           Reusing existing frontend server on port 5173.
    set "WE_STARTED_FRONTEND=0"
)

:: ----------------------------------------------------------------------------
:: Step 3: Wait and Verify Backend Health
:: ----------------------------------------------------------------------------
echo.
echo [3/4] Verifying System Readiness...
set "BACKEND_READY=0"
for /L %%i in (1,1,10) do (
    if !BACKEND_READY! equ 0 (
        powershell -NoProfile -Command "Start-Sleep -Milliseconds 500" >nul 2>&1
        curl.exe -f -s -o nul http://127.0.0.1:8080/api/health >nul 2>&1
        if not errorlevel 1 (
            set "BACKEND_READY=1"
        )
    )
)

if !BACKEND_READY! equ 1 (
    echo    C++ Backend REST API is ONLINE at http://127.0.0.1:8080
) else (
    echo    [WARNING] Backend health probe did not respond within 5s.
    echo              Proceeding with browser launch - offline fallback will engage if necessary.
)

:: ----------------------------------------------------------------------------
:: Step 4: Launch Web Browser
:: ----------------------------------------------------------------------------
echo.
echo [4/4] Launching Web Interface...
powershell -NoProfile -Command "Start-Sleep -Milliseconds 500" >nul 2>&1
if not "%WORKBENCH_TEST_MODE%"=="1" (
    where msedge >nul 2>&1
    if not errorlevel 1 (
        start msedge "http://127.0.0.1:5173"
    ) else (
        where chrome >nul 2>&1
        if not errorlevel 1 (
            start chrome "http://127.0.0.1:5173"
        ) else (
            start http://127.0.0.1:5173
        )
    )
) else (
    echo    [TEST MODE] Headless execution detected - skipping browser window launch.
)

echo.
echo ============================================================================
echo   UNIFIED ENGINEERING WORKBENCH IS NOW ACTIVE:
echo     - User Interface: http://127.0.0.1:5173
echo     - C++ REST API:   http://127.0.0.1:8080
echo.
echo   Tasks Available:
echo     [Task A] Architecture, Diagnostics ^& Health Monitoring
echo     [Task B] ASCII STL ^& ANSYS Temperature Field Visualizer
echo     [Task C] 1D Steady-State Thermal FEM Solver vs Analytical Solution
echo     [Task D] Multicore CPU Parallel Benchmark Scaling ^& Hardware Info
echo     [Task E] Embedded System Adapter, Mock Telemetry ^& Fault Injection
echo     [Task F] Native Scalar Backpropagation Neural Engine
echo.
if "%WORKBENCH_TEST_MODE%"=="1" (
    echo   [TEST MODE ACTIVE] Automated verification mode.
    if defined WORKBENCH_TEST_HOLD_SECONDS (
        echo   Holding servers active for %WORKBENCH_TEST_HOLD_SECONDS% seconds...
        powershell -NoProfile -Command "Start-Sleep -Seconds %WORKBENCH_TEST_HOLD_SECONDS%"
    )
) else (
    echo   Press any key to cleanly shutdown the Workbench...
    echo ============================================================================
    pause >nul
)

echo.
echo Shutting down Unified Engineering Workbench servers...

if "!WE_STARTED_BACKEND!"=="1" (
    echo   Stopping C++ backend engine...
    if exist "%SCRIPT_DIR%\backend.pid" (
        powershell -NoProfile -Command "$id = Get-Content '%SCRIPT_DIR%\backend.pid' -ErrorAction SilentlyContinue; if ($id) { Stop-Process -Id $id -Force -ErrorAction SilentlyContinue }; Remove-Item '%SCRIPT_DIR%\backend.pid' -Force -ErrorAction SilentlyContinue" >nul 2>&1
    )
) else (
    echo   Preserving pre-existing backend process on port 8080.
)

if "!WE_STARTED_FRONTEND!"=="1" (
    echo   Stopping native static UI server...
    if exist "%SCRIPT_DIR%\frontend.pid" (
        powershell -NoProfile -Command "$id = Get-Content '%SCRIPT_DIR%\frontend.pid' -ErrorAction SilentlyContinue; if ($id) { Stop-Process -Id $id -Force -ErrorAction SilentlyContinue }; Remove-Item '%SCRIPT_DIR%\frontend.pid' -Force -ErrorAction SilentlyContinue" >nul 2>&1
    )
) else (
    echo   Preserving pre-existing frontend process on port 5173.
)

echo Shutdown completed cleanly.
