#include "MainFrame.h"
#include "util/AppUtils.h"
#include "util/UiUtils.h"
#include "components/ComponentInstaller.h"
#include <wx/filename.h>
#include <wx/regex.h>
#include <wx/utils.h>
#include <wx/webrequest.h>
#include <wx/mstream.h>
#include <wx/image.h>
#include <wx/log.h>
#include <wx/statbmp.h>
#include <wx/artprov.h>
#include <cmath>

#ifdef __WXMSW__
#include <windows.h>
#endif

using namespace app;
using namespace ui;

// ---------------- args ----------------
wxString MainFrame::buildOutputTemplate() const {
    wxString dir = m_outputDir->GetValue();
    dir.Replace("\\", "/");
    if (isSingleMode()) {
        return dir + "/%(title)s.%(ext)s";
    }
    return dir + "/%(playlist)s/%(playlist_index)03d - %(title)s.%(ext)s";
}

wxArrayString MainFrame::buildArgs() const {
    wxArrayString args;
    const bool audio = (m_format->GetSelection() == 0);

    if (audio) {
        args.Add("-x");
        args.Add("--audio-format"); args.Add("mp3");
        int aq = m_audioQuality->GetSelection();
        static const char* aqVals[] = { "0", "320K", "192K", "128K" };
        if (aq < 0 || aq > 3) aq = 0;
        args.Add("--audio-quality"); args.Add(aqVals[aq]);
    }
    else {
        int vq = m_videoQuality->GetSelection();
        int codec = m_videoCodec ? m_videoCodec->GetSelection() : 0;
        bool compatible = (codec <= 0);
        static const int heights[] = { 0, 2160, 1440, 1080, 720, 480, 360 };
        int h = (vq >= 1 && vq <= 6) ? heights[vq] : 0;

        wxString fmt;
        if (compatible) {
            if (h <= 0) {
                fmt = "bestvideo[vcodec^=avc1]+bestaudio[acodec^=mp4a]/"
                    "bestvideo[ext=mp4]+bestaudio[ext=m4a]/"
                    "bestvideo+bestaudio/best";
            }
            else {
                fmt = wxString::Format(
                    "bestvideo[vcodec^=avc1][height<=%d]+bestaudio[acodec^=mp4a]/"
                    "bestvideo[ext=mp4][height<=%d]+bestaudio[ext=m4a]/"
                    "bestvideo[height<=%d]+bestaudio/best[height<=%d]/best",
                    h, h, h, h);
            }
        }
        else {
            if (h <= 0) {
                fmt = "bestvideo+bestaudio/best";
            }
            else {
                fmt = wxString::Format(
                    "bestvideo[height<=%d]+bestaudio/best[height<=%d]/best",
                    h, h);
            }
        }
        args.Add("-f"); args.Add(fmt);
        args.Add("--merge-output-format"); args.Add("mp4");
    }

    if (isSingleMode()) {
        args.Add("--no-playlist");
    }
    else {
        if (!m_redownloadAll->GetValue()) {
            wxString dir = m_outputDir->GetValue();
            dir.Replace("\\", "/");
            if (!dir.IsEmpty()) {
                args.Add("--download-archive");
                args.Add(dir + "/downloaded.txt");
            }
        }
        args.Add("--ignore-errors");
    }

    args.Add("--no-overwrites");
    args.Add("--continue");
    args.Add("--concurrent-fragments"); args.Add("4");
    args.Add("--skip-unavailable-fragments");

    addCookieArgs(args);

    args.Add("--age-limit"); args.Add("99");
    args.Add("--sleep-requests");
    args.Add(wxString::Format("%.1f", m_sleepRequestsSpin->GetValue()));
    args.Add("--sleep-interval");
    args.Add(wxString::Format("%.1f", m_sleepIntervalSpin->GetValue()));
    args.Add("--embed-thumbnail");
    args.Add("--add-metadata");

    wxString deno = m_denoPath->GetValue().Trim(true).Trim(false);
    if (!deno.IsEmpty()) {
        args.Add("--js-runtime"); args.Add("deno:" + deno);
    }

    wxString ffmpegLoc = findFfmpegLocation();
    if (!ffmpegLoc.IsEmpty()) {
        args.Add("--ffmpeg-location"); args.Add(ffmpegLoc);
    }

    args.Add("-o"); args.Add(buildOutputTemplate());
    args.Add("--");
    args.Add(currentUrl());

    return args;
}

