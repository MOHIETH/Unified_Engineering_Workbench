// ============================================================================
// Unified Engineering Workbench - Native Standalone Launcher (Launch.exe)
// PASS Science Works R&D Internship 2026-2027
// 
// Purpose: Windows x64 native launcher executable. Starts backend & frontend
//          without terminal popups or admin privileges, monitors health,
//          serves static UI assets natively via C++ WinSock thread,
//          launches browser, and cleanly stops all child processes on exit.
// ============================================================================

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <conio.h>
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <chrono>
#include <thread>
#include <atomic>
#include <algorithm>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "shell32.lib")

// Global state for signal/cleanup handling
static HANDLE g_hBackendProcess = NULL;
static HANDLE g_hFrontendProcess = NULL;
static DWORD g_backendPid = 0;
static DWORD g_frontendPid = 0;
static std::wstring g_workDir;
static std::atomic<bool> g_shuttingDown(false);

static SOCKET g_staticServerSocket = INVALID_SOCKET;
static std::thread g_staticServerThread;

// Clean up child process by handle or PID
void terminateChild(HANDLE& hProcess, DWORD& pid, const std::wstring& pidFile) {
    if (pid != 0 && pid != GetCurrentProcessId()) {
        if (hProcess != NULL) {
            TerminateProcess(hProcess, 0);
            WaitForSingleObject(hProcess, 2000);
            CloseHandle(hProcess);
            hProcess = NULL;
        } else {
            HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
            if (h != NULL) {
                TerminateProcess(h, 0);
                WaitForSingleObject(h, 1500);
                CloseHandle(h);
            }
        }
    }
    pid = 0;

    if (!pidFile.empty()) {
        DeleteFileW(pidFile.c_str());
    }
}

void performCleanup() {
    if (g_shuttingDown.exchange(true)) {
        return;
    }
    std::wcout << L"\nShutting down Unified Engineering Workbench servers...\n";

    // Close native static server socket and join thread
    if (g_staticServerSocket != INVALID_SOCKET) {
        closesocket(g_staticServerSocket);
        g_staticServerSocket = INVALID_SOCKET;
    }
    if (g_staticServerThread.joinable()) {
        g_staticServerThread.join();
    }

    std::wstring backendPidPath = g_workDir + L"\\backend.pid";
    std::wstring frontendPidPath = g_workDir + L"\\frontend.pid";

    if (g_hBackendProcess != NULL || g_backendPid != 0) {
        std::wcout << L"  Stopping C++ backend engine...\n";
        terminateChild(g_hBackendProcess, g_backendPid, backendPidPath);
    }

    if (g_hFrontendProcess != NULL || g_frontendPid != 0) {
        std::wcout << L"  Stopping UI server...\n";
        terminateChild(g_hFrontendProcess, g_frontendPid, frontendPidPath);
    }

    std::wcout << L"Shutdown completed cleanly.\n";
}

BOOL WINAPI ConsoleCtrlHandler(DWORD ctrlType) {
    switch (ctrlType) {
    case CTRL_C_EVENT:
    case CTRL_BREAK_EVENT:
    case CTRL_CLOSE_EVENT:
    case CTRL_LOGOFF_EVENT:
    case CTRL_SHUTDOWN_EVENT:
        performCleanup();
        return TRUE;
    default:
        return FALSE;
    }
}

// Check if a TCP port is actively listening on localhost
bool isPortInUse(int port) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) {
        return false;
    }

    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<u_short>(port));
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    u_long mode = 1;
    ioctlsocket(s, FIONBIO, &mode);

    connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    fd_set writeSet;
    FD_ZERO(&writeSet);
    FD_SET(s, &writeSet);

    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 250000; // 250ms

    int selectRes = select(0, NULL, &writeSet, NULL, &tv);
    closesocket(s);

    return (selectRes > 0);
}

// Check HTTP health endpoint with simple GET request
bool probeHttpHealth(int port, const std::string& path) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;

    sockaddr_in addr;
    ZeroMemory(&addr, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<u_short>(port));
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        closesocket(s);
        return false;
    }

    std::string request = "GET " + path + " HTTP/1.1\r\nHost: 127.0.0.1:" + std::to_string(port) + "\r\nConnection: close\r\n\r\n";
    send(s, request.c_str(), static_cast<int>(request.length()), 0);

    char buf[512];
    ZeroMemory(buf, sizeof(buf));
    int bytesRecv = recv(s, buf, sizeof(buf) - 1, 0);
    closesocket(s);

    if (bytesRecv > 0) {
        std::string resp(buf);
        if (resp.find("200 OK") != std::string::npos || resp.find("\"status\":\"ok\"") != std::string::npos) {
            return true;
        }
    }
    return false;
}

