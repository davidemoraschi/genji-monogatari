#include "MainFrame.h"
#include "snowflake/SnowflakeConnection.h"

wxBEGIN_EVENT_TABLE(MainFrame, wxFrame)
    EVT_BUTTON(wxID_ANY, MainFrame::OnConnectSnowflake)
    EVT_CLOSE(MainFrame::OnClose)
wxEND_EVENT_TABLE()

MainFrame::MainFrame(const std::string& title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxDefaultSize,
              wxDEFAULT_FRAME_STYLE),
      snowflake_connection_(std::make_unique<SnowflakeConnection>()) {
    
    // Set to fullscreen
    ShowFullScreen(true);
    SetBackgroundColour(wxColour(240, 240, 240));
    
    // Main panel
    wxPanel* panel = new wxPanel(this);
    panel->SetBackgroundColour(wxColour(240, 240, 240));
    
    // Main vertical sizer
    wxBoxSizer* main_sizer = new wxBoxSizer(wxVERTICAL);
    
    // Title
    wxStaticText* title_label = new wxStaticText(panel, wxID_ANY, 
        "Genji Monogatari - Snowflake Connection", wxDefaultPosition, wxDefaultSize);
    wxFont title_font = title_label->GetFont();
    title_font.SetPointSize(28);
    title_font.SetWeight(wxFONTWEIGHT_BOLD);
    title_label->SetFont(title_font);
    title_label->SetForegroundColour(wxColour(33, 33, 33));
    
    main_sizer->Add(title_label, 0, wxALL | wxCENTER, 40);
    
    // Spacer
    main_sizer->AddStretchSpacer();
    
    // Connect Button (large, centered)
    connect_button_ = new wxButton(panel, wxID_ANY, "Connect to Snowflake",
        wxDefaultPosition, wxSize(300, 80));
    wxFont button_font = connect_button_->GetFont();
    button_font.SetPointSize(16);
    button_font.SetWeight(wxFONTWEIGHT_BOLD);
    connect_button_->SetFont(button_font);
    connect_button_->SetBackgroundColour(wxColour(70, 130, 180));
    connect_button_->SetForegroundColour(*wxWHITE);
    
    main_sizer->Add(connect_button_, 0, wxALL | wxCENTER, 20);
    
    // Status section
    status_label_ = new wxStaticText(panel, wxID_ANY, "Status:", 
        wxDefaultPosition, wxDefaultSize);
    wxFont status_header_font = status_label_->GetFont();
    status_header_font.SetPointSize(14);
    status_header_font.SetWeight(wxFONTWEIGHT_BOLD);
    status_label_->SetFont(status_header_font);
    status_label_->SetForegroundColour(wxColour(100, 100, 100));
    
    main_sizer->Add(status_label_, 0, wxLEFT | wxTOP, 40);
    
    // Status text box
    status_text_ = new wxTextCtrl(panel, wxID_ANY, "Ready to connect...",
        wxDefaultPosition, wxSize(600, 150),
        wxTE_MULTILINE | wxTE_READONLY | wxTE_WORDWRAP);
    wxFont status_font = status_text_->GetFont();
    status_font.SetPointSize(11);
    status_text_->SetFont(status_font);
    status_text_->SetBackgroundColour(wxColour(255, 255, 255));
    status_text_->SetForegroundColour(wxColour(50, 50, 50));
    
    main_sizer->Add(status_text_, 0, wxLEFT | wxRIGHT | wxBOTTOM | wxCENTER, 40);
    
    // Spacer
    main_sizer->AddStretchSpacer();
    
    // Footer
    wxStaticText* footer = new wxStaticText(panel, wxID_ANY,
        "Press ESC to exit fullscreen | Click button to initiate Snowflake SSO connection",
        wxDefaultPosition, wxDefaultSize);
    wxFont footer_font = footer->GetFont();
    footer_font.SetPointSize(9);
    footer->SetFont(footer_font);
    footer->SetForegroundColour(wxColour(150, 150, 150));
    
    main_sizer->Add(footer, 0, wxALL | wxCENTER, 20);
    
    panel->SetSizer(main_sizer);
    
    // Bind ESC key to exit fullscreen
    Bind(wxEVT_KEY_DOWN, [this](wxKeyEvent& event) {
        if (event.GetKeyCode() == WXK_ESCAPE) {
            ShowFullScreen(false);
        }
        event.Skip();
    });
}

MainFrame::~MainFrame() = default;

void MainFrame::OnConnectSnowflake(wxCommandEvent& event) {
    UpdateStatus("Connecting to Snowflake...\nOpening browser for SSO authentication...");
    
    // Disable button during connection
    connect_button_->Enable(false);
    
    try {
        // Attempt connection (will open browser)
        bool connected = snowflake_connection_->Connect();
        
        if (connected) {
            UpdateStatus("Successfully connected to Snowflake!\n\n"
                        "Connection Details:\n"
                        "  Account: " + snowflake_connection_->GetAccountName() + "\n"
                        "  User: " + snowflake_connection_->GetUserName() + "\n"
                        "  Warehouse: " + snowflake_connection_->GetWarehouseName() + "\n"
                        "  Status: AUTHENTICATED");
        } else {
            UpdateStatus("Connection failed or was cancelled by user.");
            connect_button_->Enable(true);
        }
    } catch (const std::exception& e) {
        UpdateStatus(std::string("Error: ") + e.what());
        connect_button_->Enable(true);
    }
}

void MainFrame::OnClose(wxCloseEvent& event) {
    Destroy();
}

void MainFrame::UpdateStatus(const std::string& status) {
    status_text_->SetValue(status);
}
