// ============================================================================
// Unified Engineering Workbench - Lightweight C++17 HTTP Server Header
// 
// License: MIT License
// Description: A header-only, lightweight HTTP server implementation designed
//              for local IPC between the React frontend and C++ backend.
//              Supports HTTP GET, POST, OPTIONS (CORS preflight), and JSON payloads.
// ============================================================================

#ifndef WORKBENCH_HTTPLIB_HPP
#define WORKBENCH_HTTPLIB_HPP

#include <iostream>
#include <string>
#include <sstream>
#include <functional>
#include <unordered_map>
#include <vector>
#include <atomic>
#include <cstring>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #ifdef _MSC_VER
        #pragma comment(lib, "ws2_32.lib")
    #endif
    using socket_t = SOCKET;
    constexpr socket_t INVALID_SOCK = INVALID_SOCKET;
    inline void close_socket(socket_t sock) { closesocket(sock); }
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    using socket_t = int;
    constexpr socket_t INVALID_SOCK = -1;
    inline void close_socket(socket_t sock) { ::close(sock); }
#endif

namespace workbench {
namespace http {

struct Request {
    std::string method;
    std::string path;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
};

struct Response {
    int status = 200;
    std::unordered_map<std::string, std::string> headers;
    std::string body;

    void set_content(const std::string& content, const std::string& content_type) {
        body = content;
        headers["Content-Type"] = content_type;
    }
};

using Handler = std::function<void(const Request&, Response&)>;

class Server {
public:
    Server() : is_running_(false), server_fd_(INVALID_SOCK) {
#ifdef _WIN32
        WSADATA wsa_data;
        int result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
        if (result != 0) {
            std::cerr << "[HTTP Server] Error: WSAStartup failed with code " << result << "\n";
        }
#endif
    }

    ~Server() {
        stop();
#ifdef _WIN32
        WSACleanup();
#endif
    }

    void Get(const std::string& path, Handler handler) {
        get_routes_[path] = handler;
    }

    void Post(const std::string& path, Handler handler) {
        post_routes_[path] = handler;
    }

    void stop() {
        is_running_ = false;
        if (server_fd_ != INVALID_SOCK) {
            close_socket(server_fd_);
            server_fd_ = INVALID_SOCK;
        }
    }

    bool listen(const std::string& host, int port) {
        server_fd_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (server_fd_ == INVALID_SOCK) {
            std::cerr << "[HTTP Server] Error: Failed to create socket.\n";
            return false;
        }

        // Allow address reuse
        int opt = 1;
#ifdef _WIN32
        setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));
#else
        setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(static_cast<uint16_t>(port));

        if (inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr) <= 0) {
            std::cerr << "[HTTP Server] Error: Invalid address: " << host << "\n";
            close_socket(server_fd_);
            server_fd_ = INVALID_SOCK;
            return false;
        }

        if (bind(server_fd_, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) != 0) {
#ifdef _WIN32
            int err = WSAGetLastError();
            std::cerr << "[HTTP Server] Error: Bind failed on " << host << ":" << port << " with WSA error " << err << std::endl;
#else
            std::cerr << "[HTTP Server] Error: Bind failed on " << host << ":" << port << std::endl;
#endif
            close_socket(server_fd_);
            server_fd_ = INVALID_SOCK;
            return false;
        }

        if (::listen(server_fd_, 16) != 0) {
            std::cerr << "[HTTP Server] Error: Listen failed." << std::endl;
            close_socket(server_fd_);
            server_fd_ = INVALID_SOCK;
            return false;
        }

        is_running_ = true;
        std::cout << "[HTTP Server] Listening on http://" << host << ":" << port << std::endl;