// ---------------- clear errors ----------------
void MainFrame::clearErrors() {
    for (auto& kv : m_activeRequests) {
        if (kv.second.IsOk()) kv.second.Cancel();
    }
    m_activeRequests.clear();
    m_reqIdToTrack.clear();

    if (m_errorPanel) {
        m_errorPanel->Freeze();
        if (m_errorSizer) m_errorSizer->Clear(true);
        m_errorBitmaps.clear();
        m_errorTitleLabels.clear();
        m_errorBaseTitles.clear();
        m_errorPanel->Thaw();
        m_errorPanel->FitInside();
    }
    if (m_errorsTab) m_errorsTab->Layout();

    if (m_playlistErrorLabel) {
        m_playlistErrorLabel->SetLabel("");
        m_playlistErrorLabel->Hide();
    }

    m_reportedErrorIds.clear();
    updateDetailsPaneLabel();
    refreshMainLayout();
}

// ---------------- scan (playlist only) ----------------
void MainFrame::startScan() {
    wxString exe = m_ytdlpPath->GetValue().Trim(true).Trim(false);
    wxString url = currentUrl();

    wxArrayString args;
    args.Add("--flat-playlist");
    args.Add("--ignore-errors");
    args.Add("--skip-download");
    args.Add("--print");

    wxString tpl = "%(id)s\t%(title)s\t%(uploader)s\t%(thumbnail)s\t%(playlist_index)s";
    args.Add(tpl);

    addCookieArgs(args);
    args.Add("--");
    args.Add(url);

    wxString cmd = quoteArg(exe);
    for (const auto& a : args) cmd += " " + quoteArg(a);

    m_log->AppendText(L("=== Сканирование плейлиста ===\n",
        "=== Scanning playlist ===\n"));
    m_log->AppendText("> " + cmd + "\n");

    setPlaylistState(PlaylistState::Scanning);
    m_playlistGauge->SetRange(100);
    m_playlistGauge->SetValue(0);

    m_activeProc = ProcType::Scan;
    m_startBtn->Enable(false);
    m_stopBtn->Enable(true);
    m_pauseBtn->Enable(true);
    m_paused = false;
    updatePauseButton();

    if (m_scanProcess) { delete m_scanProcess; m_scanProcess = nullptr; }
    m_scanProcess = new wxProcess(this);
    m_scanProcess->Redirect();
    m_scanProcess->Bind(wxEVT_END_PROCESS, &MainFrame::OnScanTerminate, this);

    m_scanBuffer.Clear();
    m_trackInfo.clear();
    m_scanLineCount = 0;

    wxExecute(cmd, wxEXEC_ASYNC, m_scanProcess);
    m_timer.Start(200);
}

void MainFrame::parseScanLine(const wxString& line) {
    if (line.IsEmpty()) return;
    if (line.StartsWith("ERROR:") || line.StartsWith("WARNING:")) {
        m_log->AppendText("[scan] " + line + "\n");
        return;
    }

    wxArrayString parts = wxSplit(line, '\t', '\0');
    if (parts.GetCount() < 4) {
        if (!line.StartsWith("[download]"))
            m_log->AppendText("[scan] " + line + "\n");
        return;
    }

    TrackInfo info;
    info.id = parts[0].Trim(true).Trim(false);
    info.title = parts[1].Trim(true).Trim(false);
    info.uploader = parts[2].Trim(true).Trim(false);
    info.thumbnailUrl = parts[3].Trim(true).Trim(false);
    if (parts.GetCount() >= 5) {
        long idx = 0;
        wxString raw = parts[4].Trim(true).Trim(false);
        if (raw != "NA" && raw.ToLong(&idx))
            info.playlistIndex = (int)idx;
    }

    if (info.thumbnailUrl.IsEmpty() && info.id.length() == 11) {
        info.thumbnailUrl = "https://i.ytimg.com/vi/" + info.id + "/hqdefault.jpg";
    }

    m_scanLineCount++;
    if (info.playlistIndex == 0)
        info.playlistIndex = m_scanLineCount;

    m_trackInfo[info.id] = info;

    if (m_trackInfo.size() % 10 == 0) {
        setPlaylistState(PlaylistState::ScanningFound);
    }
}

