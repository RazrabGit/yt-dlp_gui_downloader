#pragma once
#include <wx/wx.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <algorithm>
#include <memory>

// ---------- Плоский чекбокс ----------
class FlatCheckBox : public wxControl {
public:
    FlatCheckBox(wxWindow* parent, wxWindowID id, const wxString& label)
        : wxControl(parent, id, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetCursor(wxCursor(wxCURSOR_HAND));
        wxControl::SetLabel(label);
        Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
        Bind(wxEVT_PAINT, &FlatCheckBox::OnPaint, this);
        Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) {
            m_hover = true; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& e) {
            m_hover = false; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) {
            if (!IsEnabled()) return;
            m_value = !m_value;
            Refresh();
            wxCommandEvent evt(wxEVT_CHECKBOX, GetId());
            evt.SetEventObject(this);
            evt.SetInt(m_value ? 1 : 0);
            ProcessWindowEvent(evt);
            });
    }

    void SetLabel(const wxString& label) override {
        wxControl::SetLabel(label);
        InvalidateBestSize();
        Refresh();
    }

    bool GetValue() const { return m_value; }
    void SetValue(bool v) {
        if (m_value != v) { m_value = v; Refresh(); }
    }

    bool Enable(bool enable = true) override {
        bool r = wxControl::Enable(enable);
        Refresh();
        return r;
    }

protected:
    wxSize DoGetBestSize() const override {
        wxClientDC dc(const_cast<FlatCheckBox*>(this));
        dc.SetFont(GetFont());
        wxSize ts = dc.GetTextExtent(GetLabel());
        int box = FromDIP(20);
        int h = std::max(box + FromDIP(8), ts.y + FromDIP(8));
        return wxSize(FromDIP(4) + box + FromDIP(10) + ts.x + FromDIP(4), h);
    }

    void OnPaint(wxPaintEvent&) {
        wxAutoBufferedPaintDC dc(this);
        wxColour bg = GetParent()
            ? GetParent()->GetBackgroundColour()
            : wxColour(255, 255, 255);
        dc.SetBackground(wxBrush(bg));
        dc.Clear();

        auto gc = std::unique_ptr<wxGraphicsContext>(wxGraphicsContext::Create(dc));
        if (!gc) return;

        wxRect r = GetClientRect();
        int box = FromDIP(20);
        int penW = FromDIP(2);
        double rad = FromDIP(5.5);
        double bx = FromDIP(2);
        double by = (r.height - box) / 2.0;

        const wxColour accent(37, 99, 235);
        wxColour border = !IsEnabled()
            ? wxColour(203, 213, 225)
            : (m_value ? accent
                : (m_hover ? wxColour(100, 116, 139)
                    : wxColour(148, 163, 184)));
        wxColour fill = !IsEnabled()
            ? wxColour(241, 245, 249)
            : (m_value ? accent : *wxWHITE);

        double inset = penW / 2.0;
        gc->SetPen(wxPen(border, penW));
        gc->SetBrush(wxBrush(fill));
        gc->DrawRoundedRectangle(bx + inset, by + inset,
            box - penW, box - penW, rad);

        if (m_value) {
            wxGraphicsPath path = gc->CreatePath();
            double x1 = bx + box * 0.24;
            double y1 = by + box * 0.52;
            double x2 = bx + box * 0.43;
            double y2 = by + box * 0.72;
            double x3 = bx + box * 0.78;
            double y3 = by + box * 0.30;
            path.MoveToPoint(x1, y1);
            path.AddLineToPoint(x2, y2);
            path.AddLineToPoint(x3, y3);

            wxGraphicsPenInfo pinfo(*wxWHITE, FromDIP(2.2));
            pinfo.Cap(wxCAP_ROUND).Join(wxJOIN_ROUND);
            gc->SetPen(gc->CreatePen(pinfo));
            gc->SetBrush(*wxTRANSPARENT_BRUSH);
            gc->StrokePath(path);
        }

        gc->SetFont(GetFont(), IsEnabled()
            ? wxColour(31, 41, 55)
            : wxColour(148, 163, 184));
        double tx = bx + box + FromDIP(10);
        double tw = 0, th = 0;
        gc->GetTextExtent(GetLabel(), &tw, &th);
        double ty = (r.height - th) / 2.0;
        gc->DrawText(GetLabel(), tx, ty);
    }

private:
    bool m_value = false;
    bool m_hover = false;
};