        while (is_running_) {
            // Use select with timeout so we can exit cleanly on stop()
            fd_set read_fds;
            FD_ZERO(&read_fds);
            FD_SET(server_fd_, &read_fds);

            timeval timeout{};
            timeout.tv_sec = 1;
            timeout.tv_usec = 0;

            int select_res = select(static_cast<int>(server_fd_ + 1), &read_fds, nullptr, nullptr, &timeout);
            if (select_res < 0) {
                if (!is_running_) break;
                continue;
            }
            if (select_res == 0) {
                // Timeout, check is_running_ and continue
                continue;
            }

            sockaddr_in client_addr{};
            socklen_t client_len = sizeof(client_addr);
            socket_t client_fd = accept(server_fd_, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
            if (client_fd == INVALID_SOCK) {
                if (!is_running_) break;
                continue;
            }

            handle_client(client_fd);
            close_socket(client_fd);
        }

        return true;
    }

private:
    void handle_client(socket_t client_fd) {
        char buffer[4096];
        int bytes_read = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (bytes_read <= 0) {
            return;
        }
        buffer[bytes_read] = '\0';

        std::string raw_request(buffer, bytes_read);
        Request req;
        if (!parse_request(raw_request, req)) {
            Response err_res;
            err_res.status = 400;
            err_res.set_content("{\"error\":\"Bad Request\"}", "application/json");
            send_response(client_fd, err_res);
            return;
        }

        Response res;
        // Default CORS headers for all responses
        res.headers["Access-Control-Allow-Origin"] = "*";
        res.headers["Access-Control-Allow-Methods"] = "GET, POST, OPTIONS";
        res.headers["Access-Control-Allow-Headers"] = "Content-Type, Authorization";

        // Handle OPTIONS preflight request
        if (req.method == "OPTIONS") {
            res.status = 200;
            res.set_content("", "text/plain");
            send_response(client_fd, res);
            return;
        }

        if (req.method == "GET") {
            auto it = get_routes_.find(req.path);
            if (it != get_routes_.end()) {
                it->second(req, res);
            } else {
                res.status = 404;
                res.set_content("{\"error\":\"Endpoint not found\"}", "application/json");
            }
        } else if (req.method == "POST") {
            auto it = post_routes_.find(req.path);
            if (it != post_routes_.end()) {
                it->second(req, res);
            } else {
                res.status = 404;
                res.set_content("{\"error\":\"Endpoint not found\"}", "application/json");
            }
        } else {
            res.status = 405;
            res.set_content("{\"error\":\"Method Not Allowed\"}", "application/json");
        }

        send_response(client_fd, res);
    }

    bool parse_request(const std::string& raw, Request& req) {
        std::istringstream stream(raw);
        std::string line;
        if (!std::getline(stream, line)) {
            return false;
        }

        // Strip trailing \r if present
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        std::istringstream line_stream(line);
        std::string http_version;
        if (!(line_stream >> req.method >> req.path >> http_version)) {
            return false;
        }

        // Parse headers
        while (std::getline(stream, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty()) {
                // End of headers, remainder is body
                break;
            }
            size_t colon_pos = line.find(':');
            if (colon_pos != std::string::npos) {
                std::string header_name = line.substr(0, colon_pos);
                std::string header_value = line.substr(colon_pos + 1);
                // Trim leading whitespace
                size_t first_non_ws = header_value.find_first_not_of(" \t");
                if (first_non_ws != std::string::npos) {
                    header_value = header_value.substr(first_non_ws);
                }
                req.headers[header_name] = header_value;
            }
        }

        // Body
        std::string body_content;
        while (std::getline(stream, line)) {
            body_content += line + "\n";
        }
        if (!body_content.empty() && body_content.back() == '\n') {
            body_content.pop_back();
        }
        req.body = body_content;

        return true;
    }

    void send_response(socket_t client_fd, const Response& res) {
        std::ostringstream response_stream;
        std::string status_text = "OK";
        if (res.status == 400) status_text = "Bad Request";
        else if (res.status == 404) status_text = "Not Found";
        else if (res.status == 405) status_text = "Method Not Allowed";
        else if (res.status == 500) status_text = "Internal Server Error";

        response_stream << "HTTP/1.1 " << res.status << " " << status_text << "\r\n";
        for (const auto& header : res.headers) {
            response_stream << header.first << ": " << header.second << "\r\n";
        }
        response_stream << "Content-Length: " << res.body.size() << "\r\n";
        response_stream << "Connection: close\r\n";
        response_stream << "\r\n";
        response_stream << res.body;

        std::string response_str = response_stream.str();
        send(client_fd, response_str.c_str(), static_cast<int>(response_str.size()), 0);
    }

    std::atomic<bool> is_running_;
    socket_t server_fd_;
    std::unordered_map<std::string, Handler> get_routes_;
    std::unordered_map<std::string, Handler> post_routes_;
};

} // namespace http
} // namespace workbench

#endif // WORKBENCH_HTTPLIB_HPP