void MainFrame::OnScanTerminate(wxProcessEvent& event) {
    wxProcess* p = m_scanProcess;
    m_scanProcess = nullptr;

    if (p) {
        auto readOne = [&](wxInputStream* s) {
            if (!s || !s->CanRead()) return;
            char buf[4096];
            while (s->CanRead()) {
                size_t n = s->Read(buf, sizeof(buf)).LastRead();
                if (n == 0) break;
                m_scanBuffer += wxString::FromUTF8(buf, n);
            }
            };
        readOne(p->GetInputStream());
        readOne(p->GetErrorStream());
        CallAfter([p]() { delete p; });
    }

    while (true) {
        int pos = m_scanBuffer.Find('\n');
        if (pos == wxNOT_FOUND) break;
        wxString line = m_scanBuffer.Left(pos);
        m_scanBuffer = m_scanBuffer.Mid(pos + 1);
        line.Trim(true).Trim(false);
        if (!line.IsEmpty()) parseScanLine(line);
    }
    if (!m_scanBuffer.Trim(true).Trim(false).IsEmpty()) {
        parseScanLine(m_scanBuffer.Trim(true).Trim(false));
    }
    m_scanBuffer.Clear();

    m_timer.Stop();
    m_pauseBtn->Enable(false);
    m_paused = false;
    updatePauseButton();

    if (m_stoppedByUser) {
        m_log->AppendText(L("=== Сканирование остановлено пользователем ===\n",
            "=== Scan stopped by user ===\n"));
        setPlaylistState(PlaylistState::Stopped);
        m_stoppedByUser = false;
        m_activeProc = ProcType::None;
        m_startBtn->Enable(true);
        m_stopBtn->Enable(false);
        return;
    }

    m_log->AppendText(wxString::Format(
        L("=== Сканирование завершено (код %d), найдено %d треков ===\n",
            "=== Scan finished (code %d), found %d tracks ===\n"),
        event.GetExitCode(), (int)m_trackInfo.size()));

    if (event.GetExitCode() != 0 && m_trackInfo.empty()) {
        addPlaylistError(wxString::Format(
            L("Не удалось получить список треков (код выхода %d). Проверьте URL и cookies.",
                "Failed to get track list (exit code %d). Check URL and cookies."),
            event.GetExitCode()));
    }

    m_activeProc = ProcType::None;
    startDownload();
}

// ---------------- download ----------------
void MainFrame::startDownload() {
    m_activeProc = ProcType::Download;
    m_startBtn->Enable(false);
    m_stopBtn->Enable(true);
    m_pauseBtn->Enable(true);
    m_paused = false;
    updatePauseButton();

    m_totalItems = 0;
    m_currentItem = 0;
    m_buffer.Clear();
    m_itemNumberById.clear();
    m_lastExtractedId.Clear();

    bool single = isSingleMode();
    if (single) {
        m_playlistLabel->Hide();
        m_playlistGauge->Hide();
        m_videoGauge->SetValue(0);
        setVideoState(VideoState::Preparing);
    }
    else {
        m_playlistLabel->Show();
        m_playlistGauge->Show();
        m_playlistGauge->SetRange(100);
        m_playlistGauge->SetValue(0);
        m_videoGauge->SetValue(0);
        m_playlistState = PlaylistState::Preparing;
        m_videoState = VideoState::Idle;
        refreshStatusLabels();
    }

    wxString exe = m_ytdlpPath->GetValue().Trim(true).Trim(false);
    wxString cmd = quoteArg(exe);
    for (const auto& a : buildArgs()) cmd += " " + quoteArg(a);

    m_log->AppendText(L("=== Скачивание ===\n", "=== Download ===\n"));
    m_log->AppendText("> " + cmd + "\n");

    if (m_process) { delete m_process; m_process = nullptr; }
    m_process = new wxProcess(this);
    m_process->Redirect();
    m_process->Bind(wxEVT_END_PROCESS, &MainFrame::OnProcessTerminate, this);

    m_running = true;

    if (wxExecute(cmd, wxEXEC_ASYNC, m_process) == 0) {
        m_log->AppendText(L("!!! Не удалось запустить процесс\n",
            "!!! Failed to start process\n"));
        delete m_process; m_process = nullptr;
        m_running = false;
        m_activeProc = ProcType::None;
        m_startBtn->Enable(true);
        m_stopBtn->Enable(false);
        m_pauseBtn->Enable(false);
        updatePauseButton();
        return;
    }
    m_timer.Start(200);
}