// MIME type resolver
std::string getMimeType(const std::wstring& path) {
    size_t dotPos = path.find_last_of(L'.');
    if (dotPos == std::wstring::npos) return "application/octet-stream";
    std::wstring ext = path.substr(dotPos);
    for (auto& c : ext) c = towlower(c);
    if (ext == L".html" || ext == L".htm") return "text/html; charset=utf-8";
    if (ext == L".js" || ext == L".mjs") return "application/javascript; charset=utf-8";
    if (ext == L".css") return "text/css; charset=utf-8";
    if (ext == L".json") return "application/json; charset=utf-8";
    if (ext == L".svg") return "image/svg+xml";
    if (ext == L".png") return "image/png";
    if (ext == L".jpg" || ext == L".jpeg") return "image/jpeg";
    if (ext == L".ico") return "image/x-icon";
    if (ext == L".stl") return "text/plain";
    if (ext == L".csv") return "text/csv; charset=utf-8";
    return "application/octet-stream";
}

// Native C++ static HTTP server running on standard port (5173)
void runNativeStaticServer(int port, const std::wstring& distDir) {
    g_staticServerSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (g_staticServerSocket == INVALID_SOCKET) return;

    int opt = 1;
    setsockopt(g_staticServerSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in serverAddr;
    ZeroMemory(&serverAddr, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(static_cast<u_short>(port));
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (bind(g_staticServerSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) != 0) {
        closesocket(g_staticServerSocket);
        g_staticServerSocket = INVALID_SOCKET;
        return;
    }

    if (listen(g_staticServerSocket, SOMAXCONN) != 0) {
        closesocket(g_staticServerSocket);
        g_staticServerSocket = INVALID_SOCKET;
        return;
    }

    while (!g_shuttingDown.load()) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(g_staticServerSocket, &readSet);

        timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 200000; // 200ms check for shutdown

        int sel = select(0, &readSet, NULL, NULL, &tv);
        if (sel <= 0) continue;

        sockaddr_in clientAddr;
        int clientLen = sizeof(clientAddr);
        SOCKET clientSock = accept(g_staticServerSocket, (sockaddr*)&clientAddr, &clientLen);
        if (clientSock == INVALID_SOCKET) continue;

        char reqBuf[4096];
        int bytesRead = recv(clientSock, reqBuf, sizeof(reqBuf) - 1, 0);
        if (bytesRead <= 0) {
            closesocket(clientSock);
            continue;
        }
        reqBuf[bytesRead] = '\0';

        std::string reqStr(reqBuf);
        std::string method, urlPath;
        std::istringstream reqStream(reqStr);
        reqStream >> method >> urlPath;

        size_t qPos = urlPath.find('?');
        if (qPos != std::string::npos) {
            urlPath = urlPath.substr(0, qPos);
        }

        if (urlPath.empty() || urlPath == "/") {
            urlPath = "/index.html";
        }

        // Prevent path traversal
        if (urlPath.find("..") != std::string::npos) {
            std::string resp = "HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
            send(clientSock, resp.c_str(), (int)resp.size(), 0);
            closesocket(clientSock);
            continue;
        }

        std::wstring relW;
        for (char c : urlPath) {
            if (c == '/') relW += L'\\';
            else relW += (wchar_t)c;
        }
        while (!relW.empty() && relW[0] == L'\\') {
            relW = relW.substr(1);
        }

        std::wstring targetFile = distDir + L"\\" + relW;
        if (!PathFileExistsW(targetFile.c_str())) {
            // SPA fallback: virtual client-side routes serve index.html
            targetFile = distDir + L"\\index.html";
        }

        std::ifstream file(targetFile.c_str(), std::ios::binary);
        if (file.is_open()) {
            file.seekg(0, std::ios::end);
            size_t fileSize = file.tellg();
            file.seekg(0, std::ios::beg);

            std::vector<char> fileData(fileSize);
            if (fileSize > 0) {
                file.read(fileData.data(), fileSize);
            }
            file.close();

            std::string mime = getMimeType(targetFile);
            std::ostringstream header;
            header << "HTTP/1.1 200 OK\r\n"
                   << "Content-Type: " << mime << "\r\n"
                   << "Content-Length: " << fileSize << "\r\n"
                   << "Access-Control-Allow-Origin: *\r\n"
                   << "Connection: close\r\n\r\n";
            std::string headerStr = header.str();

            send(clientSock, headerStr.c_str(), (int)headerStr.size(), 0);
            if (fileSize > 0) {
                size_t totalSent = 0;
                while (totalSent < fileSize) {
                    int toSend = (int)std::min<size_t>(fileSize - totalSent, 65536);
                    int s = send(clientSock, fileData.data() + totalSent, toSend, 0);
                    if (s <= 0) break;
                    totalSent += s;
                }
            }
        } else {
            std::string resp = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
            send(clientSock, resp.c_str(), (int)resp.size(), 0);
        }

        closesocket(clientSock);
    }

    if (g_staticServerSocket != INVALID_SOCKET) {
        closesocket(g_staticServerSocket);
        g_staticServerSocket = INVALID_SOCKET;
    }
}

// Start child process hidden without popping up extra command windows
bool spawnChildProcess(const std::wstring& applicationPath, const std::wstring& arguments,
                       const std::wstring& workingDirectory, HANDLE& outProcess, DWORD& outPid) {
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    ZeroMemory(&pi, sizeof(pi));

    std::wstring cmdLine = L"\"" + applicationPath + L"\" " + arguments;
    std::vector<wchar_t> cmdVec(cmdLine.begin(), cmdLine.end());
    cmdVec.push_back(L'\0');

    BOOL success = CreateProcessW(
        NULL,
        cmdVec.data(),
        NULL,
        NULL,
        FALSE,
        CREATE_NO_WINDOW,
        NULL,
        workingDirectory.c_str(),
        &si,
        &pi
    );

    if (success) {
        outProcess = pi.hProcess;
        outPid = pi.dwProcessId;
        CloseHandle(pi.hThread);
        return true;
    }
    return false;
}

// Resolve file existence relative to potential directories
std::wstring resolveFile(const std::wstring& baseDir, const std::wstring& relPath) {
    std::wstring p1 = baseDir + L"\\" + relPath;
    if (PathFileExistsW(p1.c_str())) return p1;

    std::wstring p2 = baseDir + L"\\release\\UnifiedEngineeringWorkbench_Windows_x64\\" + relPath;
    if (PathFileExistsW(p2.c_str())) return p2;

    std::wstring p3 = baseDir + L"\\..\\" + relPath;
    if (PathFileExistsW(p3.c_str())) return p3;

    return L"";
}

int main(int argc, char* argv[]) {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "[ERROR] WinSock initialization failed.\n";
        return 1;
    }

    SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);

    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    PathRemoveFileSpecW(exePath);
    g_workDir = exePath;

    bool headless = false;
    bool stopRequested = false;
    bool statusRequested = false;
    int backendPort = 8080;
    int frontendPort = 5173;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--headless" || arg == "--no-browser") {
            headless = true;
        } else if (arg == "--stop" || arg == "--kill") {
            stopRequested = true;
        } else if (arg == "--status") {
            statusRequested = true;
        } else if (arg == "--port" && i + 1 < argc) {
            backendPort = std::stoi(argv[++i]);
        } else if (arg == "--ui-port" && i + 1 < argc) {
            frontendPort = std::stoi(argv[++i]);
        }
    }

    const char* envTestMode = getenv("WORKBENCH_TEST_MODE");
    if (envTestMode && std::string(envTestMode) == "1") {
        headless = true;
    }

    if (stopRequested) {
        std::wcout << L"[Launch.exe] Stopping running Unified Engineering Workbench instances...\n";
        std::wstring backendPidPath = g_workDir + L"\\backend.pid";
        std::wstring frontendPidPath = g_workDir + L"\\frontend.pid";

        std::ifstream bf(backendPidPath.c_str());
        if (bf.is_open()) {
            DWORD pid = 0;
            if (bf >> pid && pid != 0 && pid != GetCurrentProcessId()) {
                HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
                if (h) {
                    TerminateProcess(h, 0);
                    CloseHandle(h);
                    std::wcout << L"  Terminated backend process PID " << pid << L"\n";
                }
            }
            bf.close();
            DeleteFileW(backendPidPath.c_str());
        }

        std::ifstream ff(frontendPidPath.c_str());
        if (ff.is_open()) {
            DWORD pid = 0;
            if (ff >> pid && pid != 0 && pid != GetCurrentProcessId()) {
                HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
                if (h) {
                    TerminateProcess(h, 0);
                    CloseHandle(h);
                    std::wcout << L"  Terminated frontend process PID " << pid << L"\n";
                }
            }
            ff.close();
            DeleteFileW(frontendPidPath.c_str());
        }
        WSACleanup();
        return 0;
    }

    if (statusRequested) {
        bool bActive = isPortInUse(backendPort);
        bool fActive = isPortInUse(frontendPort);
        std::cout << "Backend Port " << backendPort << ": " << (bActive ? "ACTIVE" : "OFFLINE") << "\n";
        std::cout << "Frontend Port " << frontendPort << ": " << (fActive ? "ACTIVE" : "OFFLINE") << "\n";
        WSACleanup();
        return 0;
    }

    std::wcout << L"============================================================================\n";
    std::wcout << L"       UNIFIED ENGINEERING WORKBENCH - STANDALONE LAUNCHER (Launch.exe)      \n";
    std::wcout << L"       PASS Science Works R&D Internship 2026-2027                          \n";
    std::wcout << L"============================================================================\n\n";

    // 1. Locate required assets
    std::wcout << L"[1/4] Verifying Standalone Package Files...\n";
    std::wstring backendExe = resolveFile(g_workDir, L"workbench_backend.exe");
    if (backendExe.empty()) {
        backendExe = resolveFile(g_workDir, L"backend\\workbench_backend.exe");
    }
    if (backendExe.empty()) {
        backendExe = resolveFile(g_workDir, L"build_clean\\backend\\workbench_backend.exe");
    }

    std::wstring distIndex = resolveFile(g_workDir, L"dist\\index.html");
    if (distIndex.empty()) {
        distIndex = resolveFile(g_workDir, L"frontend\\dist\\index.html");
    }

    std::wstring serveScript = resolveFile(g_workDir, L"serve_static.ps1");
    if (serveScript.empty()) {
        serveScript = resolveFile(g_workDir, L"packaging\\windows\\serve_static.ps1");
    }

    if (backendExe.empty()) {
        std::wcerr << L"[ERROR] workbench_backend.exe not found!\n";
        std::wcerr << L"Please ensure the package was extracted completely.\n";
        WSACleanup();
        return 1;
    }
    std::wcout << L"    Found C++ backend executable: " << backendExe << L"\n";

    if (distIndex.empty()) {
        std::wcerr << L"[ERROR] Production frontend assets (dist\\index.html) not found!\n";
        WSACleanup();
        return 1;
    }
    std::wcout << L"    Found production UI assets:   " << distIndex << L"\n";

    wchar_t distDir[MAX_PATH];
    wcscpy_s(distDir, distIndex.c_str());
    PathRemoveFileSpecW(distDir);

    wchar_t backendDir[MAX_PATH];
    wcscpy_s(backendDir, backendExe.c_str());
    PathRemoveFileSpecW(backendDir);

    // 2. Inspect Ports and Start Processes
    std::wcout << L"\n[2/4] Inspecting Port Status (Backend: " << backendPort << L", Frontend: " << frontendPort << L")...\n";

    bool backendAlreadyActive = isPortInUse(backendPort);
    if (!backendAlreadyActive) {
        std::wcout << L"    Port " << backendPort << L" is available. Starting native C++ backend engine...\n";
        std::wstring backendArgs = std::to_wstring(backendPort);
        if (spawnChildProcess(backendExe, backendArgs, backendDir, g_hBackendProcess, g_backendPid)) {
            std::wstring pidPath = g_workDir + L"\\backend.pid";
            std::ofstream pf(pidPath.c_str());
            if (pf.is_open()) {
                pf << g_backendPid;
                pf.close();
            }
            std::wcout << L"    C++ backend process started (PID: " << g_backendPid << L")\n";
        } else {
            std::wcerr << L"    [ERROR] Failed to spawn backend process! Error code: " << GetLastError() << L"\n";
        }
    } else {
        std::wcout << L"    [NOTE] Port " << backendPort << L" is already active. Reusing active engine.\n";
    }

    bool frontendAlreadyActive = isPortInUse(frontendPort);
    if (!frontendAlreadyActive) {
        std::wcout << L"    Port " << frontendPort << L" is available. Starting native C++ static UI server...\n";
        g_staticServerThread = std::thread(runNativeStaticServer, frontendPort, std::wstring(distDir));
        std::this_thread::sleep_for(std::chrono::milliseconds(250));

        if (isPortInUse(frontendPort)) {
            g_frontendPid = GetCurrentProcessId();
            std::wstring pidPath = g_workDir + L"\\frontend.pid";
            std::ofstream pf(pidPath.c_str());
            if (pf.is_open()) {
                pf << g_frontendPid;
                pf.close();
            }
            std::wcout << L"    Native C++ static UI server is ONLINE on port " << frontendPort << L" (PID: " << g_frontendPid << L")\n";
        } else {
            // Fallback to serve_static.ps1 if native bind was prevented
            std::wcout << L"    [FALLBACK] Starting static UI server via PowerShell...\n";
            std::wstring psExe = L"powershell.exe";
            std::wstring psArgs = L"-NoProfile -ExecutionPolicy Bypass -File \"" + serveScript +
                                  L"\" -DistPath \"" + distDir + L"\" -Port " + std::to_wstring(frontendPort);

            if (spawnChildProcess(psExe, psArgs, g_workDir, g_hFrontendProcess, g_frontendPid)) {
                std::wstring pidPath = g_workDir + L"\\frontend.pid";
                std::ofstream pf(pidPath.c_str());
                if (pf.is_open()) {
                    pf << g_frontendPid;
                    pf.close();
                }
                std::wcout << L"    Static UI server started via PowerShell (PID: " << g_frontendPid << L")\n";
            } else {
                std::wcerr << L"    [ERROR] Failed to spawn static UI server! Error code: " << GetLastError() << L"\n";
            }
        }
    } else {
        std::wcout << L"    [NOTE] Port " << frontendPort << L" is already active. Reusing active UI server.\n";
    }

    // 3. Verify System Readiness
    std::wcout << L"\n[3/4] Verifying System Readiness...\n";
    bool backendReady = false;
    for (int attempt = 0; attempt < 15; ++attempt) {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        if (probeHttpHealth(backendPort, "/api/health")) {
            backendReady = true;
            break;
        }
    }

    if (backendReady) {
        std::wcout << L"    C++ Backend REST API is ONLINE at http://127.0.0.1:" << backendPort << L"\n";
    } else {
        std::wcout << L"    [NOTE] Backend health probe did not respond within 4.5s (may still be initializing).\n";
    }

    // 4. Launch Web Browser
    std::wcout << L"\n[4/4] Launching Web Interface...\n";
    std::this_thread::sleep_for(std::chrono::milliseconds(400));
    std::wstring uiUrl = L"http://127.0.0.1:" + std::to_wstring(frontendPort);

    if (!headless) {
        HINSTANCE hInst = ShellExecuteW(NULL, L"open", uiUrl.c_str(), NULL, NULL, SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR>(hInst) > 32) {
            std::wcout << L"    Opened default browser at " << uiUrl << L"\n";
        } else {
            std::wcout << L"    ShellExecute returned " << reinterpret_cast<INT_PTR>(hInst) << L". Please open " << uiUrl << L" manually.\n";
        }
    } else {
        std::wcout << L"    [HEADLESS / TEST MODE] Skipping browser window launch.\n";
    }

    std::wcout << L"\n============================================================================\n";
    std::wcout << L"  UNIFIED ENGINEERING WORKBENCH IS NOW ACTIVE:\n";
    std::wcout << L"    - User Interface: http://127.0.0.1:" << frontendPort << L"\n";
    std::wcout << L"    - C++ REST API:   http://127.0.0.1:" << backendPort << L"\n\n";
    std::wcout << L"  Tasks Available:\n";
    std::wcout << L"    [Task A] Architecture, Diagnostics & Health Monitoring\n";
    std::wcout << L"    [Task B] ASCII STL & ANSYS Temperature Field Visualizer\n";
    std::wcout << L"    [Task C] 1D Steady-State Thermal FEM Solver vs Analytical Solution\n";
    std::wcout << L"    [Task D] Multicore CPU Parallel Benchmark Scaling & Hardware Info\n";
    std::wcout << L"    [Task E] Embedded System Adapter, Mock Telemetry & Fault Injection\n";
    std::wcout << L"    [Task F] Native Scalar Backpropagation Neural Engine\n";
    std::wcout << L"============================================================================\n";

    const char* envHold = getenv("WORKBENCH_TEST_HOLD_SECONDS");
    if (envTestMode && std::string(envTestMode) == "1") {
        int holdSec = envHold ? std::stoi(envHold) : 2;
        std::wcout << L"  [AUTOMATED TEST MODE] Holding workbench active for " << holdSec << L" seconds...\n";
        std::this_thread::sleep_for(std::chrono::seconds(holdSec));
    } else {
        std::wcout << L"  Press any key or Ctrl+C to cleanly shutdown the Workbench...\n";
        _getch();
    }

    performCleanup();
    WSACleanup();
    return 0;
}
