#pragma once
#include <wx/wx.h>
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <memory>

// ---------- Закруглённый прогресс-бар ----------
class FlatGauge : public wxControl {
public:
    FlatGauge(wxWindow* parent, wxWindowID id, int range, const wxColour& fill)
        : wxControl(parent, id, wxDefaultPosition, wxDefaultSize, wxBORDER_NONE),
        m_range(range > 0 ? range : 100), m_fill(fill) {
        SetBackgroundStyle(wxBG_STYLE_PAINT);
        SetMinSize(wxSize(120, FromDIP(14)));
        Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
        Bind(wxEVT_PAINT, &FlatGauge::OnPaint, this);
        Bind(wxEVT_SIZE, [this](wxSizeEvent& e) { Refresh(); e.Skip(); });
    }

    void SetRange(int range) {
        if (range <= 0) range = 1;
        m_range = range;
        if (m_value > m_range) m_value = m_range;
        Refresh();
    }
    int GetRange() const { return m_range; }

    void SetValue(int value) {
        if (value < 0) value = 0;
        if (value > m_range) value = m_range;
        m_value = value;
        Refresh();
    }
    int GetValue() const { return m_value; }

    void SetFillColour(const wxColour& c) { m_fill = c; Refresh(); }

protected:
    wxSize DoGetBestSize() const override {
        return wxSize(240, FromDIP(14));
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
        double rad = h / 2.0;

        gc->SetPen(*wxTRANSPARENT_PEN);
        gc->SetBrush(wxBrush(wxColour(226, 232, 240)));
        gc->DrawRoundedRectangle(x, y, w, h, rad);

        if (m_range > 0 && m_value > 0) {
            double frac = double(m_value) / double(m_range);
            double fw = w * frac;
            if (fw < 4) fw = 4;
            if (fw > w) fw = w;
            gc->SetBrush(wxBrush(m_fill));
            gc->DrawRoundedRectangle(x, y, fw, h, rad);
        }
    }

private:
    int m_range;
    int m_value = 0;
    wxColour m_fill;
};