// ---------------- start / stop / pause ----------------
void MainFrame::OnStart(wxCommandEvent&) {
    if (m_activeProc != ProcType::None) return;
    m_stoppedByUser = false;
    m_paused = false;

    if (currentUrl().IsEmpty()) {
        wxMessageBox(L("Введите URL", "Enter URL"),
            L("Нет URL", "No URL"), wxOK | wxICON_WARNING);
        return;
    }
    if (m_outputDir->GetValue().Trim(true).Trim(false).IsEmpty()) {
        wxMessageBox(L("Укажите папку вывода", "Select output directory"),
            L("Нет папки", "No folder"), wxOK | wxICON_WARNING);
        return;
    }

    wxString exe = m_ytdlpPath->GetValue().Trim(true).Trim(false);
    if (!findExecutable(exe)) {
        wxMessageBox(L("Не найден исполняемый файл:\n",
            "Executable not found:\n") + exe,
            L("yt-dlp не найден", "yt-dlp not found"),
            wxOK | wxICON_WARNING);
        return;
    }

    saveSettings();

    m_log->Clear();
    clearErrors();
    m_trackInfo.clear();

    if (isSingleMode()) {
        startDownload();
    }
    else {
        startScan();
    }
}

void MainFrame::OnStop(wxCommandEvent&) {
    if (m_activeProc == ProcType::None) return;

    m_log->AppendText(L("=== Остановка ===\n", "=== Stopping ===\n"));
    m_stoppedByUser = true;

    wxProcess* p = nullptr;
    if (m_activeProc == ProcType::Scan)          p = m_scanProcess;
    else if (m_activeProc == ProcType::Download) p = m_process;

    if (p) {
        if (m_paused) {
            setProcessTreeSuspended((DWORD)p->GetPid(), false);
            m_paused = false;
        }
        wxKill(p->GetPid(), wxSIGKILL);
    }

    m_pauseBtn->Enable(false);
    updatePauseButton();
}

void MainFrame::OnPause(wxCommandEvent&) {
    if (m_activeProc == ProcType::None) return;

    wxProcess* p = (m_activeProc == ProcType::Scan) ? m_scanProcess : m_process;
    if (!p) return;

    DWORD pid = (DWORD)p->GetPid();
    if (!m_paused) {
        if (setProcessTreeSuspended(pid, true)) {
            m_paused = true;
            m_log->AppendText(L("=== Пауза ===\n", "=== Paused ===\n"));
        }
    }
    else {
        setProcessTreeSuspended(pid, false);
        m_paused = false;
        m_log->AppendText(L("=== Продолжение ===\n", "=== Resumed ===\n"));
    }

    updatePauseButton();
    refreshStatusLabels();
}

// ---------------- timer ----------------
void MainFrame::OnTimer(wxTimerEvent&) {
    auto drain = [](wxProcess* p, wxString& buf) {
        if (!p) return;
        auto readOne = [&](wxInputStream* s) {
            if (!s || !s->CanRead()) return;
            char tmp[8192];
            while (s->CanRead()) {
                size_t n = s->Read(tmp, sizeof(tmp)).LastRead();
                if (n == 0) break;
                buf += wxString::FromUTF8(tmp, n);
            }
            };
        readOne(p->GetInputStream());
        readOne(p->GetErrorStream());
        };

    if (m_activeProc == ProcType::Scan && m_scanProcess) {
        drain(m_scanProcess, m_scanBuffer);
        while (true) {
            int pos = m_scanBuffer.Find('\n');
            if (pos == wxNOT_FOUND) break;
            wxString line = m_scanBuffer.Left(pos);
            m_scanBuffer = m_scanBuffer.Mid(pos + 1);
            line.Trim(true).Trim(false);
            if (!line.IsEmpty()) parseScanLine(line);
        }
        return;
    }

    if (m_activeProc == ProcType::Download && m_process) {
        drain(m_process, m_buffer);
        processBuffer();
    }
}

