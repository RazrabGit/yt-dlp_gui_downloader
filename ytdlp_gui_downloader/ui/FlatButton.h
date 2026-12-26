#pragma once
#include <wx/wx.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <memory>

// ---------- Плоская кнопка ----------
class FlatButton : public wxControl {
public:
    FlatButton(wxWindow* parent, wxWindowID id, const wxString& label,
        const wxColour& bg, const wxColour& bgHover, const wxColour& fg)
        : wxControl(parent, id, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE),
        m_bg(bg), m_bgHover(bgHover), m_fg(fg) {
        SetLabel(label);
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(wxSize(FromDIP(150), FromDIP(40)));
        SetCursor(wxCursor(wxCURSOR_HAND));
        Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
        Bind(wxEVT_PAINT, &FlatButton::OnPaint, this);
        Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) {
            m_hover = true; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& e) {
            m_hover = false; m_pressed = false; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEFT_DOWN, [this](wxMouseEvent& e) {
            if (!IsEnabled()) return;
            m_pressed = true;
            if (!HasCapture()) CaptureMouse();
            Refresh();
            e.Skip();
            });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent& e) {
            bool wasPressed = m_pressed && IsEnabled();
            if (HasCapture()) ReleaseMouse();
            m_pressed = false;
            Refresh();
            if (wasPressed) {
                wxCommandEvent evt(wxEVT_BUTTON, GetId());
                evt.SetEventObject(this);
                ProcessWindowEvent(evt);
            }
            });
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent&) {
            m_pressed = false;
            Refresh();
            });
    }

    void SetLabel(const wxString& label) override {
        wxControl::SetLabel(label);
        Refresh();
    }

    bool Enable(bool enable = true) override {
        bool res = wxControl::Enable(enable);
        Refresh();
        return res;
    }

    void SetColors(const wxColour& bg, const wxColour& bgHover,
        const wxColour& fg) {
        m_bg = bg;
        m_bgHover = bgHover;
        m_fg = fg;
        Refresh();
    }

protected:
    wxSize DoGetBestSize() const override {
        return wxSize(FromDIP(150), FromDIP(40));
    }

    void OnPaint(wxPaintEvent&) {
        wxAutoBufferedPaintDC dc(this);
        wxColour parentBg = GetParent()
            ? GetParent()->GetBackgroundColour()
            : wxColour(245, 247, 250);
        dc.SetBackground(wxBrush(parentBg));
        dc.Clear();

        auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
        if (!gc) return;

        wxRect r = GetClientRect();
        double x = 1, y = 1, w = r.width - 2, h = r.height - 2;
        if (w <= 0 || h <= 0) return;

        wxColour bg;
        if (!IsEnabled()) bg = wxColour(203, 213, 225);
        else if (m_pressed) bg = m_bgHover.ChangeLightness(88);
        else if (m_hover) bg = m_bgHover;
        else bg = m_bg;

        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->SetBrush(wxBrush(bg));
        gc->DrawRoundedRectangle(x, y, w, h, FromDIP(7));

        wxFont f = GetFont();
        f.SetWeight(wxFONTWEIGHT_BOLD);
        gc->SetFont(f, IsEnabled() ? m_fg : wxColour(100, 116, 139));

        double tw = 0, th = 0;
        gc->GetTextExtent(GetLabel(), &tw, &th);
        gc->DrawText(GetLabel(), (r.width - tw) / 2.0, (r.height - th) / 2.0);
    }

private:
    wxColour m_bg, m_bgHover, m_fg;
    bool m_hover = false;
    bool m_pressed = false;
};

