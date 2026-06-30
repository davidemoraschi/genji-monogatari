#pragma once

#include <string>

class SnowflakeConnection {
public:
    SnowflakeConnection();
    ~SnowflakeConnection();

    // Initiate connection with ExternalBrowser auth
    bool Connect();

    // Get connection details
    const std::string& GetAccountName() const { return account_; }
    const std::string& GetUserName() const { return user_; }
    const std::string& GetWarehouseName() const { return warehouse_; }
    bool IsConnected() const { return connected_; }

private:
    // Launch browser for authentication
    bool LaunchBrowserAuth();

    // Start local callback server to receive auth token
    bool StartCallbackServer();

    // Stop callback server
    void StopCallbackServer();

    // Wait for browser callback with auth token
    std::string WaitForAuthCallback(int timeout_seconds = 60);

    // Send HTTP request using WinHTTP
    static std::string SendHttpRequest(
        const std::string& method,
        const std::string& url,
        const std::string& body = "",
        const std::string& content_type = "application/json"
    );

    std::string account_;
    std::string user_;
    std::string warehouse_;
    std::string database_;
    std::string session_token_;
    bool connected_ = false;

    // Local server for OAuth callback
    int callback_port_ = 0;
    void* callback_server_handle_ = nullptr;
};
