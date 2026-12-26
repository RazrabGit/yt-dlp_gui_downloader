#pragma once
#include <wx/wx.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <wx/menu.h>
#include <memory>
#include <vector>

// ---------- Плоский комбобокс ----------
class FlatChoice : public wxControl {
public:
    FlatChoice(wxWindow* parent, wxWindowID id)
        : wxControl(parent, id, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetCursor(wxCursor(wxCURSOR_HAND));
        Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
        Bind(wxEVT_PAINT, &FlatChoice::OnPaint, this);
        Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) {
            m_hover = true; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& e) {
            m_hover = false; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEFT_UP, &FlatChoice::OnClick, this);
    }

    void Append(const wxString& s) {
        m_items.push_back(s);
        InvalidateBestSize();
        Refresh();
    }

    void Clear() {
        m_items.clear();
        m_selection = -1;
        InvalidateBestSize();
        Refresh();
    }

    void SetSelection(int sel) {
        if (sel < -1 || sel >= (int)m_items.size()) return;
        if (m_selection != sel) {
            m_selection = sel;
            Refresh();
        }
    }
    int GetSelection() const { return m_selection; }

    wxString GetStringSelection() const {
        if (m_selection >= 0 && m_selection < (int)m_items.size())
            return m_items[m_selection];
        return wxString();
    }

    bool Enable(bool enable = true) override {
        bool res = wxControl::Enable(enable);
        if (!enable) m_hover = false;
        Refresh();
        return res;
    }

protected:
    wxSize DoGetBestSize() const override {
        wxClientDC dc(const_cast<FlatChoice*>(this));
        dc.SetFont(GetFont());
        int maxW = FromDIP(120);
        for (const auto& s : m_items) {
            wxSize ts = dc.GetTextExtent(s);
            if (ts.x + FromDIP(44) > maxW) maxW = ts.x + FromDIP(44);
        }
        return wxSize(maxW, FromDIP(34));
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

        wxString text = GetStringSelection();
        gc->SetFont(GetFont(), IsEnabled()
            ? wxColour(31, 41, 55)
            : wxColour(148, 163, 184));
        double tw = 0, th = 0;
        gc->GetTextExtent(text, &tw, &th);

        double textX = FromDIP(10);
        double textY = (r.height - th) / 2.0;
        double clipW = r.width - FromDIP(28) - textX;
        if (clipW > 0 && tw > clipW) {
            gc->Clip(textX, 0, clipW, r.height);
            gc->DrawText(text, textX, textY);
            gc->ResetClip();
        }
        else if (clipW > 0) {
            gc->DrawText(text, textX, textY);
        }

        double cx = r.width - FromDIP(14);
        double cy = r.height / 2.0;
        double aw = FromDIP(4), ah = FromDIP(2);
        gc->SetPen(wxPen(IsEnabled()
            ? wxColour(100, 116, 139)
            : wxColour(203, 213, 225), FromDIP(2)));
        wxGraphicsPath arrow = gc->CreatePath();
        arrow.MoveToPoint(cx - aw, cy - ah);
        arrow.AddLineToPoint(cx, cy + ah);
        arrow.AddLineToPoint(cx + aw, cy - ah);
        gc->StrokePath(arrow);
    }

    void OnClick(wxMouseEvent&) {
        if (!IsEnabled() || m_items.empty()) return;

        wxMenu menu;
        for (int i = 0; i < (int)m_items.size(); ++i)
            menu.Append(1000 + i, m_items[i]);

        int res = GetPopupMenuSelectionFromUser(menu);
        if (res >= 1000 && res < 1000 + (int)m_items.size()) {
            int idx = res - 1000;
            SetSelection(idx);
            wxCommandEvent evt(wxEVT_CHOICE, GetId());
            evt.SetEventObject(this);
            evt.SetInt(idx);
            evt.SetString(m_items[idx]);
            ProcessWindowEvent(evt);
        }
    }

private:
    std::vector<wxString> m_items;
    int m_selection = -1;
    bool m_hover = false;
};

