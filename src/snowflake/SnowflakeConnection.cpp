#include "SnowflakeConnection.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#include <sstream>
#include <thread>
#include <chrono>
#include <stdexcept>
#include <regex>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "shell32.lib")

namespace {
    // Configuration - these should be set in Snowflake console
    constexpr const char* SNOWFLAKE_ACCOUNT = "xy12345";  // Replace with your account
    constexpr const char* SNOWFLAKE_WAREHOUSE = "COMPUTE_WH";
    constexpr const char* SNOWFLAKE_DATABASE = "DEMO_DB";
    constexpr int CALLBACK_PORT = 8080;
    constexpr const char* LOCALHOST = "localhost";
}

SnowflakeConnection::SnowflakeConnection()
    : account_(SNOWFLAKE_ACCOUNT),
      warehouse_(SNOWFLAKE_WAREHOUSE),
      database_(SNOWFLAKE_DATABASE),
      callback_port_(CALLBACK_PORT) {
}

SnowflakeConnection::~SnowflakeConnection() {
    if (callback_server_handle_) {
        StopCallbackServer();
    }
}

bool SnowflakeConnection::Connect() {
    try {
        // Initialize Winsock
        WSADATA wsa_data;
        int wsa_result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
        if (wsa_result != 0) {
            throw std::runtime_error("WSAStartup failed");
        }

        // Start local callback server for OAuth
        if (!StartCallbackServer()) {
            throw std::runtime_error("Failed to start callback server");
        }

        // Launch browser for authentication
        if (!LaunchBrowserAuth()) {
            throw std::runtime_error("Failed to launch browser");
        }

        // Wait for auth callback (1 minute timeout)
        std::string token = WaitForAuthCallback(60);
        if (token.empty()) {
            throw std::runtime_error("No auth token received - connection cancelled");
        }

        session_token_ = token;
        connected_ = true;

        // Parse user info from token or set defaults
        user_ = "authenticated_user@company.com";

        WSACleanup();
        return true;

    } catch (const std::exception& e) {
        WSACleanup();
        return false;
    }
}

bool SnowflakeConnection::LaunchBrowserAuth() {
    // Build Snowflake authentication URL
    // Note: This is a simplified example - real implementation requires OAuth setup
    std::string auth_url = "https://" + account_ + ".snowflakecomputing.com/oauth/authorize"
        "?response_type=code"
        "&client_id=YOUR_CLIENT_ID"  // Set in Snowflake
        "&redirect_uri=http://" + std::string(LOCALHOST) + ":" +
        std::to_string(callback_port_) + "/callback"
        "&scope=session:role";

    // Open browser
    HINSTANCE result = ShellExecuteA(
        NULL,
        "open",
        auth_url.c_str(),
        NULL,
        NULL,
        SW_SHOW
    );

    return reinterpret_cast<intptr_t>(result) > 32;
}

bool SnowflakeConnection::StartCallbackServer() {
    // Create a socket to listen for callback
    SOCKET listen_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_socket == INVALID_SOCKET) {
        return false;
    }

    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(callback_port_);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr.s_addr);

    if (bind(listen_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        closesocket(listen_socket);
        return false;
    }

    if (listen(listen_socket, 1) == SOCKET_ERROR) {
        closesocket(listen_socket);
        return false;
    }

    callback_server_handle_ = reinterpret_cast<void*>(listen_socket);
    return true;
}

void SnowflakeConnection::StopCallbackServer() {
    if (callback_server_handle_) {
        SOCKET socket = reinterpret_cast<SOCKET>(callback_server_handle_);
        closesocket(socket);
        callback_server_handle_ = nullptr;
    }
}

