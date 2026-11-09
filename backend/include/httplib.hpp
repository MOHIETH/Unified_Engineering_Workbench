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
    std::unordered_map<std::string, std::string> params;

    std::string get_param(const std::string& name, const std::string& default_val = "") const {
        auto it = params.find(name);
        return it != params.end() ? it->second : default_val;
    }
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

    static bool is_pattern_route(const std::string& path) {
        return path.find('{') != std::string::npos || path.find(':') != std::string::npos;
    }

    static void split_path_segments(const std::string& s, std::vector<std::string>& segs) {
        size_t start = 0;
        while (start < s.size()) {
            while (start < s.size() && s[start] == '/') ++start;
            if (start >= s.size()) break;
            size_t end = s.find('/', start);
            if (end == std::string::npos) {
                segs.push_back(s.substr(start));
                break;
            } else {
                segs.push_back(s.substr(start, end - start));
                start = end + 1;
            }
        }
    }

    static bool match_route_pattern(const std::string& pattern, const std::string& path,
                                    std::unordered_map<std::string, std::string>& params) {
        std::vector<std::string> p_segs;
        std::vector<std::string> a_segs;
        split_path_segments(pattern, p_segs);
        split_path_segments(path, a_segs);

        if (p_segs.size() != a_segs.size()) {
            return false;
        }

        std::unordered_map<std::string, std::string> captured;
        for (size_t i = 0; i < p_segs.size(); ++i) {
            const auto& p = p_segs[i];
            const auto& a = a_segs[i];

            if (!p.empty() && p.front() == '{' && p.back() == '}') {
                std::string key = p.substr(1, p.size() - 2);
                captured[key] = a;
            } else if (!p.empty() && p.front() == ':') {
                std::string key = p.substr(1);
                captured[key] = a;
            } else if (p != a) {
                return false;
            }
        }

        params = std::move(captured);
        return true;
    }

    void Get(const std::string& path, Handler handler) {
        if (is_pattern_route(path)) {
            get_patterns_.push_back({path, handler});
        } else {
            get_routes_[path] = handler;
        }
    }

    void Post(const std::string& path, Handler handler) {
        if (is_pattern_route(path)) {
            post_patterns_.push_back({path, handler});
        } else {
            post_routes_[path] = handler;
        }
    }

    // Direct request dispatcher — allows in-process API testing without TCP sockets
    void handle_request(Request& req, Response& res) {
        // Default CORS headers for all responses
        res.headers["Access-Control-Allow-Origin"] = "*";
        res.headers["Access-Control-Allow-Methods"] = "GET, POST, OPTIONS";
        res.headers["Access-Control-Allow-Headers"] = "Content-Type, Authorization";

        // Handle OPTIONS preflight request
        if (req.method == "OPTIONS") {
            res.status = 200;
            res.set_content("", "text/plain");
            return;
        }

        if (req.method == "GET") {
            auto it = get_routes_.find(req.path);
            if (it != get_routes_.end()) {
                it->second(req, res);
                return;
            }
            for (const auto& entry : get_patterns_) {
                std::unordered_map<std::string, std::string> p;
                if (match_route_pattern(entry.first, req.path, p)) {
                    req.params = std::move(p);
                    entry.second(req, res);
                    return;
                }
            }
            res.status = 404;
            res.set_content("{\"status\":\"error\",\"error\":\"Endpoint not found\"}", "application/json");
        } else if (req.method == "POST") {
            auto it = post_routes_.find(req.path);
            if (it != post_routes_.end()) {
                it->second(req, res);
                return;
            }
            for (const auto& entry : post_patterns_) {
                std::unordered_map<std::string, std::string> p;
                if (match_route_pattern(entry.first, req.path, p)) {
                    req.params = std::move(p);
                    entry.second(req, res);
                    return;
                }
            }
            res.status = 404;
            res.set_content("{\"status\":\"error\",\"error\":\"Endpoint not found\"}", "application/json");
        } else {
            res.status = 405;
            res.set_content("{\"status\":\"error\",\"error\":\"Method Not Allowed\"}", "application/json");
        }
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
        // Set socket receive timeout (5 seconds) to avoid hanging
#ifdef _WIN32
        DWORD timeout_ms = 5000;
        setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms));
#else
        struct timeval tv{5, 0};
        setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&tv), sizeof(tv));
