#include "UiUtils.h"

#include "../ui/FlatCollapsiblePane.h"
#include <wx/dcmemory.h>
#include <wx/settings.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <memory>

namespace ui {

void relayoutCollapsible(wxWindow* mainPanel, FlatCollapsiblePane* pane) {
    if (!pane) return;
    pane->InvalidateBestSize();
    pane->Layout();
    if (pane->GetPane()) {
        pane->GetPane()->InvalidateBestSize();
        pane->GetPane()->Layout();
    }
    if (mainPanel) {
        mainPanel->Layout();
        if (auto* sw = dynamic_cast<wxScrolledWindow*>(mainPanel))
            sw->FitInside();
        mainPanel->Refresh();
        mainPanel->Update();
    }
}

void relayoutPage(wxWindow* page) {
    if (!page) return;
    page->InvalidateBestSize();
    page->Layout();
    if (page->GetSizer()) page->GetSizer()->Layout();
}

wxBitmap makeUnavailableBitmap(int w, int h) {
    wxBitmap bmp(w, h, 32);
    {
        wxMemoryDC dc(bmp);
        dc.SetBackground(wxBrush(wxColour(48, 48, 48)));
        dc.Clear();

        wxPoint tri[3] = {
            wxPoint(w * 3 / 10, h * 3 / 10),
            wxPoint(w * 3 / 10, h * 7 / 10),
            wxPoint(w * 7 / 10, h / 2)
        };
        dc.SetBrush(wxBrush(wxColour(110, 110, 110)));
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.DrawPolygon(3, tri);

        dc.SetPen(wxPen(wxColour(229, 57, 53), 3));
        dc.DrawLine(w * 2 / 10, h * 8 / 10, w * 8 / 10, h * 2 / 10);
    }
    return bmp;
}

wxBitmap makeLangBitmap(bool english) {
    const int w = 54, h = 24;
    wxBitmap bmp(w, h, 32);
    wxMemoryDC dc(bmp);

    dc.SetBackground(wxBrush(wxColour(245, 245, 245)));
    dc.Clear();

    dc.SetPen(wxPen(wxColour(150, 150, 150)));
    dc.SetBrush(*wxTRANSPARENT_BRUSH);
    dc.DrawRectangle(0, 0, w, h);

    const int fx = 5, fy = 4, fw = 24, fh = 16;

    if (!english) {
        const int sh = fh / 3;
        dc.SetPen(*wxTRANSPARENT_PEN);
        dc.SetBrush(wxBrush(wxColour(255, 255, 255)));
        dc.DrawRectangle(fx, fy, fw, sh);
        dc.SetBrush(wxBrush(wxColour(0, 57, 166)));
        dc.DrawRectangle(fx, fy + sh, fw, sh);
        dc.SetBrush(wxBrush(wxColour(213, 43, 30)));
        dc.DrawRectangle(fx, fy + 2 * sh, fw, fh - 2 * sh);
    }
    else {
        auto gc = std::unique_ptr<wxGraphicsContext>(
            wxGraphicsContext::Create(dc));
        if (gc) {
            gc->Clip(fx, fy, fw, fh);

            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(wxColour(1, 33, 105)));
            gc->DrawRectangle(fx, fy, fw, fh);

            wxGraphicsPenInfo whitePen(*wxWHITE, 3.2);
            whitePen.Cap(wxCAP_BUTT);
            gc->SetPen(gc->CreatePen(whitePen));
            gc->StrokeLine(fx, fy, fx + fw, fy + fh);
            gc->StrokeLine(fx + fw, fy, fx, fy + fh);

            wxGraphicsPenInfo redDiag(wxColour(200, 16, 46), 1.3);
            redDiag.Cap(wxCAP_BUTT);
            gc->SetPen(gc->CreatePen(redDiag));
            gc->StrokeLine(fx, fy, fx + fw, fy + fh);
            gc->StrokeLine(fx + fw, fy, fx, fy + fh);

            wxGraphicsPenInfo whiteCross(*wxWHITE, 5.0);
            whiteCross.Cap(wxCAP_BUTT);
            gc->SetPen(gc->CreatePen(whiteCross));
            gc->StrokeLine(fx + fw / 2.0, fy, fx + fw / 2.0, fy + fh);
            gc->StrokeLine(fx, fy + fh / 2.0, fx + fw, fy + fh / 2.0);

            wxGraphicsPenInfo redCross(wxColour(200, 16, 46), 3.0);
            redCross.Cap(wxCAP_BUTT);
            gc->SetPen(gc->CreatePen(redCross));
            gc->StrokeLine(fx + fw / 2.0, fy, fx + fw / 2.0, fy + fh);
            gc->StrokeLine(fx, fy + fh / 2.0, fx + fw, fy + fh / 2.0);
        }
    }