void MainFrame::processBuffer() {
    while (true) {
        int posN = m_buffer.Find('\n');
        int posR = m_buffer.Find('\r');
        int pos = -1;
        if (posN != wxNOT_FOUND && posR != wxNOT_FOUND) pos = wxMin(posN, posR);
        else if (posN != wxNOT_FOUND) pos = posN;
        else if (posR != wxNOT_FOUND) pos = posR;
        if (pos == wxNOT_FOUND) break;

        wxString line = m_buffer.Left(pos);
        m_buffer = m_buffer.Mid(pos + 1);
        line.Trim(true).Trim(false);
        if (!line.IsEmpty()) parseLine(line);
    }
}

// ---------------- parser ----------------
void MainFrame::parseLine(const wxString& line) {
    static const wxRegEx progRe("^\\[download\\]\\s+[\\d.]+%\\s+of\\b");
    if (!progRe.Matches(line)) {
        m_log->AppendText(line + "\n");
    }

    {
        bool isError = false, isWarning = false;
        wxString work = line;
        if (work.StartsWith("ERROR:")) {
            isError = true;
            work = work.Mid(6).Trim(false);
        }
        else if (work.StartsWith("WARNING:")) {
            isWarning = true;
            work = work.Mid(8).Trim(false);
        }

        if (isError || isWarning) {
            wxString extractor, id, reason;
            static const wxRegEx exRe("^\\[([^\\]]+)\\]\\s+(\\S+?):\\s*(.*)$");
            if (exRe.Matches(work)) {
                extractor = exRe.GetMatch(work, 1);
                id = exRe.GetMatch(work, 2);
                reason = exRe.GetMatch(work, 3);
            }
            else {
                reason = work;
            }

            wxString lowEx = extractor.Lower();
            bool isPlaylistEx = lowEx.Contains(":tab") || lowEx.Contains("playlist");
            bool idLooksLikePlaylist = id.length() > 20;

            if (isPlaylistEx || idLooksLikePlaylist) {
                if (isError) addPlaylistError(reason);
            }
            else if (isError && !id.IsEmpty()) {
                if (reason.IsEmpty())
                    reason = L("Видео недоступно", "Video unavailable");
                int idx = 0;
                auto mit = m_itemNumberById.find(id);
                if (mit != m_itemNumberById.end()) {
                    idx = mit->second;
                }
                else if (id == m_lastExtractedId) {
                    idx = m_currentItem;
                }
                addErrorRow(id, reason, idx);
            }
            else if (isError) {
                addPlaylistError(reason);
            }
            return;
        }
    }

    static const wxRegEx extractingRe("Extracting URL:.*[?&]v=([A-Za-z0-9_-]{11})");
    if (extractingRe.Matches(line)) {
        wxString vid = extractingRe.GetMatch(line, 1);
        m_lastExtractedId = vid;
        m_itemNumberById[vid] = m_currentItem;
        updateErrorIndex(vid, m_currentItem);
        return;
    }

    static const wxRegEx itemRe("Downloading (?:item|video)\\s+(\\d+)\\s+of\\s+(\\d+)");
    if (itemRe.Matches(line)) {
        long current = 0, total = 0;
        itemRe.GetMatch(line, 1).ToLong(&current);
        itemRe.GetMatch(line, 2).ToLong(&total);

        m_currentItem = (int)current;
        if (m_totalItems != total) {
            m_totalItems = (int)total;
            m_playlistGauge->SetRange(m_totalItems);
        }
        m_playlistGauge->SetValue(m_currentItem - 1);
        setPlaylistState(PlaylistState::Item);
        m_videoGauge->SetValue(0);
        return;
    }

    static const wxRegEx destRe("^\\[download\\]\\s+Destination:\\s*(.+)$");
    if (destRe.Matches(line)) {
        wxString dest = destRe.GetMatch(line, 1);
        m_currentVideoName = wxFileName(dest).GetFullName();
        setVideoState(VideoState::Downloading);
        m_videoGauge->SetValue(0);
        return;
    }

    static const wxRegEx pctRe("^\\[download\\]\\s+([\\d.]+)%\\s+of\\b");
    if (pctRe.Matches(line)) {
        double pct = 0;
        pctRe.GetMatch(line, 1).ToDouble(&pct);
        m_videoGauge->SetValue((int)(pct + 0.5));
        return;
    }

    if (line.Contains("has already been downloaded")) {
        if (!isSingleMode() && m_totalItems > 0 && m_currentItem > 0) {
            m_playlistGauge->SetValue(wxMin(m_currentItem, m_totalItems));
        }
        return;
    }

    static const wxRegEx plRe("^\\[download\\]\\s+Downloading playlist:\\s*(.+)$");
    if (plRe.Matches(line)) {
        setPlaylistState(PlaylistState::Name, plRe.GetMatch(line, 1));
        return;
    }
}

