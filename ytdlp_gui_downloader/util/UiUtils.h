#pragma once
#include <wx/wx.h>

class FlatCollapsiblePane;

namespace ui {

void relayoutCollapsible(wxWindow* mainPanel, FlatCollapsiblePane* pane);
void relayoutPage(wxWindow* page);
wxBitmap makeUnavailableBitmap(int w, int h);
wxBitmap makeLangBitmap(bool english);
wxFont makeUIFont();
void applyUIFont(wxWindow* root, const wxFont& baseFont,
    wxWindow* skip = nullptr);
wxPanel* wrapTextCtrl(wxWindow* parent, wxTextCtrl*& outCtrl,
    const wxColour& borderCol);

} // namespace ui
