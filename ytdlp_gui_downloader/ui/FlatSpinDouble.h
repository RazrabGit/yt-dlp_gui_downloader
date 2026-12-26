#pragma once
#include <wx/wx.h>
#include <wx/spinctrl.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <algorithm>
#include <cmath>
#include <memory>

// ---------- Плоский спинбокс ----------
class FlatSpinDouble : public wxControl {
public:
    FlatSpinDouble(wxWindow* parent, wxWindowID id,
        double value, double minVal, double maxVal, double step)
        : wxControl(parent, id, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE),
        m_value(value), m_min(minVal), m_max(maxVal), m_step(step) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(wxSize(FromDIP(140), FromDIP(34)));
        Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
        Bind(wxEVT_PAINT, &FlatSpinDouble::OnPaint, this);
        Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) {
            m_hover = true; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& e) {
            m_hover = false; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEFT_DOWN, &FlatSpinDouble::OnMouseDown, this);
        Bind(wxEVT_MOTION, &FlatSpinDouble::OnMouseMove, this);
        Bind(wxEVT_LEFT_UP, &FlatSpinDouble::OnMouseUp, this);
        Bind(wxEVT_MOUSEWHEEL, &FlatSpinDouble::OnMouseWheel, this);
        Bind(wxEVT_MOUSE_CAPTURE_LOST, [this](wxMouseCaptureLostEvent&) {
            m_pressedDir = 0; Refresh();
            });
    }

    void SetValue(double v) {
        if (v < m_min) v = m_min;
        if (v > m_max) v = m_max;
        m_value = v;
        Refresh();
    }

    double GetValue() const { return m_value; }
    void SetDigits(int d) { m_digits = std::max(0, d); Refresh(); }

    bool Enable(bool enable = true) override {
        bool res = wxControl::Enable(enable);
        if (!enable) { m_hover = false; m_pressedDir = 0; }
        Refresh();
        return res;
    }

protected:
    wxSize DoGetBestSize() const override {
        return wxSize(FromDIP(140), FromDIP(34));
    }

    int HitTestDir(const wxPoint& pt) const {
        wxRect r = GetClientRect();
        int btnW = FromDIP(28);
        if (pt.x < r.width - btnW) return 0;
        return (pt.y < r.height / 2) ? 1 : -1;
    }

    void ChangeValue(int dir) {
        double newVal = m_value + dir * m_step;
        double mult = std::pow(10.0, m_digits);
        newVal = std::round(newVal * mult) / mult;
        if (newVal < m_min) newVal = m_min;
        if (newVal > m_max) newVal = m_max;
        if (newVal != m_value) {
            m_value = newVal;
            Refresh();
            wxSpinDoubleEvent evt(wxEVT_SPINCTRLDOUBLE, GetId());
            evt.SetEventObject(this);
            evt.SetValue(m_value);
            ProcessWindowEvent(evt);
        }
    }

    void OnMouseDown(wxMouseEvent& e) {
        if (!IsEnabled()) return;
        int dir = HitTestDir(e.GetPosition());
        if (dir != 0) {
            m_pressedDir = dir;
            if (!HasCapture()) CaptureMouse();
            ChangeValue(dir);
            Refresh();
        }
    }

    void OnMouseMove(wxMouseEvent& e) {
        if (!IsEnabled()) return;
        if (m_pressedDir != 0) {
            int dir = HitTestDir(e.GetPosition());
            if (dir != 0 && dir != m_pressedDir) {
                m_pressedDir = dir;
                ChangeValue(dir);
                Refresh();
            }
        }
    }

    void OnMouseUp(wxMouseEvent&) {
        if (m_pressedDir != 0) {
            m_pressedDir = 0;
            if (HasCapture()) ReleaseMouse();
            Refresh();
        }
    }

    void OnMouseWheel(wxMouseEvent& e) {
        if (!IsEnabled()) return;
        if (e.GetWheelRotation() > 0) ChangeValue(1);
        else if (e.GetWheelRotation() < 0) ChangeValue(-1);
    }

    void OnPaint(wxPaintEvent&) {
        wxAutoBufferedPaintDC dc(this);
        wxColour parentBg = GetParent()
            ? GetParent()->GetBackgroundColour()
            : wxColour(255, 255, 255);
        dc.SetBackground(wxBrush(parentBg));
        dc.Clear();

        auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
        if (!gc) return;

        wxRect r = GetClientRect();
        double x = 1, y = 1, w = r.width - 2, h = r.height - 2;
        if (w <= 0 || h <= 0) return;

        const wxColour accent(37, 99, 235);
        wxColour border = !IsEnabled() ? wxColour(226, 232, 240)
            : (m_hover ? accent : wxColour(203, 213, 225));
        wxColour bg = !IsEnabled() ? wxColour(248, 250, 252) : *wxWHITE;

        gc->SetPen(wxPen(border, (m_hover && IsEnabled()) ? FromDIP(2) : 1));
        gc->SetBrush(wxBrush(bg));
        gc->DrawRoundedRectangle(x, y, w, h, FromDIP(6));

        wxString text = wxString::Format("%.*f", m_digits, m_value);
        gc->SetFont(GetFont(), IsEnabled()
            ? wxColour(31, 41, 55)
            : wxColour(148, 163, 184));
        double tw = 0, th = 0;
        gc->GetTextExtent(text, &tw, &th);
        gc->DrawText(text, FromDIP(10), (r.height - th) / 2.0);

        double sepX = r.width - FromDIP(28);
        gc->SetPen(wxPen(wxColour(226, 232, 240), 1));
        gc->StrokeLine(sepX, 4, sepX, r.height - 4);

        double cx = sepX + FromDIP(14);
        double midY = r.height / 2.0;
        double aw = FromDIP(4), ah = FromDIP(2.5);

        wxColour upCol = (m_pressedDir == 1) ? accent
            : (IsEnabled() ? wxColour(100, 116, 139) : wxColour(203, 213, 225));
        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->SetBrush(wxBrush(upCol));
        wxGraphicsPath upPath = gc->CreatePath();
        upPath.MoveToPoint(cx, midY - FromDIP(6) - ah);
        upPath.AddLineToPoint(cx - aw, midY - FromDIP(6) + ah);
        upPath.AddLineToPoint(cx + aw, midY - FromDIP(6) + ah);
        upPath.CloseSubpath();
        gc->FillPath(upPath);

        wxColour downCol = (m_pressedDir == -1) ? accent
            : (IsEnabled() ? wxColour(100, 116, 139) : wxColour(203, 213, 225));
        gc->SetBrush(wxBrush(downCol));
        wxGraphicsPath downPath = gc->CreatePath();
        downPath.MoveToPoint(cx, midY + FromDIP(6) + ah);
        downPath.AddLineToPoint(cx - aw, midY + FromDIP(6) - ah);
        downPath.AddLineToPoint(cx + aw, midY + FromDIP(6) - ah);
        downPath.CloseSubpath();
        gc->FillPath(downPath);
    }

private:
    double m_value, m_min, m_max, m_step;
    int m_digits = 1;
    bool m_hover = false;
    int m_pressedDir = 0;
};

