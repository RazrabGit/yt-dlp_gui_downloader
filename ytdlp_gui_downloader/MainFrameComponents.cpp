#include "MainFrame.h"
#include "components/ComponentInstaller.h"
#include <wx/dirdlg.h>
#include <wx/filename.h>
#include <wx/utils.h>

// ---------------- components ----------------
wxString MainFrame::findComponentFile(const wxString& dir,
    const wxString& fileName) const {
    return ComponentInstaller::FindFile(dir, fileName);
}

wxString MainFrame::getComponentsDir() const {
    if (!m_componentsDir) return wxString();
    return ComponentInstaller::NormalizeDir(m_componentsDir->GetValue());
}

wxString MainFrame::findFfmpegLocation() const {
    return ComponentInstaller::FindFfmpegLocation(
        getComponentsDir(),
        m_ytdlpPath ? m_ytdlpPath->GetValue() : wxString(),
        m_denoPath ? m_denoPath->GetValue() : wxString());
}

void MainFrame::applyComponentsDir(const wxString& rawDir, bool updatePaths) {
    wxString dir = ComponentInstaller::NormalizeDir(rawDir);
    if (m_componentsDir && m_componentsDir->GetValue() != dir)
        m_componentsDir->SetValue(dir);

    if (updatePaths && !dir.IsEmpty()) {
        wxString yt = findComponentFile(dir, "yt-dlp.exe");
        wxString deno = findComponentFile(dir, "deno.exe");
        if (m_ytdlpPath) {
            m_ytdlpPath->SetValue(yt.IsEmpty()
                ? dir + wxFILE_SEP_PATH + "yt-dlp.exe" : yt);
        }
        if (m_denoPath) {
            m_denoPath->SetValue(deno.IsEmpty()
                ? dir + wxFILE_SEP_PATH + "deno.exe" : deno);
        }
    }
    updateComponentsStatus();
}

void MainFrame::updateComponentsStatus() {
    if (!m_componentStatusLabel) return;
    const wxColour colMuted(107, 114, 128);
    const wxColour colText(31, 41, 55);
    wxString dir = getComponentsDir();
    if (dir.IsEmpty()) {
        m_componentStatusLabel->SetLabel(L(
            "Папка компонентов не выбрана.",
            "Components folder is not selected."));
        m_componentStatusLabel->SetForegroundColour(colMuted);
        return;
    }

    bool hasYt = !findComponentFile(dir, "yt-dlp.exe").IsEmpty();
    bool hasDeno = !findComponentFile(dir, "deno.exe").IsEmpty();
    bool hasFfmpeg = !findComponentFile(dir, "ffmpeg.exe").IsEmpty();
    bool hasFfprobe = !findComponentFile(dir, "ffprobe.exe").IsEmpty();

    auto mark = [&](bool ok) {
        return ok ? L("найден", "found") : L("не найден", "not found");
    };
    wxString status = "yt-dlp: " + mark(hasYt)
        + "   Deno: " + mark(hasDeno)
        + "   FFmpeg: " + mark(hasFfmpeg && hasFfprobe);
    m_componentStatusLabel->SetLabel(status);
    m_componentStatusLabel->SetForegroundColour(colText);
}

void MainFrame::setComponentButtonsEnabled(bool enable) {
    if (m_installComponentsBtn) m_installComponentsBtn->Enable(enable);
    if (m_updateYtDlpBtn) m_updateYtDlpBtn->Enable(enable);
    if (m_componentsBrowseBtn) m_componentsBrowseBtn->Enable(enable);
    if (m_componentsDir) m_componentsDir->Enable(enable);
}

void MainFrame::updateComponentProgress(const wxString& label,
    wxFileOffset received, wxFileOffset total) {
    if (!m_componentProgressLabel) return;
    const wxColour colAccent(37, 99, 235);
    wxString unit = L("МБ", "MB");
    wxString text = L("Скачивание ", "Downloading ")
        + label + "... ";
    double mb = double(received) / (1024.0 * 1024.0);
    if (total > 0) {
        double totalMb = double(total) / (1024.0 * 1024.0);
        int pct = (int)(received * 100 / total);
        if (pct < 0) pct = 0;
        if (pct > 100) pct = 100;
        text += wxString::Format("%.1f / %.1f %s (%d%%)",
            mb, totalMb, unit, pct);
    }
    else {
        text += wxString::Format("%.1f %s", mb, unit);
    }
    m_componentProgressLabel->SetForegroundColour(colAccent);
    m_componentProgressLabel->SetLabel(text);
}