#endif

        std::string raw_request;
        char buffer[8192];
        size_t header_end_pos = std::string::npos;
        size_t content_length = 0;
        bool headers_parsed = false;

        while (true) {
            int bytes_read = recv(client_fd, buffer, sizeof(buffer), 0);
            if (bytes_read <= 0) {
                break;
            }
            raw_request.append(buffer, bytes_read);

            if (!headers_parsed) {
                header_end_pos = raw_request.find("\r\n\r\n");
                if (header_end_pos == std::string::npos) {
                    header_end_pos = raw_request.find("\n\n");
                }

                if (header_end_pos != std::string::npos) {
                    headers_parsed = true;
                    std::string headers_part = raw_request.substr(0, header_end_pos);
                    std::string lower_headers = headers_part;
                    for (char& c : lower_headers) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

                    size_t cl_pos = lower_headers.find("content-length:");
                    if (cl_pos != std::string::npos) {
                        size_t val_start = cl_pos + 15;
                        size_t line_end = headers_part.find('\n', val_start);
                        std::string cl_str = headers_part.substr(val_start, line_end - val_start);
                        try {
                            content_length = std::stoull(cl_str);
                        } catch (...) {
                            content_length = 0;
                        }
                    }

                    // Enforce maximum upload limit (25 MB)
                    if (content_length > 25 * 1024 * 1024) {
                        Response err_res;
                        err_res.status = 413;
                        err_res.headers["Access-Control-Allow-Origin"] = "*";
                        err_res.set_content("{\"status\":\"error\",\"error\":\"Payload Too Large: exceeds 25 MB limit.\"}", "application/json");
                        send_response(client_fd, err_res);
                        return;
                    }
                }
            }

            if (headers_parsed) {
                size_t delim_len = (raw_request.find("\r\n\r\n") != std::string::npos) ? 4 : 2;
                size_t body_start = header_end_pos + delim_len;
                size_t current_body_size = (raw_request.size() >= body_start) ? (raw_request.size() - body_start) : 0;
                if (current_body_size >= content_length) {
                    break;
                }
            }
        }

        if (raw_request.empty()) {
            return;
        }

        Request req;
        if (!parse_request(raw_request, req)) {
            Response err_res;
            err_res.status = 400;
            err_res.set_content("{\"error\":\"Bad Request\"}", "application/json");
            send_response(client_fd, err_res);
            return;
        }

        Response res;
        handle_request(req, res);
        send_response(client_fd, res);
    }

    bool parse_request(const std::string& raw, Request& req) {
        size_t header_end_pos = raw.find("\r\n\r\n");
        size_t delim_len = 4;
        if (header_end_pos == std::string::npos) {
            header_end_pos = raw.find("\n\n");
            delim_len = 2;
        }
        if (header_end_pos == std::string::npos) {
            return false;
        }

        std::string headers_str = raw.substr(0, header_end_pos);
        req.body = raw.substr(header_end_pos + delim_len);

        std::istringstream stream(headers_str);
        std::string line;
        if (!std::getline(stream, line)) {
            return false;
        }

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
                break;
            }
            size_t colon_pos = line.find(':');
            if (colon_pos != std::string::npos) {
                std::string header_name = line.substr(0, colon_pos);
                std::string header_value = line.substr(colon_pos + 1);
                size_t first_non_ws = header_value.find_first_not_of(" \t");
                if (first_non_ws != std::string::npos) {
                    header_value = header_value.substr(first_non_ws);
                }
                req.headers[header_name] = header_value;
            }
        }

        return true;
    }

    void send_response(socket_t client_fd, const Response& res) {
        std::ostringstream response_stream;
        std::string status_text = "OK";
        if (res.status == 400) status_text = "Bad Request";
        else if (res.status == 404) status_text = "Not Found";
        else if (res.status == 405) status_text = "Method Not Allowed";
        else if (res.status == 413) status_text = "Payload Too Large";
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
        size_t total_sent = 0;
        while (total_sent < response_str.size()) {
            int sent = send(client_fd, response_str.c_str() + total_sent,
                            static_cast<int>(response_str.size() - total_sent), 0);
            if (sent <= 0) break;
            total_sent += static_cast<size_t>(sent);
        }
    }

    std::atomic<bool> is_running_;
    socket_t server_fd_;
    std::unordered_map<std::string, Handler> get_routes_;
    std::unordered_map<std::string, Handler> post_routes_;
    std::vector<std::pair<std::string, Handler>> get_patterns_;
    std::vector<std::pair<std::string, Handler>> post_patterns_;
};

} // namespace http
} // namespace workbench

#endif // WORKBENCH_HTTPLIB_HPP