// ---------------- errors UI ----------------
void MainFrame::addPlaylistError(const wxString& reason) {
    wxString prefix = isSingleMode()
        ? L("Ошибка: ", "Error: ")
        : L("Ошибка плейлиста: ", "Playlist error: ");

    wxString cur = m_playlistErrorLabel->GetLabel();
    if (cur.IsEmpty()) {
        m_playlistErrorLabel->SetLabel(prefix + reason);
    }
    else {
        m_playlistErrorLabel->SetLabel(cur + "\n" + reason);
    }
    m_playlistErrorLabel->Wrap(900);
    m_playlistErrorLabel->Show();
    refreshMainLayout();
}

void MainFrame::addErrorRow(const wxString& trackId, const wxString& reason,
    int fallbackIndex) {
    if (!m_errorPanel || !m_errorSizer || !m_errorsTab) return;
    if (m_reportedErrorIds.count(trackId)) return;
    m_reportedErrorIds.insert(trackId);

    auto it = m_trackInfo.find(trackId);
    wxString title = (it != m_trackInfo.end()) ? it->second.title : wxString();
    wxString uploader = (it != m_trackInfo.end()) ? it->second.uploader : wxString();
    wxString thumb = (it != m_trackInfo.end()) ? it->second.thumbnailUrl : wxString();
    int      scanIdx = (it != m_trackInfo.end()) ? it->second.playlistIndex : 0;

    int index = 0;
    if (fallbackIndex > 0)  index = fallbackIndex;
    else if (scanIdx > 0)   index = scanIdx;

    wxString baseTitle = normalizeUnavailableTitle(title);
    wxString displayTitle = baseTitle;
    if (index > 0) displayTitle = wxString::Format("#%d — %s", index, baseTitle);

    wxString subtitle;
    if (!isNaString(uploader))       subtitle = uploader;
    else if (!isNaString(trackId))   subtitle = trackId;
    else                             subtitle = L("ID неизвестен", "Unknown ID");

    wxString displayReason = reason;
    displayReason.Trim(true).Trim(false);
    if (isNaString(displayReason))
        displayReason = L("Видео недоступно", "Video unavailable");

    auto* row = new wxPanel(m_errorPanel);
    row->SetBackgroundColour(m_errorPanel->GetBackgroundColour());
    auto* rowSizer = new wxBoxSizer(wxHORIZONTAL);

    auto* bmp = new wxStaticBitmap(row, wxID_ANY,
        makeUnavailableBitmap(64, 64),
        wxDefaultPosition, wxSize(64, 64));
    rowSizer->Add(bmp, 0, wxALL, 6);

    auto* textSizer = new wxBoxSizer(wxVERTICAL);

    wxFont uiFont = makeUIFont();
    wxFont boldFont = uiFont; boldFont.SetWeight(wxFONTWEIGHT_BOLD);
    wxFont italicFont = uiFont; italicFont.SetStyle(wxFONTSTYLE_ITALIC);

    auto* titleLabel = new wxStaticText(row, wxID_ANY, displayTitle,
        wxDefaultPosition, wxDefaultSize,
        wxST_NO_AUTORESIZE);
    titleLabel->SetFont(boldFont);
    titleLabel->SetForegroundColour(wxColour(31, 41, 55));
    titleLabel->Wrap(700);
    textSizer->Add(titleLabel, 0, wxBOTTOM, 2);

    auto* subLabel = new wxStaticText(row, wxID_ANY, subtitle,
        wxDefaultPosition, wxDefaultSize,
        wxST_NO_AUTORESIZE);
    subLabel->SetFont(italicFont);
    subLabel->SetForegroundColour(wxColour(90, 90, 90));
    textSizer->Add(subLabel, 0, wxBOTTOM, 2);

    auto* reasonLabel = new wxStaticText(row, wxID_ANY, displayReason,
        wxDefaultPosition, wxDefaultSize,
        wxST_NO_AUTORESIZE);
    reasonLabel->SetFont(uiFont);
    reasonLabel->SetForegroundColour(wxColour(185, 28, 28));
    reasonLabel->Wrap(700);
    textSizer->Add(reasonLabel, 0, wxEXPAND);

    rowSizer->Add(textSizer, 1, wxALL | wxEXPAND, 6);
    row->SetSizer(rowSizer);

    m_errorSizer->Add(row, 0, wxEXPAND | wxALL, 4);
    m_errorPanel->Layout();
    m_errorPanel->FitInside();
    m_errorsTab->Layout();

    m_errorTitleLabels[trackId] = titleLabel;
    m_errorBaseTitles[trackId] = baseTitle;

    updateDetailsPaneLabel();

    if (!thumb.IsEmpty()) {
        m_errorBitmaps[trackId] = bmp;
        loadThumbnail(thumb, trackId);
    }
}

