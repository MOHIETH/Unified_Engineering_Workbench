// ============================================================================
// Unified Engineering Workbench - Backend Server Entry Point
// 
// Purpose: Minimal C++17 backend exposing local HTTP endpoints for the React UI.
// ============================================================================

#include "httplib.hpp"
#include <iostream>
#include <csignal>
#include <memory>

static std::unique_ptr<workbench::http::Server> g_server;

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\n[Backend] Shutdown signal received. Stopping server...\n";
        if (g_server) {
            g_server->stop();
        }
    }
}

int main(int argc, char* argv[]) {
    // Port can optionally be passed as the first command line argument
    int port = 8080;
    if (argc > 1) {
        try {
            port = std::stoi(argv[1]);
        } catch (...) {
            std::cerr << "[Backend] Warning: Invalid port argument. Defaulting to 8080.\n";
        }
    }

    std::cout << "========================================================\n";
    std::cout << "   Unified Engineering Workbench - C++17 Core Engine     \n";
    std::cout << "========================================================" << std::endl;
    std::cout << "[Backend] Initializing C++ backend engine..." << std::endl;
    std::cout << "[Backend] C++ Standard Version: " << __cplusplus << std::endl;

    g_server = std::make_unique<workbench::http::Server>();

    // Register signal handlers for clean exit on Ctrl+C
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    // Health Check Endpoint: GET /api/health
    g_server->Get("/api/health", [](const workbench::http::Request& /*req*/, workbench::http::Response& res) {
        std::cout << "[Backend] Handling GET /api/health request" << std::endl;
        std::string json_body = 
            "{\n"
            "  \"status\": \"ok\",\n"
            "  \"service\": \"Unified Engineering Workbench Backend\",\n"
            "  \"version\": \"0.1.0\",\n"
            "  \"cpp_standard\": " + std::to_string(__cplusplus) + ",\n"
            "  \"compiler\": \"GCC " + std::to_string(__GNUC__) + "." + std::to_string(__GNUC_MINOR__) + "." + std::to_string(__GNUC_PATCHLEVEL__) + "\"\n"
            "}";

        res.status = 200;
        res.set_content(json_body, "application/json");
    });

    std::cout << "[Backend] Registered endpoint: GET /api/health" << std::endl;
    std::cout << "[Backend] Starting HTTP listener on http://127.0.0.1:" << port << std::endl;
    std::cout << "[Backend] Press Ctrl+C to terminate backend." << std::endl;

    bool success = g_server->listen("127.0.0.1", port);
    if (!success) {
        std::cerr << "[Backend] Fatal: Failed to start HTTP server on port " << port << "\n";
        return 1;
    }

    std::cout << "[Backend] Server exited cleanly.\n";
    return 0;
}
