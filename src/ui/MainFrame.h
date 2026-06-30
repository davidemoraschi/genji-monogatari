#pragma once

#include <wx/wx.h>
#include <memory>

class SnowflakeConnection;

class MainFrame : public wxFrame {
public:
    explicit MainFrame(const std::string& title);
    ~MainFrame();

private:
    void OnConnectSnowflake(wxCommandEvent& event);
    void OnClose(wxCloseEvent& event);
    void UpdateStatus(const std::string& status);

    std::unique_ptr<SnowflakeConnection> snowflake_connection_;
    wxTextCtrl* status_text_;
    wxButton* connect_button_;
    wxStaticText* status_label_;

    wxDECLARE_EVENT_TABLE();
};