void MainFrame::updateErrorIndex(const wxString& id, int newIndex) {
    if (newIndex <= 0) return;
    auto itLbl = m_errorTitleLabels.find(id);
    if (itLbl == m_errorTitleLabels.end() || !itLbl->second) return;
    auto itBase = m_errorBaseTitles.find(id);
    if (itBase == m_errorBaseTitles.end()) return;

    itLbl->second->SetLabel(
        wxString::Format("#%d — %s", newIndex, itBase->second));
    itLbl->second->Wrap(700);

    if (m_errorPanel) {
        m_errorPanel->Layout();
        m_errorPanel->FitInside();
    }
    if (m_errorsTab) m_errorsTab->Layout();
}

// ---------------- thumbnails ----------------
void MainFrame::loadThumbnail(const wxString& url, const wxString& trackId) {
    wxWebRequest req = wxWebSession::GetDefault().CreateRequest(this, url);
    if (!req.IsOk()) return;
    req.SetHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64)");

    int id = req.GetId();
    m_reqIdToTrack[id] = trackId;

    auto it = m_activeRequests.emplace(id, req).first;
    it->second.Start();
}

void MainFrame::OnThumbnailDone(wxWebRequestEvent& e) {
    int id = e.GetId();
    if (m_componentInstaller.HandleWebRequestEvent(e))
        return;
    wxWebRequest::State state = e.GetState();

    if (state == wxWebRequest::State_Completed) {
        auto tit = m_reqIdToTrack.find(id);
        if (tit != m_reqIdToTrack.end()) {
            wxString trackId = tit->second;
            m_reqIdToTrack.erase(tit);

            wxInputStream* stream = e.GetResponse().GetStream();
            if (stream) {
                wxMemoryOutputStream memOut;
                stream->Read(memOut);

                wxMemoryInputStream memIn(memOut);
                wxLogNull noLog;
                wxImage img;
                if (img.LoadFile(memIn, wxBITMAP_TYPE_ANY) && img.IsOk()) {
                    int w = img.GetWidth();
                    int h = img.GetHeight();
                    if (w > 0 && h > 0) {
                        double scale = wxMin(64.0 / w, 64.0 / h);
                        if (scale < 1.0) {
                            img.Rescale((int)(w * scale), (int)(h * scale),
                                wxIMAGE_QUALITY_HIGH);
                        }
                        auto it = m_errorBitmaps.find(trackId);
                        if (it != m_errorBitmaps.end() && it->second) {
                            it->second->SetBitmap(wxBitmap(img));
                            it->second->Refresh();
                            if (m_errorPanel) m_errorPanel->FitInside();
                        }
                    }
                }
            }
        }
    }
    else if (state == wxWebRequest::State_Failed ||
        state == wxWebRequest::State_Cancelled) {
        m_reqIdToTrack.erase(id);
    }

    if (state == wxWebRequest::State_Completed ||
        state == wxWebRequest::State_Failed ||
        state == wxWebRequest::State_Cancelled) {
        CallAfter([this, id]() {
            m_activeRequests.erase(id);
            });
    }
}

