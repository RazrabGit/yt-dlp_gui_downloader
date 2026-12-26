#pragma once
#include <wx/wx.h>
#include <wx/bookctrl.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <memory>
#include <vector>

// ---------- Кнопка вкладки ----------
class FlatTabButton : public wxControl {
public:
    FlatTabButton(wxWindow* parent, const wxString& label, const wxColour& accent)
        : wxControl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE),
        m_accent(accent) {
        wxControl::SetLabel(label);
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetCursor(wxCursor(wxCURSOR_HAND));
        Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
        Bind(wxEVT_PAINT, &FlatTabButton::OnPaint, this);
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

    void SetActive(bool a) {
        if (m_active != a) { m_active = a; Refresh(); }
    }

    void SetLabelText(const wxString& s) {
        wxControl::SetLabel(s);
        InvalidateBestSize();
        Refresh();
    }

    void SetLabel(const wxString& s) override {
        wxControl::SetLabel(s);
        InvalidateBestSize();
        Refresh();
    }

protected:
    wxSize DoGetBestSize() const override {
        wxClientDC dc(const_cast<FlatTabButton*>(this));
        dc.SetFont(GetFont());
        wxSize ts = dc.GetTextExtent(GetLabel());
        return wxSize(ts.x + FromDIP(30), FromDIP(36));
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
        double w = r.width, h = r.height;

        if (!m_active && m_hover) {
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(wxColour(241, 245, 249)));
            gc->DrawRoundedRectangle(1, 1, w - 2, h - 2, FromDIP(6));
        }
        if (m_active) {
            gc->SetPen(*wxTRANSPARENT_PEN);
            gc->SetBrush(wxBrush(wxColour(239, 246, 255)));
            gc->DrawRoundedRectangle(1, 1, w - 2, h - FromDIP(3), FromDIP(6));

            gc->SetPen(wxPen(m_accent, FromDIP(2.5)));
            gc->StrokeLine(FromDIP(8), h - 1.5, w - FromDIP(8), h - 1.5);
        }

        wxFont f = GetFont();
        f.SetWeight(m_active ? wxFONTWEIGHT_BOLD : wxFONTWEIGHT_NORMAL);
        gc->SetFont(f, m_active ? m_accent : wxColour(71, 85, 105));

        double tw = 0, th = 0;
        gc->GetTextExtent(GetLabel(), &tw, &th);
        gc->DrawText(GetLabel(), (w - tw) / 2.0, (h - FromDIP(2) - th) / 2.0);
    }

private:
    wxColour m_accent;
    bool m_active = false;
    bool m_hover = false;
};

// ---------- Вкладки с плоским дизайном ----------
class FlatTabBook : public wxPanel {
public:
    FlatTabBook(wxWindow* parent, wxWindowID id, const wxColour& bg)
        : wxPanel(parent, id) {
        SetBackgroundColour(bg);

        auto* root = new wxBoxSizer(wxVERTICAL);

        m_tabBar = new wxPanel(this);
        m_tabBar->SetBackgroundColour(bg);
        m_tabSizer = new wxBoxSizer(wxHORIZONTAL);
        m_tabBar->SetSizer(m_tabSizer);
        root->Add(m_tabBar, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, FromDIP(12));
        root->AddSpacer(FromDIP(6));

        m_pageArea = new wxPanel(this);
        m_pageArea->SetBackgroundColour(bg);
        m_pageSizer = new wxBoxSizer(wxVERTICAL);
        m_pageArea->SetSizer(m_pageSizer);
        root->Add(m_pageArea, 1, wxEXPAND);

        SetSizer(root);
    }

    void AddPage(wxWindow* page, const wxString& label) {
        if (!page) return;
        page->Reparent(m_pageArea);
        m_pages.push_back(page);
        m_pageSizer->Add(page, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, FromDIP(12));
        page->Hide();

        int idx = (int)m_tabs.size();
        auto* tab = new FlatTabButton(m_tabBar, label, wxColour(37, 99, 235));
        m_tabs.push_back(tab);
        m_tabSizer->Add(tab, 0, wxRIGHT, FromDIP(4));
        tab->Bind(wxEVT_BUTTON, [this, idx](wxCommandEvent&) { SetSelection(idx); });
        m_tabBar->Layout();

        if (m_pages.size() == 1) SetSelection(0);
    }

    void SetPageText(int idx, const wxString& label) {
        if (idx >= 0 && idx < (int)m_tabs.size()) {
            m_tabs[idx]->SetLabelText(label);
            m_tabBar->Layout();
        }
    }

    int GetSelection() const { return m_selection; }

    void SetSelection(int idx) {
        if (idx < 0 || idx >= (int)m_pages.size()) return;
        if (m_selection == idx && m_pages[idx]->IsShown()) return;

        m_selection = idx;
        for (int i = 0; i < (int)m_pages.size(); ++i) {
            bool show = (i == idx);
            m_pages[i]->Show(show);
            m_tabs[i]->SetActive(show);
        }
        m_pageArea->InvalidateBestSize();
        m_pageArea->Layout();
        InvalidateBestSize();
        Layout();

        wxBookCtrlEvent evt(wxEVT_NOTEBOOK_PAGE_CHANGED, GetId());
        evt.SetEventObject(this);
        evt.SetSelection(idx);
        ProcessWindowEvent(evt);
    }

private:
    wxPanel* m_tabBar = nullptr;
    wxBoxSizer* m_tabSizer = nullptr;
    wxPanel* m_pageArea = nullptr;
    wxBoxSizer* m_pageSizer = nullptr;
    std::vector<wxWindow*> m_pages;
    std::vector<FlatTabButton*> m_tabs;
    int m_selection = -1;
};

