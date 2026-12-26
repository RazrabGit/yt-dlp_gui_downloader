#pragma once
#include <wx/wx.h>
#include <wx/collpane.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <memory>

// ---------- Заголовок сворачиваемой секции ----------
class FlatCollapseHeader : public wxControl {
public:
    FlatCollapseHeader(wxWindow* parent, const wxString& label,
        const wxColour& accent, bool collapsed)
        : wxControl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
            wxBORDER_NONE),
        m_accent(accent), m_collapsed(collapsed) {
        wxControl::SetLabel(label);
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetCursor(wxCursor(wxCURSOR_HAND));
        Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
        Bind(wxEVT_PAINT, &FlatCollapseHeader::OnPaint, this);
        Bind(wxEVT_ENTER_WINDOW, [this](wxMouseEvent& e) {
            m_hover = true; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEAVE_WINDOW, [this](wxMouseEvent& e) {
            m_hover = false; Refresh(); e.Skip();
            });
        Bind(wxEVT_LEFT_UP, [this](wxMouseEvent&) {
            wxCommandEvent evt(wxEVT_BUTTON, GetId());
            evt.SetEventObject(this);
            ProcessWindowEvent(evt);
            });
    }

    void SetCollapsed(bool c) {
        if (m_collapsed != c) { m_collapsed = c; Refresh(); }
    }

    void SetLabel(const wxString& label) override {
        wxControl::SetLabel(label);
        InvalidateBestSize();
        Refresh();
    }

protected:
    wxSize DoGetBestSize() const override {
        wxClientDC dc(const_cast<FlatCollapseHeader*>(this));
        dc.SetFont(GetFont());
        wxSize ts = dc.GetTextExtent(GetLabel());
        return wxSize(FromDIP(26) + ts.x + FromDIP(12), FromDIP(36));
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
        if (m_hover) {
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(wxColour(241, 245, 249)));
            gc->DrawRoundedRectangle(2, 2, r.width - 4, r.height - 4, FromDIP(6));
        }

        double cx = FromDIP(14);
        double cy = r.height / 2.0;
        double s = FromDIP(4.5);
        gc->SetPen(wxPen(wxColour(71, 85, 105), FromDIP(2)));
        wxGraphicsPath path = gc->CreatePath();
        if (m_collapsed) {
            path.MoveToPoint(cx - s * 0.5, cy - s);
            path.AddLineToPoint(cx + s * 0.5, cy);
            path.AddLineToPoint(cx - s * 0.5, cy + s);
        }
        else {
            path.MoveToPoint(cx - s, cy - s * 0.5);
            path.AddLineToPoint(cx, cy + s * 0.5);
            path.AddLineToPoint(cx + s, cy - s * 0.5);
        }
        gc->StrokePath(path);

        wxFont f = GetFont();
        f.SetWeight(wxFONTWEIGHT_BOLD);
        gc->SetFont(f, m_accent);
        double tw = 0, th = 0;
        gc->GetTextExtent(GetLabel(), &tw, &th);
        gc->DrawText(GetLabel(), FromDIP(26), (r.height - th) / 2.0);
    }

private:
    wxColour m_accent;
    bool m_collapsed;
    bool m_hover = false;
};

// ---------- Сворачиваемая секция ----------
class FlatCollapsiblePane : public wxPanel {
public:
    FlatCollapsiblePane(wxWindow* parent, wxWindowID id,
        const wxString& label, const wxColour& bg,
        const wxColour& accent)
        : wxPanel(parent, id) {
        SetBackgroundColour(bg);

        auto* root = new wxBoxSizer(wxVERTICAL);

        m_header = new FlatCollapseHeader(this, label, accent, true);
        root->Add(m_header, 0,
            wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, FromDIP(8));

        m_pane = new wxPanel(this);
        m_pane->SetBackgroundColour(bg);
        m_paneSizer = new wxBoxSizer(wxVERTICAL);
        m_pane->SetSizer(m_paneSizer);
        m_pane->Hide();
        root->Add(m_pane, 0, wxEXPAND);

        SetSizer(root);

        m_header->Bind(wxEVT_BUTTON, [this](wxCommandEvent&) {
            Collapse(!m_collapsed);
            });
    }

    wxWindow* GetPane() const { return m_pane; }
    bool IsCollapsed() const { return m_collapsed; }

    void Collapse(bool collapse = true) {
        if (m_collapsed == collapse) return;
        m_collapsed = collapse;
        m_header->SetCollapsed(collapse);
        m_pane->Show(!collapse);
        InvalidateBestSize();
        if (GetParent()) GetParent()->InvalidateBestSize();
        Layout();

        wxCollapsiblePaneEvent evt(this, GetId(), collapse);
        ProcessWindowEvent(evt);
    }

    void SetLabel(const wxString& label) override {
        m_header->SetLabel(label);
        InvalidateBestSize();
        Layout();
    }

    wxString GetLabel() const override {
        return m_header ? m_header->GetLabel() : wxString();
    }

private:
    FlatCollapseHeader* m_header = nullptr;
    wxPanel* m_pane = nullptr;
    wxBoxSizer* m_paneSizer = nullptr;
    bool m_collapsed = true;
};