// ---------------- finish ----------------
void MainFrame::OnProcessTerminate(wxProcessEvent& event) {
    m_timer.Stop();
    m_running = false;
    m_startBtn->Enable(true);
    m_stopBtn->Enable(false);
    m_pauseBtn->Enable(false);
    m_paused = false;
    updatePauseButton();

    wxProcess* p = m_process;
    m_process = nullptr;

    if (p) {
        auto readOne = [&](wxInputStream* s) {
            if (!s || !s->CanRead()) return;
            char buf[4096];
            while (s->CanRead()) {
                size_t n = s->Read(buf, sizeof(buf)).LastRead();
                if (n == 0) break;
                m_buffer += wxString::FromUTF8(buf, n);
            }
            };
        readOne(p->GetInputStream());
        readOne(p->GetErrorStream());
        processBuffer();
        CallAfter([p]() { delete p; });
    }
    if (!m_buffer.IsEmpty()) processBuffer();

    bool wasStopped = m_stoppedByUser;
    m_stoppedByUser = false;

    if (wasStopped) {
        m_log->AppendText(L("=== Остановлено пользователем ===\n",
            "=== Stopped by user ===\n"));
        if (isSingleMode()) {
            setVideoState(VideoState::Stopped);
        }
        else {
            setPlaylistState(PlaylistState::Stopped);
        }
    }
    else if (isSingleMode()) {
        if (event.GetExitCode() == 0) {
            m_log->AppendText(L("=== Скачивание завершено ===\n",
                "=== Download complete ===\n"));
            setVideoState(VideoState::Completed);
            m_videoGauge->SetValue(100);
        }
        else {
            m_log->AppendText(L("=== Скачивание не удалось ===\n",
                "=== Download failed ===\n"));
            setVideoState(VideoState::Failed);
            if (m_reportedErrorIds.empty()
                && m_playlistErrorLabel->GetLabel().IsEmpty()) {
                addPlaylistError(L("Не удалось скачать видео",
                    "Failed to download video"));
            }
        }
    }
    else {
        if (event.GetExitCode() <= 1) {
            m_log->AppendText(L("=== Скачивание завершено ===\n",
                "=== Download complete ===\n"));
            if (m_totalItems > 0) {
                m_playlistGauge->SetRange(m_totalItems);
                m_playlistGauge->SetValue(m_totalItems);
                m_playlistState = PlaylistState::CompletedCount;
            }
            else {
                m_playlistGauge->SetRange(100);
                m_playlistGauge->SetValue(100);
                m_playlistState = PlaylistState::Completed;
            }
            m_videoGauge->SetValue(100);
            m_videoState = VideoState::Completed;
            refreshStatusLabels();
        }
        else {
            m_log->AppendText(wxString::Format(
                L("=== Завершено с ошибкой (код %d) ===\n",
                    "=== Finished with error (code %d) ===\n"),
                event.GetExitCode()));
            if (m_playlistErrorLabel->GetLabel().IsEmpty()
                && m_reportedErrorIds.empty()) {
                addPlaylistError(wxString::Format(
                    L("yt-dlp завершился с кодом %d", "yt-dlp exited with code %d"),
                    event.GetExitCode()));
            }
        }
    }

    m_activeProc = ProcType::None;
}