    dc.SetPen(wxPen(wxColour(100, 100, 100)));
    dc.SetBrush(*wxTRANSPARENT_BRUSH);
    dc.DrawRectangle(fx, fy, fw, fh);

    dc.SetTextForeground(wxColour(40, 40, 40));
    wxFont f = wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT);
    f.SetPointSize(8);
    f.SetWeight(wxFONTWEIGHT_BOLD);
    dc.SetFont(f);
    dc.DrawText(english ? "EN" : "RU", fx + fw + 5, fy + 1);

    return bmp;
}

wxFont makeUIFont() {
    wxFont f = wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT);
    f.SetFaceName("Segoe UI");
    f.SetPointSize(10);
    return f;
}

void applyUIFont(wxWindow* root, const wxFont& baseFont,
    wxWindow* skip) {
    if (!root || root == skip) return;
    wxFont cur = root->GetFont();
    wxFont f = baseFont;
    if (cur.GetWeight() == wxFONTWEIGHT_BOLD) f.SetWeight(wxFONTWEIGHT_BOLD);
    if (cur.GetStyle() == wxFONTSTYLE_ITALIC) f.SetStyle(wxFONTSTYLE_ITALIC);
    if (cur.GetPointSize() > baseFont.GetPointSize() + 1)
        f.SetPointSize(cur.GetPointSize());
    root->SetFont(f);
    root->InvalidateBestSize();
    for (wxWindow* child : root->GetChildren())
        applyUIFont(child, baseFont, skip);
}

wxPanel* wrapTextCtrl(wxWindow* parent, wxTextCtrl*& outCtrl,
    const wxColour& borderCol) {
    auto* panel = new wxPanel(parent, wxID_ANY);
    panel->SetBackgroundStyle(wxBG_STYLE_PAINT);
    panel->Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});

    outCtrl = new wxTextCtrl(panel, wxID_ANY, "",
        wxDefaultPosition, wxDefaultSize, wxBORDER_NONE);
    outCtrl->SetBackgroundColour(*wxWHITE);
    outCtrl->SetMinSize(wxSize(-1, parent->FromDIP(24)));

    auto* hs = new wxBoxSizer(wxHORIZONTAL);
    hs->Add(outCtrl, 1, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT,
        parent->FromDIP(10));
    panel->SetSizer(hs);

    panel->Bind(wxEVT_PAINT, [panel, outCtrl, borderCol](wxPaintEvent&) {
        wxAutoBufferedPaintDC dc(panel);
        wxColour bg = panel->GetParent()
            ? panel->GetParent()->GetBackgroundColour()
            : wxColour(255, 255, 255);
        dc.SetBackground(wxBrush(bg));
        dc.Clear();

        auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
        if (!gc) return;

        wxRect r = panel->GetClientRect();
        bool focused = outCtrl && outCtrl->HasFocus();
        wxColour bc = focused ? wxColour(37, 99, 235) : borderCol;
        double penW = focused ? 2.0 : 1.0;
        double inset = penW / 2.0;

        gc->SetPen(wxPen(bc, penW));
        gc->SetBrush(wxBrush(*wxWHITE));
        gc->DrawRoundedRectangle(inset, inset,
            r.width - penW, r.height - penW, 6);
        });

    if (outCtrl) {
        outCtrl->Bind(wxEVT_SET_FOCUS, [panel](wxFocusEvent& e) {
            panel->Refresh(); e.Skip();
            });
        outCtrl->Bind(wxEVT_KILL_FOCUS, [panel](wxFocusEvent& e) {
            panel->Refresh(); e.Skip();
            });
    }

    panel->SetMinSize(wxSize(-1, panel->FromDIP(38)));
    return panel;
}

} // namespace ui