void MainFrame::OnBrowseComponentsDir(wxCommandEvent&) {
    wxString initial = m_componentsDir
        ? m_componentsDir->GetValue().Trim(true).Trim(false)
        : wxString();
    wxString p = wxDirSelector(
        L("Выбор папки компонентов", "Select components folder"),
        initial);
    if (!p.IsEmpty()) {
        applyComponentsDir(p, true);
        saveSettings();
    }
}

void MainFrame::OnComponentsDirFocusLost(wxFocusEvent& e) {
    if (m_componentsDir) {
        applyComponentsDir(m_componentsDir->GetValue(), true);
        saveSettings();
    }
    e.Skip();
}

void MainFrame::OnInstallComponents(wxCommandEvent&) {
    if (m_componentsDir)
        applyComponentsDir(m_componentsDir->GetValue(), true);
    startComponentDownloads(false);
}

void MainFrame::OnUpdateYtDlp(wxCommandEvent&) {
    if (m_componentsDir)
        applyComponentsDir(m_componentsDir->GetValue(), true);
    startComponentDownloads(true);
}

void MainFrame::startComponentDownloads(bool onlyYtDlp) {
    if (m_componentInstaller.IsBusy()) return;
    if (m_activeProc != ProcType::None) {
        if (m_componentProgressLabel) {
            m_componentProgressLabel->SetForegroundColour(wxColour(220, 38, 38));
            m_componentProgressLabel->SetLabel(L(
                "Нельзя обновлять компоненты во время скачивания. Дождитесь завершения.",
                "Cannot update components while downloading. Please wait."));
        }
        return;
    }

    wxString dir = getComponentsDir();
    if (dir.IsEmpty()) {
        if (m_componentProgressLabel) {
            m_componentProgressLabel->SetForegroundColour(wxColour(220, 38, 38));
            m_componentProgressLabel->SetLabel(L(
                "Укажите папку компонентов.",
                "Select a components folder."));
        }
        return;
    }
    if (!wxDirExists(dir)) {
        if (!wxFileName::Mkdir(dir, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL)) {
            if (m_componentProgressLabel) {
                m_componentProgressLabel->SetForegroundColour(wxColour(220, 38, 38));
                m_componentProgressLabel->SetLabel(L(
                    "Не удалось создать папку компонентов.",
                    "Could not create components folder."));
            }
            return;
        }
    }

    applyComponentsDir(dir, true);

    m_componentCurrentDir = dir;
    setComponentButtonsEnabled(false);
    if (m_componentProgressLabel) {
        m_componentProgressLabel->SetForegroundColour(wxColour(37, 99, 235));
        m_componentProgressLabel->SetLabel(L("Подготовка...", "Preparing..."));
    }
    m_componentTimer.Start(250);
    m_componentInstaller.Start(this, dir, onlyYtDlp);
}

void MainFrame::OnComponentTimer(wxTimerEvent&) {
    if (!m_componentInstaller.IsBusy()) return;
    m_componentInstaller.UpdateProgress();
}

void MainFrame::finishComponentDownloads(const wxString& error) {
    m_componentTimer.Stop();
    setComponentButtonsEnabled(true);

    if (!m_componentCurrentDir.IsEmpty())
        applyComponentsDir(m_componentCurrentDir, true);
    updateComponentsStatus();

    if (m_componentProgressLabel) {
        if (!error.IsEmpty()) {
            m_componentProgressLabel->SetForegroundColour(wxColour(220, 38, 38));
            m_componentProgressLabel->SetLabel(
                L("Ошибка: ", "Error: ") + error);
        }
        else {
            m_componentProgressLabel->SetForegroundColour(wxColour(22, 163, 74));
            m_componentProgressLabel->SetLabel(L(
                "Готово: компоненты установлены и обновлены.",
                "Done: components installed and updated."));
        }
    }
    saveSettings();
}

