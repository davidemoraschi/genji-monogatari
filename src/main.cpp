#include <wx/wx.h>
#include "ui/MainFrame.h"

class GenjiApp : public wxApp {
public:
    bool OnInit() override {
        MainFrame* frame = new MainFrame("Genji Monogatari");
        frame->Show();
        return true;
    }
};

wxIMPLEMENT_APP(GenjiApp);