std::string SnowflakeConnection::WaitForAuthCallback(int timeout_seconds) {
    SOCKET listen_socket = reinterpret_cast<SOCKET>(callback_server_handle_);
    if (listen_socket == INVALID_SOCKET) {
        return "";
    }

    // Set socket timeout
    u_long mode = 1;  // non-blocking
    ioctlsocket(listen_socket, FIONBIO, &mode);

    auto start_time = std::chrono::high_resolution_clock::now();

    while (true) {
        auto now = std::chrono::high_resolution_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - start_time).count();

        if (elapsed > timeout_seconds) {
            return "";  // Timeout
        }

        SOCKET client_socket = accept(listen_socket, NULL, NULL);
        if (client_socket == INVALID_SOCKET) {
            // No connection yet, sleep and retry
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        // Receive HTTP request
        char buffer[2048] = {};
        int recv_result = recv(client_socket, buffer, sizeof(buffer) - 1, 0);

        if (recv_result > 0) {
            // Parse for auth code or token
            std::string request(buffer, recv_result);
            std::smatch match;

            // Look for code= parameter in callback
            if (std::regex_search(request, match, std::regex(R"(code=([a-zA-Z0-9._-]+))"))) {
                std::string auth_code = match[1];

                // Send success response
                const char* response = 
                    "HTTP/1.1 200 OK\r\n"
                    "Content-Type: text/html\r\n"
                    "Content-Length: 131\r\n"
                    "\r\n"
                    "<html><body><h1>Success!</h1>"
                    "<p>You have been authenticated with Snowflake.</p>"
                    "<p>You can close this window and return to Genji Monogatari.</p>"
                    "</body></html>";

                send(client_socket, response, static_cast<int>(strlen(response)), 0);
                closesocket(client_socket);

                // In real implementation, exchange auth_code for session token
                // For now, return the code as token (simplified)
                return auth_code;
            }

            // Send error response
            const char* error_response =
                "HTTP/1.1 400 Bad Request\r\n"
                "Content-Type: text/html\r\n"
                "Content-Length: 51\r\n"
                "\r\n"
                "<html><body><h1>Error</h1><p>Invalid callback</p></body></html>";

            send(client_socket, error_response, static_cast<int>(strlen(error_response)), 0);
            closesocket(client_socket);
        } else {
            closesocket(client_socket);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return "";
}

std::string SnowflakeConnection::SendHttpRequest(
    const std::string& method,
    const std::string& url,
    const std::string& body,
    const std::string& content_type) {
    
    HINTERNET h_session = WinHttpOpen(
        L"Genji-Monogatari/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );

    if (!h_session) {
        throw std::runtime_error("WinHttpOpen failed");
    }

    // Parse URL
    URL_COMPONENTS url_components = {};
    url_components.dwStructSize = sizeof(url_components);
    url_components.dwSchemeLength = static_cast<DWORD>(-1);
    url_components.dwHostNameLength = static_cast<DWORD>(-1);
    url_components.dwUrlPathLength = static_cast<DWORD>(-1);
    url_components.dwExtraInfoLength = static_cast<DWORD>(-1);

    std::wstring wurl(url.begin(), url.end());
    if (!WinHttpCrackUrl(wurl.c_str(), static_cast<DWORD>(wurl.length()), 0, &url_components)) {
        WinHttpCloseHandle(h_session);
        throw std::runtime_error("WinHttpCrackUrl failed");
    }

    // Connect
    HINTERNET h_connect = WinHttpConnect(
        h_session,
        url_components.lpszHostName,
        url_components.nPort,
        0
    );

    if (!h_connect) {
        WinHttpCloseHandle(h_session);
        throw std::runtime_error("WinHttpConnect failed");
    }

    // Create request
    DWORD flags = (url_components.nScheme == INTERNET_SCHEME_HTTPS) ?
        WINHTTP_FLAG_SECURE : 0;

    std::wstring wmethod(method.begin(), method.end());
    std::wstring wpath(url_components.lpszUrlPath,
        url_components.lpszUrlPath + url_components.dwUrlPathLength);

    HINTERNET h_request = WinHttpOpenRequest(
        h_connect,
        wmethod.c_str(),
        wpath.c_str(),
        NULL,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        flags
    );

    if (!h_request) {
        WinHttpCloseHandle(h_connect);
        WinHttpCloseHandle(h_session);
        throw std::runtime_error("WinHttpOpenRequest failed");
    }

    // Send request
    BOOL result = WinHttpSendRequest(
        h_request,
        WINHTTP_NO_ADDITIONAL_HEADERS,
        0,
        body.empty() ? WINHTTP_NO_REQUEST_BODY : const_cast<char*>(body.c_str()),
        body.empty() ? 0 : static_cast<DWORD>(body.length()),
        body.empty() ? 0 : static_cast<DWORD>(body.length()),
        0
    );

    if (!result) {
        WinHttpCloseHandle(h_request);
        WinHttpCloseHandle(h_connect);
        WinHttpCloseHandle(h_session);
        throw std::runtime_error("WinHttpSendRequest failed");
    }

    // Receive response
    if (!WinHttpReceiveResponse(h_request, NULL)) {
        WinHttpCloseHandle(h_request);
        WinHttpCloseHandle(h_connect);
        WinHttpCloseHandle(h_session);
        throw std::runtime_error("WinHttpReceiveResponse failed");
    }

    // Read response body
    std::string response_body;
    DWORD bytes_available = 0;

    while (WinHttpQueryDataAvailable(h_request, &bytes_available) && bytes_available > 0) {
        std::vector<char> buffer(bytes_available + 1, 0);
        DWORD bytes_read = 0;

        if (WinHttpReadData(h_request, buffer.data(), bytes_available, &bytes_read)) {
            response_body.append(buffer.data(), bytes_read);
        }
    }

    WinHttpCloseHandle(h_request);
    WinHttpCloseHandle(h_connect);
    WinHttpCloseHandle(h_session);

    return response_body;
}
