#include "MainFrame.h"
#include "util/AppUtils.h"
#include "util/UiUtils.h"
#include "components/ComponentInstaller.h"
#include <wx/filedlg.h>
#include <wx/dirdlg.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>
#include <wx/config.h>
#include <wx/intl.h>
#include <wx/utils.h>
#include <wx/statbmp.h>
#include <wx/artprov.h>
#include <wx/settings.h>

using namespace app;
using namespace ui;

// ---------------- i18n helpers ----------------
wxString MainFrame::L(const wxString& ru, const wxString& en) const {
    return (m_lang == Lang::En) ? en : ru;
}

wxStaticText* MainFrame::makeLabel(wxWindow* parent,
    const wxString& ru, const wxString& en) {
    auto* lbl = new wxStaticText(parent, wxID_ANY, L(ru, en));
    m_labelTrans.push_back({ lbl, ru, en });
    return lbl;
}

wxStaticBitmap* MainFrame::createHelpIcon(wxWindow* parent,
    const wxString& ruTip,
    const wxString& enTip) {
    wxBitmap bmp = wxArtProvider::GetBitmap(wxART_QUESTION, wxART_BUTTON,
        wxSize(16, 16));
    auto* icon = new wxStaticBitmap(parent, wxID_ANY, bmp);
    m_tipTrans.push_back({ icon, ruTip, enTip });
    icon->SetToolTip(L(ruTip, enTip));
    return icon;
}

void MainFrame::addTip(wxWindow* ctrl,
    const wxString& ruTip, const wxString& enTip) {
    if (!ctrl) return;
    m_tipTrans.push_back({ ctrl, ruTip, enTip });
    ctrl->SetToolTip(L(ruTip, enTip));
}

void MainFrame::setCollapsibleLabel(FlatCollapsiblePane* pane,
    const wxString& label) {
    if (!pane) return;
    pane->SetLabel(label);
    if (pane->GetParent()) pane->GetParent()->Layout();
}

bool MainFrame::isSingleMode() const {
    return m_modeBook && m_modeBook->GetSelection() == 1;
}

wxString MainFrame::currentUrl() const {
    if (isSingleMode()) {
        wxString s = m_singleVideoUrl ? m_singleVideoUrl->GetValue() : wxString();
        s.Trim(true).Trim(false);
        return s;
    }
    wxString s = m_playlistUrl ? m_playlistUrl->GetValue() : wxString();
    s.Trim(true).Trim(false);
    return s;
}

wxString MainFrame::normalizeUnavailableTitle(const wxString& t) const {
    if (isNaString(t)) return L("Видео недоступно", "Video unavailable");
    wxString s = t;
    s.Trim(true).Trim(false);
    wxString low = s.Lower();
    if (low.Contains("deleted") || low.Contains("removed"))
        return L("Видео удалено", "Video deleted");
    if (low.Contains("private"))
        return L("Видео приватное", "Private video");
    if (low.Contains("unavailable") || low.Contains("not available"))
        return L("Видео недоступно", "Video unavailable");
    return s;
}

void MainFrame::refreshMainLayout() {
    if (!m_mainPanel) return;
    m_mainPanel->Layout();
    m_mainPanel->FitInside();
    m_mainPanel->Refresh();
    m_mainPanel->Update();
}

// ---------------- ctor ----------------
MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "yt-dlp GUI",
        wxDefaultPosition, wxSize(1060, 920)),
    m_timer(this) {

    SetIcon(wxIcon(wxT("APP_ICON"), wxBITMAP_TYPE_ICO_RESOURCE));

    const wxColour colBg(245, 247, 250);
    const wxColour colCard(255, 255, 255);
    const wxColour colText(31, 41, 55);
    const wxColour colMuted(107, 114, 128);
    const wxColour colAccent(37, 99, 235);
    const wxColour colGreen(22, 163, 74);
    const wxColour colGreenHover(21, 128, 61);
    const wxColour colRed(220, 38, 38);
    const wxColour colRedHover(185, 28, 28);

    auto* panel = new wxScrolledWindow(this, wxID_ANY,
        wxDefaultPosition, wxDefaultSize,
        wxVSCROLL);
    panel->SetScrollRate(0, 12);
    panel->SetBackgroundColour(colBg);
    m_mainPanel = panel;
    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    // ---------- Верхний баннер ----------
    {
        auto* header = new wxPanel(panel, wxID_ANY);
        header->SetBackgroundColour(colCard);
        auto* headerSizer = new wxBoxSizer(wxHORIZONTAL);

        auto* titleCol = new wxBoxSizer(wxVERTICAL);
        auto* title = new wxStaticText(header, wxID_ANY, "yt-dlp GUI");
        {
            wxFont tf = title->GetFont();
            tf.SetPointSize(14);
            tf.SetWeight(wxFONTWEIGHT_BOLD);
            title->SetFont(tf);
            title->SetForegroundColour(colText);
        }
        m_subtitleLabel = makeLabel(header,
            "Загрузчик плейлистов и видео",
            "Playlist & video downloader");
        {
            wxFont sf = m_subtitleLabel->GetFont();
            sf.SetPointSize(9);
            m_subtitleLabel->SetFont(sf);
            m_subtitleLabel->SetForegroundColour(colMuted);
        }
        titleCol->Add(title, 0, wxBOTTOM, 2);
        titleCol->Add(m_subtitleLabel, 0);
        headerSizer->Add(titleCol, 1, wxALIGN_CENTER_VERTICAL | wxALL, 12);

        m_langRuBtn = new wxBitmapToggleButton(header, wxID_ANY,
            makeLangBitmap(false), wxDefaultPosition, wxDefaultSize,
            wxBU_EXACTFIT);
        m_langEnBtn = new wxBitmapToggleButton(header, wxID_ANY,
            makeLangBitmap(true), wxDefaultPosition, wxDefaultSize,
            wxBU_EXACTFIT);
        m_langRuBtn->SetToolTip("Русский язык");
        m_langEnBtn->SetToolTip("English language");

        headerSizer->Add(m_langRuBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
        headerSizer->Add(m_langEnBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);
        header->SetSizer(headerSizer);
        mainSizer->Add(header, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);

        m_langRuBtn->Bind(wxEVT_TOGGLEBUTTON, [this](wxCommandEvent&) {
            if (m_lang == Lang::Ru) { m_langRuBtn->SetValue(true); return; }
            m_lang = Lang::Ru;
            m_langRuBtn->SetValue(true);
            m_langEnBtn->SetValue(false);
            applyLanguage();
            saveSettings();
            });
        m_langEnBtn->Bind(wxEVT_TOGGLEBUTTON, [this](wxCommandEvent&) {
            if (m_lang == Lang::En) { m_langEnBtn->SetValue(true); return; }
            m_lang = Lang::En;
            m_langEnBtn->SetValue(true);
            m_langRuBtn->SetValue(false);
            applyLanguage();
            saveSettings();
            });
    }

    // ---------- Тексты подсказок ----------
    const wxString ruTipYtdlp =
        "Путь к исполняемому файлу yt-dlp.exe.\n"
        "Скачать: https://github.com/yt-dlp/yt-dlp/releases";
    const wxString enTipYtdlp =
        "Path to yt-dlp.exe.\n"
        "Download: https://github.com/yt-dlp/yt-dlp/releases";

    const wxString ruTipDeno =
        "Deno используется yt-dlp как JS-рантайм — нужен для корректного\n"
        "извлечения ссылок с YouTube (обход Signature/nsig).\n"
        "Скачать: https://deno.land/  (обычно достаточно deno.exe без установки).";
    const wxString enTipDeno =
        "Deno is used by yt-dlp as a JS runtime — needed for proper\n"
        "YouTube URL extraction (Signature/nsig handling).\n"
        "Download: https://deno.land/  (usually deno.exe alone is enough).";

    const wxString ruTipCookiesFile =
        "Файл cookies.txt в формате Netscape.\n"
        "Нужен для контента под авторизацией: возрастные ограничения,\n"
        "приватные видео, участники/подписки.\n"
        "Экспорт: расширение браузера «Get cookies.txt LOCALLY».";
    const wxString enTipCookiesFile =
        "cookies.txt file in Netscape format.\n"
        "Needed for authorized content: age restrictions,\n"
        "private videos, members-only/subscriptions.\n"
        "Export: browser extension “Get cookies.txt LOCALLY”.";

    const wxString ruTipOutput =
        "Папка, куда сохраняются файлы.\n"
        "Для плейлиста внутри автоматически создаётся подпапка с именем плейлиста.\n"
        "Архив downloaded.txt хранится в корне этой папки.";
    const wxString enTipOutput =
        "Folder where files are saved.\n"
        "For playlists, a subfolder named after the playlist is created automatically.\n"
        "downloaded.txt archive is stored in the root of this folder.";

    const wxString ruTipBrowserCookies =
        "Вместо cookies.txt брать куки напрямую из установленного браузера.\n"
        "Полезно, если вы уже залогинены в YouTube в браузере.\n"
        "Firefox и Chrome часто держат базу кук заблокированной — браузер лучше закрыть.\n"
        "Chrome/Edge/Brave/Vivaldi/Opera на новых версиях Windows шифруют куки\n"
        "(App-Bound Encryption), и yt-dlp может их не прочитать\n"
        "(«Could not copy Chrome cookie database» / «Failed to decrypt with DPAPI»).\n"
        "Если возрастные видео не скачиваются — подтяните куки из Firefox\n"
        "(у него нет хромовской системы шифрования) или правильно экспортируйте cookies.txt\n"
        "из приватного окна: войти в совершеннолетний аккаунт, открыть youtube.com/robots.txt,\n"
        "экспортировать куки расширением и закрыть окно, не выходя из аккаунта.";
    const wxString enTipBrowserCookies =
        "Take cookies directly from an installed browser instead of cookies.txt.\n"
        "Useful if you're already logged into YouTube in the browser.\n"
        "Firefox and Chrome often lock the cookie database — better close the browser.\n"
        "Chrome/Edge/Brave/Vivaldi/Opera on recent Windows versions encrypt cookies\n"
        "(App-Bound Encryption), so yt-dlp may fail to read them\n"
        "(“Could not copy Chrome cookie database” / “Failed to decrypt with DPAPI”).\n"
        "If age-restricted videos fail to download — use cookies from Firefox\n"
        "(it doesn't use Chrome's encryption) or export cookies.txt properly\n"
        "from a private window: sign in to an adult account, open youtube.com/robots.txt,\n"
        "export cookies with an extension and close the window without signing out.";

    const wxString ruTipFormat =
        "Аудио: извлекает звук и конвертирует в MP3.\n"
        "Видео: скачивает видео+аудио и склеивает в MP4.";
    const wxString enTipFormat =
        "Audio: extracts sound and converts to MP3.\n"
        "Video: downloads video+audio and merges into MP4.";

    const wxString ruTipVideoCodec =
        "Кодек видео и аудио для MP4.\n"
        "«Совместимый (H.264/AAC)» — открывается в стандартном проигрывателе Windows\n"
        "и на большинстве устройств.\n"
        "«Максимальное качество (AV1/Opus)» — лучшее качество YouTube, но нужен\n"
        "плеер с поддержкой AV1/Opus (VLC, mpv) или расширения кодеков Windows.";
    const wxString enTipVideoCodec =
        "Video and audio codecs for MP4.\n"
        "“Compatible (H.264/AAC)” — plays in Windows Media Player and most devices.\n"
        "“Maximum quality (AV1/Opus)” — best YouTube quality, but requires\n"
        "a player with AV1/Opus support (VLC, mpv) or Windows codec extensions.";

    const wxString ruTipUrlPlaylist =
        "Ссылка на плейлист YouTube Music или обычный YouTube-плейлист.";
    const wxString enTipUrlPlaylist =
        "URL of a YouTube Music playlist or regular YouTube playlist.";

    const wxString ruTipUrlVideo =
        "Ссылка на одно видео/трек (watch?v=...).\n"
        "Скачивается напрямую в папку вывода, без подпапки плейлиста.";
    const wxString enTipUrlVideo =
        "URL of a single video/track (watch?v=...).\n"
        "Saved directly into the output folder, without a playlist subfolder.";

    const wxString ruTipRedownload =
        "Отключает архив downloaded.txt и проверяет наличие файлов\n"
        "в папке напрямую (старая система).\n"
        "Нужно, если трек случайно удалили или переименовали и вы хотите\n"
        "скачать его снова. Существующие файлы не перезаписываются.";
    const wxString enTipRedownload =
        "Disables downloaded.txt archive and checks files in the folder\n"
        "directly (legacy mode).\n"
        "Use if a track was accidentally deleted or renamed and you want to\n"
        "download it again. Existing files are not overwritten.";

    const wxString ruTipSleepRequests =
        "Пауза между сетевыми запросами при извлечении метаданных (в секундах).\n"
        "Если YouTube начинает банить (HTTP 429, «Sign in to confirm you're not a bot»),\n"
        "увеличьте это значение (например, до 2–5 секунд).";
    const wxString enTipSleepRequests =
        "Delay between network requests during metadata extraction (seconds).\n"
        "If YouTube starts rate-limiting (HTTP 429, “Sign in to confirm you're not a bot”),\n"
        "increase this value (e.g. to 2–5 seconds).";

    const wxString ruTipSleepInterval =
        "Пауза перед началом скачивания каждого трека (в секундах).\n"
        "Если получаете ошибки 429 или просьбы подтвердить, что вы не робот — увеличьте.\n"
        "По умолчанию 1 секунда — достаточно для большинства случаев.";
    const wxString enTipSleepInterval =
        "Delay before downloading each track (seconds).\n"
        "If you get 429 errors or “confirm you're not a bot” prompts — increase it.\n"
        "Default 1 second is enough in most cases.";

    // ---------- Карточка: пути и авторизация ----------
    {
        auto* pathsCard = new wxPanel(panel, wxID_ANY);
        pathsCard->SetBackgroundColour(colCard);
        auto* pathsSizer = new wxBoxSizer(wxVERTICAL);

        wxStaticText* sec = makeLabel(pathsCard,
            "Пути и авторизация", "Paths && authorization");
        {
            wxFont f = sec->GetFont();
            f.SetWeight(wxFONTWEIGHT_BOLD);
            f.SetPointSize(10);
            sec->SetFont(f);
            sec->SetForegroundColour(colAccent);
        }
        pathsSizer->Add(sec, 0, wxALL, 10);

        auto* formSizer = new wxFlexGridSizer(3, wxSize(8, 8));
        formSizer->AddGrowableCol(1, 1);

        auto addPathRow = [&](const wxString& ruLabel, const wxString& enLabel,
            wxTextCtrl*& edit, wxButton*& btn,
            const wxString& ruTip, const wxString& enTip) {
                wxStaticText* lbl = makeLabel(pathsCard, ruLabel, enLabel);
                formSizer->Add(lbl, 0, wxALIGN_CENTER_VERTICAL);

                auto* row = new wxBoxSizer(wxHORIZONTAL);
                edit = nullptr;
                wxPanel* editWrap = wrapTextCtrl(pathsCard, edit, wxColour(203, 213, 225));
                btn = new wxButton(pathsCard, wxID_ANY, "...", wxDefaultPosition,
                    wxSize(pathsCard->FromDIP(32), pathsCard->FromDIP(38)));
                row->Add(editWrap, 1, wxEXPAND);
                row->Add(btn, 0, wxLEFT | wxEXPAND, 4);
                formSizer->Add(row, 1, wxEXPAND);

                wxStaticBitmap* icon = createHelpIcon(pathsCard, ruTip, enTip);
                formSizer->Add(icon, 0, wxALIGN_CENTER_VERTICAL);

                addTip(edit, ruTip, enTip);
                addTip(lbl, ruTip, enTip);
            };

        wxButton* bYt, * bDeno, * bCook, * bOut;
        addPathRow("Исполняемый файл yt-dlp:", "yt-dlp executable:",
            m_ytdlpPath, bYt, ruTipYtdlp, enTipYtdlp);
        addPathRow("Среда выполнения Deno:", "Deno runtime:",
            m_denoPath, bDeno, ruTipDeno, enTipDeno);
        addPathRow("Файл cookies:", "Cookies file:",
            m_cookiesPath, bCook, ruTipCookiesFile, enTipCookiesFile);
        m_cookiesBrowseBtn = bCook;
        addPathRow("Папка вывода:", "Output directory:",
            m_outputDir, bOut, ruTipOutput, enTipOutput);

        bYt->Bind(wxEVT_BUTTON, &MainFrame::OnBrowseYtDlp, this);
        bDeno->Bind(wxEVT_BUTTON, &MainFrame::OnBrowseDeno, this);
        bCook->Bind(wxEVT_BUTTON, &MainFrame::OnBrowseCookies, this);
        bOut->Bind(wxEVT_BUTTON, &MainFrame::OnBrowseOutput, this);

        formSizer->Add(makeLabel(pathsCard,
            "Cookies из браузера:", "Cookies from browser:"),
            0, wxALIGN_CENTER_VERTICAL);
        auto* cookieRowSizer = new wxBoxSizer(wxHORIZONTAL);
        m_useBrowserCookies = new FlatCheckBox(pathsCard, wxID_ANY,
            L("Использовать cookies из установленного браузера",
                "Use cookies from installed browser"));
        cookieRowSizer->Add(m_useBrowserCookies, 1, wxALIGN_CENTER_VERTICAL);

        m_browserChoice = new FlatChoice(pathsCard, wxID_ANY);
        m_browserChoice->Append("Firefox");
        m_browserChoice->Append("Chrome");
        m_browserChoice->Append("Edge");
        m_browserChoice->Append("Opera");
        m_browserChoice->Append("Brave");
        m_browserChoice->Append("Vivaldi");
        m_browserChoice->Append("Chromium");
        m_browserChoice->Append("Safari");
        m_browserChoice->Append("Whale");
        m_browserChoice->SetSelection(0);
        m_browserChoice->Enable(false);
        cookieRowSizer->Add(m_browserChoice, 0, wxLEFT | wxALIGN_CENTER_VERTICAL, 6);

        formSizer->Add(cookieRowSizer, 1, wxEXPAND);
        formSizer->Add(createHelpIcon(pathsCard,
            ruTipBrowserCookies, enTipBrowserCookies),
            0, wxALIGN_CENTER_VERTICAL);

        addTip(m_useBrowserCookies, ruTipBrowserCookies, enTipBrowserCookies);
        addTip(m_browserChoice,
            "Браузер, из которого берём cookies.",
            "Browser to take cookies from.");

        m_useBrowserCookies->Bind(wxEVT_CHECKBOX,
            &MainFrame::OnCookieModeChanged, this);

        pathsSizer->Add(formSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
        pathsCard->SetSizer(pathsSizer);
        mainSizer->Add(pathsCard, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);
    }

    // ---------- Карточка: компоненты ----------
    {
        const wxString ruTipComponentsDir =
            "Папка, куда программа скачивает yt-dlp.exe, deno.exe, ffmpeg.exe и ffprobe.exe.\n"
            "Можно указать папку с уже скачанными файлами — программа найдёт их сама\n"
            "(включая подпапку bin, например у сборок FFmpeg).";
        const wxString enTipComponentsDir =
            "Folder where the program downloads yt-dlp.exe, deno.exe, ffmpeg.exe and ffprobe.exe.\n"
            "You can also point to a folder with already downloaded files — the program\n"
            "will find them automatically (including a bin subfolder, e.g. FFmpeg builds).";

        auto* compCard = new wxPanel(panel, wxID_ANY);
        compCard->SetBackgroundColour(colCard);
        auto* compSizerV = new wxBoxSizer(wxVERTICAL);

        wxStaticText* secC = makeLabel(compCard,
            "Компоненты (yt-dlp, Deno, FFmpeg)",
            "Components (yt-dlp, Deno, FFmpeg)");
        {
            wxFont f = secC->GetFont();
            f.SetWeight(wxFONTWEIGHT_BOLD);
            f.SetPointSize(10);
            secC->SetFont(f);
            secC->SetForegroundColour(colAccent);
        }
        compSizerV->Add(secC, 0, wxALL, 10);

        auto* compGrid = new wxFlexGridSizer(3, wxSize(8, 8));
        compGrid->AddGrowableCol(1, 1);

        wxStaticText* compDirLbl = makeLabel(compCard,
            "Папка компонентов:", "Components folder:");
        compGrid->Add(compDirLbl, 0, wxALIGN_CENTER_VERTICAL);

        auto* compDirRow = new wxBoxSizer(wxHORIZONTAL);
        m_componentsDir = nullptr;
        wxPanel* compDirWrap = wrapTextCtrl(compCard, m_componentsDir,
            wxColour(203, 213, 225));
        m_componentsBrowseBtn = new wxButton(compCard, wxID_ANY, "...",
            wxDefaultPosition,
            wxSize(compCard->FromDIP(32), compCard->FromDIP(38)));
        compDirRow->Add(compDirWrap, 1, wxEXPAND);
        compDirRow->Add(m_componentsBrowseBtn, 0, wxLEFT | wxEXPAND, 4);
        compGrid->Add(compDirRow, 1, wxEXPAND);
        compGrid->Add(createHelpIcon(compCard,
            ruTipComponentsDir, enTipComponentsDir),
            0, wxALIGN_CENTER_VERTICAL);

        addTip(m_componentsDir, ruTipComponentsDir, enTipComponentsDir);
        addTip(compDirLbl, ruTipComponentsDir, enTipComponentsDir);
        addTip(m_componentsBrowseBtn,
            "Выбрать папку компонентов.", "Choose components folder.");

        compSizerV->Add(compGrid, 0, wxEXPAND | wxLEFT | wxRIGHT, 10);

        m_componentStatusLabel = new wxStaticText(compCard, wxID_ANY, "");
        m_componentStatusLabel->SetForegroundColour(colMuted);
        compSizerV->Add(m_componentStatusLabel, 0,
            wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);

        auto* compBtnSizer = new wxBoxSizer(wxHORIZONTAL);
        m_installComponentsBtn = new FlatButton(compCard, wxID_ANY,
            L("Установить", "Install"),
            colAccent, wxColour(29, 78, 216), *wxWHITE);
        m_updateYtDlpBtn = new FlatButton(compCard, wxID_ANY,
            L("Обновить yt-dlp", "Update yt-dlp"),
            colGreen, colGreenHover, *wxWHITE);
        compBtnSizer->Add(m_installComponentsBtn, 0, wxRIGHT, 8);
        compBtnSizer->Add(m_updateYtDlpBtn, 0);
        compBtnSizer->AddStretchSpacer();
        compSizerV->Add(compBtnSizer, 0,
            wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);

        addTip(m_installComponentsBtn,
            "Скачивает отсутствующие компоненты в выбранную папку и обновляет yt-dlp.",
            "Downloads missing components into the selected folder and updates yt-dlp.");
        addTip(m_updateYtDlpBtn,
            "Скачивает свежий yt-dlp.exe в выбранную папку.",
            "Downloads the latest yt-dlp.exe into the selected folder.");

        m_componentProgressLabel = new wxStaticText(compCard, wxID_ANY, "");
        m_componentProgressLabel->SetForegroundColour(colAccent);
        compSizerV->Add(m_componentProgressLabel, 0,
            wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);

        wxStaticText* compHint = makeLabel(compCard,
            "Кнопка «Установить» докачивает отсутствующие компоненты и обновляет yt-dlp. "
            "Можно указать папку с уже скачанными файлами.",
            "The “Install” button downloads missing components and updates yt-dlp. "
            "You can point to a folder with already downloaded files.");
        {
            wxFont f = compHint->GetFont();
            f.SetPointSize(9);
            compHint->SetFont(f);
            compHint->SetForegroundColour(colMuted);
        }
        compSizerV->Add(compHint, 0,
            wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 10);

        m_componentsBrowseBtn->Bind(wxEVT_BUTTON,
            &MainFrame::OnBrowseComponentsDir, this);
        m_componentsDir->Bind(wxEVT_KILL_FOCUS,
            &MainFrame::OnComponentsDirFocusLost, this);
        m_installComponentsBtn->Bind(wxEVT_BUTTON,
            &MainFrame::OnInstallComponents, this);
        m_updateYtDlpBtn->Bind(wxEVT_BUTTON,
            &MainFrame::OnUpdateYtDlp, this);

        compCard->SetSizer(compSizerV);
        mainSizer->Add(compCard, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);
    }

    // ---------- Вкладки: Плейлист / Одиночное видео ----------
    m_modeBook = new FlatTabBook(panel, wxID_ANY, colCard);

    m_playlistPage = new wxPanel(m_modeBook);
    m_playlistPage->SetBackgroundColour(colCard);
    {
        auto* pageSizer = new wxFlexGridSizer(3, wxSize(10, 10));
        pageSizer->AddGrowableCol(1, 1);

        wxStaticText* urlLbl = makeLabel(m_playlistPage,
            "URL плейлиста:", "Playlist URL:");
        pageSizer->Add(urlLbl, 0, wxALIGN_CENTER_VERTICAL);

        m_playlistUrl = nullptr;
        wxPanel* urlWrap = wrapTextCtrl(m_playlistPage, m_playlistUrl,
            wxColour(203, 213, 225));
        pageSizer->Add(urlWrap, 1, wxEXPAND);
        pageSizer->Add(createHelpIcon(m_playlistPage,
            ruTipUrlPlaylist, enTipUrlPlaylist),
            0, wxALIGN_CENTER_VERTICAL);
        addTip(m_playlistUrl, ruTipUrlPlaylist, enTipUrlPlaylist);
        addTip(urlLbl, ruTipUrlPlaylist, enTipUrlPlaylist);

        wxStaticText* reLbl = makeLabel(m_playlistPage,
            "Повторное скачивание:",
            "Re-download:");
        pageSizer->Add(reLbl, 0, wxALIGN_CENTER_VERTICAL);

        m_redownloadAll = new FlatCheckBox(m_playlistPage, wxID_ANY,
            L("Скачать плейлист заново", "Download playlist again"));
        pageSizer->Add(m_redownloadAll, 1, wxALIGN_CENTER_VERTICAL | wxEXPAND);
        pageSizer->Add(createHelpIcon(m_playlistPage,
            ruTipRedownload, enTipRedownload),
            0, wxALIGN_CENTER_VERTICAL);
        addTip(m_redownloadAll, ruTipRedownload, enTipRedownload);

        m_playlistPage->SetSizer(pageSizer);
    }
    m_modeBook->AddPage(m_playlistPage, "Плейлист");

    m_singlePage = new wxPanel(m_modeBook);
    m_singlePage->SetBackgroundColour(colCard);
    {
        auto* pageSizer = new wxFlexGridSizer(3, wxSize(10, 10));
        pageSizer->AddGrowableCol(1, 1);

        wxStaticText* urlLbl = makeLabel(m_singlePage,
            "URL видео:", "Video URL:");
        pageSizer->Add(urlLbl, 0, wxALIGN_CENTER_VERTICAL);

        m_singleVideoUrl = nullptr;
        wxPanel* urlWrap2 = wrapTextCtrl(m_singlePage, m_singleVideoUrl,
            wxColour(203, 213, 225));
        pageSizer->Add(urlWrap2, 1, wxEXPAND);
        pageSizer->Add(createHelpIcon(m_singlePage,
            ruTipUrlVideo, enTipUrlVideo),
            0, wxALIGN_CENTER_VERTICAL);
        addTip(m_singleVideoUrl, ruTipUrlVideo, enTipUrlVideo);
        addTip(urlLbl, ruTipUrlVideo, enTipUrlVideo);

        m_singlePage->SetSizer(pageSizer);
    }
    m_modeBook->AddPage(m_singlePage, "Одиночное видео");

    m_modeBook->Bind(wxEVT_NOTEBOOK_PAGE_CHANGED,
        &MainFrame::OnModeChanged, this);
    mainSizer->Add(m_modeBook, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);

    // ---------- Карточка: формат и качество ----------
    {
        auto* formatCard = new wxPanel(panel, wxID_ANY);
        formatCard->SetBackgroundColour(colCard);
        auto* formatSizerV = new wxBoxSizer(wxVERTICAL);

        wxStaticText* secF = makeLabel(formatCard,
            "Формат и качество", "Format && quality");
        {
            wxFont f = secF->GetFont();
            f.SetWeight(wxFONTWEIGHT_BOLD);
            f.SetPointSize(10);
            secF->SetFont(f);
            secF->SetForegroundColour(colAccent);
        }
        formatSizerV->Add(secF, 0, wxALL, 10);

        auto* qualitySizer = new wxFlexGridSizer(3, wxSize(8, 8));
        qualitySizer->AddGrowableCol(1, 1);

        wxStaticText* fmtLbl = makeLabel(formatCard, "Формат:", "Format:");
        qualitySizer->Add(fmtLbl, 0, wxALIGN_CENTER_VERTICAL);
        m_format = new FlatChoice(formatCard, wxID_ANY);
        m_format->Append("Аудио (MP3)");
        m_format->Append("Видео (MP4)");
        m_format->SetSelection(0);
        qualitySizer->Add(m_format, 0, wxEXPAND);
        qualitySizer->Add(createHelpIcon(formatCard, ruTipFormat, enTipFormat),
            0, wxALIGN_CENTER_VERTICAL);
        addTip(m_format, ruTipFormat, enTipFormat);

        m_qualityLabel = new wxStaticText(formatCard, wxID_ANY, "");
        qualitySizer->Add(m_qualityLabel, 0, wxALIGN_CENTER_VERTICAL);

        m_qualityChoicePanel = new wxPanel(formatCard, wxID_ANY);
        m_qualityChoicePanel->SetBackgroundColour(colCard);
        m_qualityChoiceSizer = new wxBoxSizer(wxHORIZONTAL);

        m_audioQuality = new FlatChoice(m_qualityChoicePanel, wxID_ANY);
        m_audioQuality->Append("Best (VBR 0)");
        m_audioQuality->Append("320 kbps");
        m_audioQuality->Append("192 kbps");
        m_audioQuality->Append("128 kbps");
        m_audioQuality->SetSelection(0);

        m_videoQuality = new FlatChoice(m_qualityChoicePanel, wxID_ANY);
        m_videoQuality->Append("Best");
        m_videoQuality->Append("2160p (4K)");
        m_videoQuality->Append("1440p");
        m_videoQuality->Append("1080p");
        m_videoQuality->Append("720p");
        m_videoQuality->Append("480p");
        m_videoQuality->Append("360p");
        m_videoQuality->SetSelection(0);

        m_qualityChoiceSizer->Add(m_audioQuality, 1, wxEXPAND);
        m_qualityChoiceSizer->Add(m_videoQuality, 1, wxEXPAND);
        m_qualityChoicePanel->SetSizer(m_qualityChoiceSizer);

        qualitySizer->Add(m_qualityChoicePanel, 1, wxEXPAND);

        m_qualityIcon = new wxStaticBitmap(formatCard, wxID_ANY,
            wxArtProvider::GetBitmap(wxART_QUESTION, wxART_BUTTON, wxSize(16, 16)));
        qualitySizer->Add(m_qualityIcon, 0, wxALIGN_CENTER_VERTICAL);

        m_codecLabel = makeLabel(formatCard,
            "Кодек видео:", "Video codec:");
        qualitySizer->Add(m_codecLabel, 0, wxALIGN_CENTER_VERTICAL);

        m_videoCodec = new FlatChoice(formatCard, wxID_ANY);
        m_videoCodec->Append(L("Совместимый (H.264/AAC)",
            "Compatible (H.264/AAC)"));
        m_videoCodec->Append(L("Максимальное качество (AV1/Opus)",
            "Maximum quality (AV1/Opus)"));
        m_videoCodec->SetSelection(0);
        qualitySizer->Add(m_videoCodec, 0, wxEXPAND);

        m_codecIcon = createHelpIcon(formatCard,
            ruTipVideoCodec, enTipVideoCodec);
        qualitySizer->Add(m_codecIcon, 0, wxALIGN_CENTER_VERTICAL);
        addTip(m_videoCodec, ruTipVideoCodec, enTipVideoCodec);

        m_format->Bind(wxEVT_CHOICE, &MainFrame::OnFormatChanged, this);
        formatSizerV->Add(qualitySizer, 0,
            wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
        formatCard->SetSizer(formatSizerV);
        mainSizer->Add(formatCard, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);
    }

    // ---------- Карточка: дополнительные параметры ----------
    m_advPane = new FlatCollapsiblePane(panel, wxID_ANY,
        L("Дополнительные параметры",
            "Additional parameters"),
        colCard, colAccent);
    {
        wxWindow* pane = m_advPane->GetPane();
        pane->SetBackgroundColour(colCard);
        auto* paneSizer = new wxFlexGridSizer(3, wxSize(10, 10));
        paneSizer->AddGrowableCol(1, 1);

        auto addSpinRow = [&](const wxString& ruLabel, const wxString& enLabel,
            FlatSpinDouble*& spin,
            const wxString& ruTip, const wxString& enTip,
            double defVal, double minVal, double maxVal,
            double step) {
                wxStaticText* lbl = makeLabel(pane, ruLabel, enLabel);
                paneSizer->Add(lbl, 0, wxALIGN_CENTER_VERTICAL);
                spin = new FlatSpinDouble(pane, wxID_ANY,
                    defVal, minVal, maxVal, step);
                spin->SetDigits(1);
                paneSizer->Add(spin, 0, wxALIGN_CENTER_VERTICAL);
                paneSizer->Add(createHelpIcon(pane, ruTip, enTip), 0,
                    wxALIGN_CENTER_VERTICAL);
                addTip(spin, ruTip, enTip);
            };

        addSpinRow("Пауза между запросами (сек):",
            "Delay between requests (sec):",
            m_sleepRequestsSpin,
            ruTipSleepRequests, enTipSleepRequests,
            0.5, 0.0, 10.0, 0.1);
        addSpinRow("Пауза перед скачиванием (сек):",
            "Delay before download (sec):",
            m_sleepIntervalSpin,
            ruTipSleepInterval, enTipSleepInterval,
            1.0, 0.0, 60.0, 0.5);

        auto* wrapSizer = new wxBoxSizer(wxVERTICAL);
        wrapSizer->Add(paneSizer, 0,
            wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
        pane->SetSizer(wrapSizer);
    }
    m_advPane->Bind(wxEVT_COLLAPSIBLEPANE_CHANGED,
        [this](wxCollapsiblePaneEvent&) {
            CallAfter([this] {
                relayoutCollapsible(m_mainPanel, m_advPane);
                });
        });
    m_advPane->Collapse(true);
    mainSizer->Add(m_advPane, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);

    mainSizer->AddSpacer(8);

    // ---------- Карточка: прогресс ----------
    {
        auto* progressCard = new wxPanel(panel, wxID_ANY);
        progressCard->SetBackgroundColour(colCard);
        auto* progSizer = new wxBoxSizer(wxVERTICAL);

        m_playlistLabel = new wxStaticText(progressCard, wxID_ANY,
            L("Плейлист: не запущено",
                "Playlist: not started"));
        {
            wxFont f = m_playlistLabel->GetFont();
            f.SetWeight(wxFONTWEIGHT_BOLD);
            m_playlistLabel->SetFont(f);
        }
        progSizer->Add(m_playlistLabel, 0, wxBOTTOM, 4);

        m_playlistGauge = new FlatGauge(progressCard, wxID_ANY, 100, colAccent);
        progSizer->Add(m_playlistGauge, 0, wxEXPAND | wxBOTTOM, 10);

        m_videoLabel = new wxStaticText(progressCard, wxID_ANY,
            L("Текущее видео:", "Current video:"));
        {
            wxFont f = m_videoLabel->GetFont();
            f.SetWeight(wxFONTWEIGHT_BOLD);
            m_videoLabel->SetFont(f);
        }
        progSizer->Add(m_videoLabel, 0, wxBOTTOM, 4);

        m_videoGauge = new FlatGauge(progressCard, wxID_ANY, 100, colGreen);
        progSizer->Add(m_videoGauge, 0, wxEXPAND);

        auto* openOutRow = new wxBoxSizer(wxHORIZONTAL);
        m_openOutputBtn = new FlatButton(progressCard, wxID_ANY,
            L("Открыть папку", "Open folder"),
            colAccent, wxColour(29, 78, 216), *wxWHITE);
        openOutRow->Add(m_openOutputBtn, 0);
        openOutRow->AddStretchSpacer();
        progSizer->Add(openOutRow, 0, wxEXPAND | wxTOP, 10);
        addTip(m_openOutputBtn,
            "Открыть папку вывода в проводнике.",
            "Open the output folder in Explorer.");
        m_openOutputBtn->Bind(wxEVT_BUTTON,
            &MainFrame::OnOpenOutputDir, this);

        auto* progressSizerWrap = new wxBoxSizer(wxVERTICAL);
        progressSizerWrap->Add(progSizer, 1, wxEXPAND | wxALL, 10);
        progressCard->SetSizer(progressSizerWrap);
        mainSizer->Add(progressCard, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 10);
    }

    // ---------- Кнопки ----------
    {
        auto* btnSizer = new wxBoxSizer(wxHORIZONTAL);
        m_startBtn = new FlatButton(panel, wxID_ANY,
            L("Скачать", "Download"),
            colGreen, colGreenHover, *wxWHITE);
        m_stopBtn = new FlatButton(panel, wxID_ANY,
            L("Остановить", "Stop"),
            colRed, colRedHover, *wxWHITE);
        m_stopBtn->Enable(false);

        m_pauseBtn = new FlatButton(panel, wxID_ANY,
            L("Пауза", "Pause"),
            wxColour(217, 119, 6), wxColour(180, 83, 9), *wxWHITE);
        m_pauseBtn->Enable(false);

        btnSizer->Add(m_startBtn, 0, wxRIGHT, 8);
        btnSizer->Add(m_stopBtn, 0);
        btnSizer->Add(m_pauseBtn, 0, wxLEFT, 8);
        btnSizer->AddStretchSpacer();
        mainSizer->Add(btnSizer, 0, wxEXPAND | wxALL, 10);

        m_startBtn->Bind(wxEVT_BUTTON, &MainFrame::OnStart, this);
        m_stopBtn->Bind(wxEVT_BUTTON, &MainFrame::OnStop, this);
        m_pauseBtn->Bind(wxEVT_BUTTON, &MainFrame::OnPause, this);
    }

    // ---------- Ошибка плейлиста / общая ошибка ----------
    m_playlistErrorLabel = new wxStaticText(panel, wxID_ANY, "");
    m_playlistErrorLabel->SetForegroundColour(colRed);
    {
        wxFont f = m_playlistErrorLabel->GetFont();
        f.SetWeight(wxFONTWEIGHT_BOLD);
        m_playlistErrorLabel->SetFont(f);
    }
    m_playlistErrorLabel->Hide();
    mainSizer->Add(m_playlistErrorLabel, 0, wxEXPAND | wxLEFT | wxRIGHT, 10);

    // ---------- Карточка: дополнительная информация ----------
    m_detailsPane = new FlatCollapsiblePane(panel, wxID_ANY,
        L("Дополнительная информация",
            "Additional information"),
        colCard, colAccent);
    {
        wxWindow* pane = m_detailsPane->GetPane();
        pane->SetBackgroundColour(colCard);
        auto* paneSizer = new wxBoxSizer(wxVERTICAL);

        m_tabs = new FlatTabBook(pane, wxID_ANY, colCard);
        m_tabs->SetMinSize(wxSize(820, 300));

        m_log = new wxTextCtrl(m_tabs, wxID_ANY, "",
            wxDefaultPosition, wxDefaultSize,
            wxTE_MULTILINE | wxTE_READONLY);
        m_log->SetBackgroundColour(*wxWHITE);
        m_tabs->AddPage(m_log, "Лог");

        m_errorsTab = new wxPanel(m_tabs);
        m_errorsTab->SetBackgroundColour(colCard);
        auto* errSizer = new wxBoxSizer(wxVERTICAL);

        m_errorPanel = new wxScrolledWindow(m_errorsTab, wxID_ANY,
            wxDefaultPosition, wxDefaultSize, wxVSCROLL);
        m_errorPanel->SetBackgroundColour(colCard);
        m_errorPanel->SetScrollRate(0, 10);
        m_errorSizer = new wxBoxSizer(wxVERTICAL);
        m_errorPanel->SetSizer(m_errorSizer);
        errSizer->Add(m_errorPanel, 1, wxEXPAND);

        m_errorsTab->SetSizer(errSizer);
        m_tabs->AddPage(m_errorsTab, "Ошибки");

        paneSizer->Add(m_tabs, 1,
            wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
        pane->SetSizer(paneSizer);
    }
    m_detailsPane->Bind(wxEVT_COLLAPSIBLEPANE_CHANGED,
        [this](wxCollapsiblePaneEvent&) {
            CallAfter([this] {
                relayoutCollapsible(m_mainPanel, m_detailsPane);
                });
        });
    m_detailsPane->Collapse(true);
    mainSizer->Add(m_detailsPane, 0,
        wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);

    panel->SetSizer(mainSizer);

    // ---------- Единый шрифт ----------
    wxFont uiFont = makeUIFont();
    applyUIFont(panel, uiFont, m_log);
    if (m_log) m_log->SetFont(wxFontInfo(9).FaceName("Consolas"));

    // ---------- Таймер и webrequest ----------
    m_componentInstaller.SetCallbacks({
        [this](const wxString& ru, const wxString& en) {
            return L(ru, en);
        },
        [this](const wxString& label, wxFileOffset received,
            wxFileOffset total) {
            updateComponentProgress(label, received, total);
        },
        [this](const wxString& error) {
            finishComponentDownloads(error);
        }
    });
    m_timer.SetOwner(this);
    Bind(wxEVT_TIMER, &MainFrame::OnTimer, this);
    m_componentTimer.SetOwner(this, wxWindow::NewControlId());
    Bind(wxEVT_TIMER, &MainFrame::OnComponentTimer, this,
        m_componentTimer.GetId());
    Bind(wxEVT_WEBREQUEST_STATE, &MainFrame::OnThumbnailDone, this);

    // ---------- Настройки ----------
    loadSettings();

    if (m_ytdlpPath->GetValue().IsEmpty()) {
        wxString found = findComponentFile(getComponentsDir(), "yt-dlp.exe");
        m_ytdlpPath->SetValue(found.IsEmpty() ? "yt-dlp.exe" : found);
    }
    if (m_denoPath->GetValue().IsEmpty()) {
        wxString found = findComponentFile(getComponentsDir(), "deno.exe");
        m_denoPath->SetValue(found.IsEmpty() ? "deno.exe" : found);
    }
    if (m_outputDir->GetValue().IsEmpty())
        m_outputDir->SetValue(wxStandardPaths::Get().GetDocumentsDir()
            + wxFILE_SEP_PATH + "Playlist");

    applyLanguage();
    updateModeUI();

    wxCommandEvent dummy;
    OnCookieModeChanged(dummy);
    updateFormatQualityUI();
    updatePauseButton();
    refreshMainLayout();
}

// ---------------- settings ----------------
void MainFrame::loadSettings() {
    wxConfigBase* cfg = wxConfigBase::Get();
    m_ytdlpPath->SetValue(cfg->Read("ytdlp", ""));
    m_denoPath->SetValue(cfg->Read("deno", ""));
    m_cookiesPath->SetValue(cfg->Read("cookies", ""));
    m_outputDir->SetValue(cfg->Read("output", ""));
    m_playlistUrl->SetValue(cfg->Read("url", ""));
    m_singleVideoUrl->SetValue(cfg->Read("videoUrl", ""));
    if (m_componentsDir)
        m_componentsDir->SetValue(cfg->Read("componentsDir", ""));

    m_format->SetSelection((int)cfg->ReadLong("format", 0));
    m_audioQuality->SetSelection((int)cfg->ReadLong("audioQuality", 0));
    m_videoQuality->SetSelection((int)cfg->ReadLong("videoQuality", 0));

    int videoCodec = (int)cfg->ReadLong("videoCodec", 0);
    if (videoCodec < 0 || videoCodec > 1) videoCodec = 0;
    m_videoCodec->SetSelection(videoCodec);

    m_useBrowserCookies->SetValue(cfg->ReadBool("useBrowserCookies", false));
    m_browserChoice->SetSelection((int)cfg->ReadLong("browser", 0));
    m_redownloadAll->SetValue(cfg->ReadBool("redownloadAll", false));

    m_sleepRequestsSpin->SetValue(cfg->ReadDouble("sleepRequests", 0.5));
    m_sleepIntervalSpin->SetValue(cfg->ReadDouble("sleepInterval", 1.0));

    wxString lang = cfg->Read("lang", "");
    if (lang.IsEmpty()) {
        int sysLang = wxLocale::GetSystemLanguage();
        bool russian =
            sysLang == wxLANGUAGE_RUSSIAN ||
            sysLang == wxLANGUAGE_RUSSIAN_RUSSIA ||
            sysLang == wxLANGUAGE_RUSSIAN_BELARUS ||
            sysLang == wxLANGUAGE_RUSSIAN_KAZAKHSTAN ||
            sysLang == wxLANGUAGE_RUSSIAN_KYRGYZSTAN ||
            sysLang == wxLANGUAGE_RUSSIAN_MOLDOVA ||
            sysLang == wxLANGUAGE_RUSSIAN_UKRAINE;
        m_lang = russian ? Lang::Ru : Lang::En;
    }
    else {
        m_lang = (lang == "en") ? Lang::En : Lang::Ru;
    }
    if (m_langRuBtn) m_langRuBtn->SetValue(m_lang == Lang::Ru);
    if (m_langEnBtn) m_langEnBtn->SetValue(m_lang == Lang::En);

    int mode = (int)cfg->ReadLong("mode", 0);
    if (mode < 0 || mode > 1) mode = 0;
    m_modeBook->SetSelection(mode);
}

void MainFrame::saveSettings() {
    wxConfigBase* cfg = wxConfigBase::Get();
    cfg->Write("ytdlp", m_ytdlpPath->GetValue());
    cfg->Write("deno", m_denoPath->GetValue());
    cfg->Write("cookies", m_cookiesPath->GetValue());
    cfg->Write("output", m_outputDir->GetValue());
    cfg->Write("url", m_playlistUrl->GetValue());
    cfg->Write("videoUrl", m_singleVideoUrl->GetValue());
    if (m_componentsDir)
        cfg->Write("componentsDir", m_componentsDir->GetValue());

    cfg->Write("format", (long)m_format->GetSelection());
    cfg->Write("audioQuality", (long)m_audioQuality->GetSelection());
    cfg->Write("videoQuality", (long)m_videoQuality->GetSelection());
    cfg->Write("videoCodec", (long)m_videoCodec->GetSelection());

    cfg->Write("useBrowserCookies", m_useBrowserCookies->GetValue());
    cfg->Write("browser", (long)m_browserChoice->GetSelection());
    cfg->Write("redownloadAll", m_redownloadAll->GetValue());

    cfg->Write("sleepRequests", m_sleepRequestsSpin->GetValue());
    cfg->Write("sleepInterval", m_sleepIntervalSpin->GetValue());

    cfg->Write("lang", m_lang == Lang::En ? "en" : "ru");
    cfg->Write("mode", (long)m_modeBook->GetSelection());
}

// ---------------- mode / format ----------------
void MainFrame::OnFormatChanged(wxCommandEvent&) {
    updateFormatQualityUI();
}

void MainFrame::OnModeChanged(wxBookCtrlEvent&) {
    if (m_activeProc == ProcType::None) {
        m_playlistState = PlaylistState::Idle;
        m_videoState = VideoState::Idle;
        if (m_playlistGauge) m_playlistGauge->SetValue(0);
        if (m_videoGauge) m_videoGauge->SetValue(0);
    }
    updateModeUI();
    refreshMainLayout();
}

void MainFrame::updateFormatQualityUI() {
    if (!m_format || !m_audioQuality || !m_videoQuality) return;

    bool audio = (m_format->GetSelection() == 0);
    m_audioQuality->Show(audio);
    m_videoQuality->Show(!audio);
    if (m_qualityChoicePanel) {
        m_qualityChoicePanel->InvalidateBestSize();
        m_qualityChoicePanel->Layout();
    }

    if (m_codecLabel) m_codecLabel->Show(!audio);
    if (m_videoCodec) m_videoCodec->Show(!audio);
    if (m_codecIcon) m_codecIcon->Show(!audio);
    if (m_format && m_format->GetParent()) {
        m_format->GetParent()->InvalidateBestSize();
        m_format->GetParent()->Layout();
    }

    const wxString ruTipAudioQuality =
        "Качество аудио (--audio-quality).\n"
        "«Лучшее (VBR 0)» — максимальное VBR-качество MP3.\n"
        "320/192/128 kbps — фиксированный битрейт.";
    const wxString enTipAudioQuality =
        "Audio quality (--audio-quality).\n"
        "“Best (VBR 0)” — maximum MP3 VBR quality.\n"
        "320/192/128 kbps — fixed bitrate.";

    const wxString ruTipVideoQuality =
        "Качество видео: ограничение максимальной высоты кадра.\n"
        "«Лучшее» — без ограничения (берётся максимально доступное).\n"
        "Если выбранного разрешения нет, yt-dlp возьмёт ближайшее меньшее.";
    const wxString enTipVideoQuality =
        "Video quality: maximum frame height limit.\n"
        "“Best” — no limit (takes best available).\n"
        "If selected resolution is unavailable, yt-dlp picks the next lower one.";

    if (m_qualityLabel) {
        m_qualityLabel->SetLabel(audio
            ? L("Качество аудио:", "Audio quality:")
            : L("Качество видео:", "Video quality:"));
    }

    wxString tip = audio
        ? L(ruTipAudioQuality, enTipAudioQuality)
        : L(ruTipVideoQuality, enTipVideoQuality);

    if (m_qualityIcon) m_qualityIcon->SetToolTip(tip);
    if (m_audioQuality)
        m_audioQuality->SetToolTip(L(ruTipAudioQuality, enTipAudioQuality));
    if (m_videoQuality)
        m_videoQuality->SetToolTip(L(ruTipVideoQuality, enTipVideoQuality));

    refreshMainLayout();
}

void MainFrame::setPlaylistState(PlaylistState st, const wxString& name) {
    m_playlistState = st;
    if (!name.IsEmpty()) m_playlistName = name;
    refreshStatusLabels();
}

void MainFrame::setVideoState(VideoState st, const wxString& name) {
    m_videoState = st;
    if (!name.IsEmpty()) m_currentVideoName = name;
    refreshStatusLabels();
}

void MainFrame::refreshStatusLabels() {
    const wxColour colAccent(37, 99, 235);
    const wxColour colGreen(22, 163, 74);
    const wxColour colOrange(234, 88, 12);
    const wxColour colRed(220, 38, 38);
    const wxColour colMuted(107, 114, 128);

    if (m_playlistLabel) {
        wxColour c = colMuted;
        switch (m_playlistState) {
        case PlaylistState::Idle:
            m_playlistLabel->SetLabel(
                L("Плейлист: не запущено", "Playlist: not started"));
            break;
        case PlaylistState::Scanning:
            m_playlistLabel->SetLabel(
                L("Сканирование плейлиста...", "Scanning playlist..."));
            c = colAccent;
            break;
        case PlaylistState::ScanningFound:
            m_playlistLabel->SetLabel(wxString::Format(
                L("Сканирование... найдено %d треков",
                    "Scanning... found %d tracks"),
                (int)m_trackInfo.size()));
            c = colAccent;
            break;
        case PlaylistState::Preparing:
            m_playlistLabel->SetLabel(
                L("Плейлист: подготовка...", "Playlist: preparing..."));
            c = colAccent;
            break;
        case PlaylistState::Item:
            m_playlistLabel->SetLabel(wxString::Format(
                L("Плейлист: элемент %d из %d",
                    "Playlist: item %d of %d"),
                m_currentItem, m_totalItems));
            c = colAccent;
            break;
        case PlaylistState::Name:
            m_playlistLabel->SetLabel(
                L("Плейлист: ", "Playlist: ") + m_playlistName);
            c = colAccent;
            break;
        case PlaylistState::Stopped:
            m_playlistLabel->SetLabel(
                L("Плейлист: остановлено", "Playlist: stopped"));
            c = colOrange;
            break;
        case PlaylistState::CompletedCount:
            m_playlistLabel->SetLabel(wxString::Format(
                L("Плейлист: завершено (%d / %d)",
                    "Playlist: completed (%d / %d)"),
                m_totalItems, m_totalItems));
            c = colGreen;
            break;
        case PlaylistState::Completed:
        default:
            m_playlistLabel->SetLabel(
                L("Плейлист: завершено", "Playlist: completed"));
            c = colGreen;
            break;
        }
        m_playlistLabel->SetForegroundColour(c);
    }

    if (m_videoLabel) {
        wxColour c = colMuted;
        switch (m_videoState) {
        case VideoState::Idle:
            if (isSingleMode())
                m_videoLabel->SetLabel(
                    L("Видео: не запущено", "Video: not started"));
            else
                m_videoLabel->SetLabel(
                    L("Текущее видео:", "Current video:"));
            break;
        case VideoState::Preparing:
            m_videoLabel->SetLabel(
                L("Видео: подготовка...", "Video: preparing..."));
            c = colAccent;
            break;
        case VideoState::Downloading:
            m_videoLabel->SetLabel(
                L("Текущее: ", "Current: ") + m_currentVideoName);
            c = colAccent;
            break;
        case VideoState::Stopped:
            m_videoLabel->SetLabel(
                L("Видео: остановлено", "Video: stopped"));
            c = colOrange;
            break;
        case VideoState::Completed:
            if (isSingleMode())
                m_videoLabel->SetLabel(
                    L("Видео: скачивание завершено",
                        "Video: download complete"));
            else
                m_videoLabel->SetLabel(
                    L("Текущее видео: завершено",
                        "Current video: completed"));
            c = colGreen;
            break;
        case VideoState::Failed:
            m_videoLabel->SetLabel(
                L("Видео: ошибка скачивания",
                    "Video: download failed"));
            c = colRed;
            break;
        }
        m_videoLabel->SetForegroundColour(c);
    }

    if (m_paused) {
        const wxColour colPaused(217, 119, 6);

        auto activeP = m_playlistState == PlaylistState::Scanning ||
            m_playlistState == PlaylistState::ScanningFound ||
            m_playlistState == PlaylistState::Preparing ||
            m_playlistState == PlaylistState::Item ||
            m_playlistState == PlaylistState::Name;
        if (activeP && m_playlistLabel) {
            m_playlistLabel->SetLabel(
                m_playlistLabel->GetLabel() + L(" (пауза)", " (paused)"));
            m_playlistLabel->SetForegroundColour(colPaused);
        }

        auto activeV = m_videoState == VideoState::Preparing ||
            m_videoState == VideoState::Downloading;
        if (activeV && m_videoLabel) {
            m_videoLabel->SetLabel(
                m_videoLabel->GetLabel() + L(" (пауза)", " (paused)"));
            m_videoLabel->SetForegroundColour(colPaused);
        }
    }
}

void MainFrame::updatePauseButton() {
    if (!m_pauseBtn) return;

    if (m_paused) {
        m_pauseBtn->SetLabel(L("Продолжить", "Resume"));
        m_pauseBtn->SetColors(wxColour(22, 163, 74),
            wxColour(21, 128, 61), *wxWHITE);
        m_pauseBtn->SetToolTip(L(
            "Возобновить скачивание.",
            "Resume download."));
    }
    else {
        m_pauseBtn->SetLabel(L("Пауза", "Pause"));
        m_pauseBtn->SetColors(wxColour(217, 119, 6),
            wxColour(180, 83, 9), *wxWHITE);
        m_pauseBtn->SetToolTip(L(
            "Приостановить скачивание (замораживает процесс yt-dlp и дочерние процессы).\n"
            "При долгой паузе соединение может разорваться — после «Продолжить»\n"
            "yt-dlp продолжит с места остановки (.part).",
            "Pause download (freezes yt-dlp and its child processes).\n"
            "After a long pause the connection may drop — after Resume\n"
            "yt-dlp continues from where it stopped (.part)."));
    }
    m_pauseBtn->Refresh();
}

void MainFrame::updateModeUI() {
    if (!m_playlistLabel || !m_playlistGauge) return;
    bool single = isSingleMode();
    if (single) {
        m_playlistLabel->Hide();
        m_playlistGauge->Hide();
    }
    else {
        m_playlistLabel->Show();
        m_playlistGauge->Show();
    }
    refreshStatusLabels();

    if (m_playlistLabel && m_playlistLabel->GetParent())
        m_playlistLabel->GetParent()->Layout();
    refreshMainLayout();
}

void MainFrame::updateDetailsPaneLabel() {
    if (!m_detailsPane) return;
    wxString base = L("Дополнительная информация",
        "Additional information");
    if (!m_reportedErrorIds.empty()) {
        base += wxString::Format(
            L(" (ошибок: %d)", " (errors: %d)"),
            (int)m_reportedErrorIds.size());
    }
    setCollapsibleLabel(m_detailsPane, base);
    refreshMainLayout();
}

void MainFrame::applyLanguage() {
    SetTitle("yt-dlp GUI");

    for (auto& lt : m_labelTrans) {
        if (lt.ctrl) lt.ctrl->SetLabel(L(lt.ru, lt.en));
    }
    for (auto& tt : m_tipTrans) {
        if (tt.ctrl) tt.ctrl->SetToolTip(L(tt.ru, tt.en));
    }

    if (m_startBtn)
        m_startBtn->SetLabel(L("Скачать", "Download"));
    if (m_stopBtn)
        m_stopBtn->SetLabel(L("Остановить", "Stop"));
    if (m_openOutputBtn)
        m_openOutputBtn->SetLabel(L("Открыть папку", "Open folder"));
    if (m_useBrowserCookies)
        m_useBrowserCookies->SetLabel(
            L("Использовать cookies из установленного браузера",
                "Use cookies from installed browser"));
    if (m_redownloadAll)
        m_redownloadAll->SetLabel(
            L("Скачать плейлист заново",
                "Download playlist again"));
    if (m_installComponentsBtn)
        m_installComponentsBtn->SetLabel(L("Установить", "Install"));
    if (m_updateYtDlpBtn)
        m_updateYtDlpBtn->SetLabel(
            L("Обновить yt-dlp", "Update yt-dlp"));
    updateComponentsStatus();
    if (!m_componentInstaller.IsBusy() && m_componentProgressLabel)
        m_componentProgressLabel->SetLabel("");

    if (m_format) {
        int sel = m_format->GetSelection(); if (sel < 0) sel = 0;
        m_format->Clear();
        m_format->Append(L("Аудио (MP3)", "Audio (MP3)"));
        m_format->Append(L("Видео (MP4)", "Video (MP4)"));
        m_format->SetSelection(sel);
    }

    if (m_audioQuality) {
        int sel = m_audioQuality->GetSelection(); if (sel < 0) sel = 0;
        m_audioQuality->Clear();
        m_audioQuality->Append(L("Лучшее (VBR 0)", "Best (VBR 0)"));
        m_audioQuality->Append("320 kbps");
        m_audioQuality->Append("192 kbps");
        m_audioQuality->Append("128 kbps");
        m_audioQuality->SetSelection(sel);
    }

    if (m_videoQuality) {
        int sel = m_videoQuality->GetSelection(); if (sel < 0) sel = 0;
        m_videoQuality->Clear();
        m_videoQuality->Append(L("Лучшее", "Best"));
        m_videoQuality->Append("2160p (4K)");
        m_videoQuality->Append("1440p");
        m_videoQuality->Append("1080p");
        m_videoQuality->Append("720p");
        m_videoQuality->Append("480p");
        m_videoQuality->Append("360p");
        m_videoQuality->SetSelection(sel);
    }

    if (m_videoCodec) {
        int sel = m_videoCodec->GetSelection(); if (sel < 0) sel = 0;
        m_videoCodec->Clear();
        m_videoCodec->Append(L("Совместимый (H.264/AAC)",
            "Compatible (H.264/AAC)"));
        m_videoCodec->Append(L("Максимальное качество (AV1/Opus)",
            "Maximum quality (AV1/Opus)"));
        m_videoCodec->SetSelection(sel);
    }

    if (m_modeBook) {
        m_modeBook->SetPageText(0, L("Плейлист", "Playlist"));
        m_modeBook->SetPageText(1, L("Одиночное видео", "Single video"));
    }
    if (m_tabs) {
        m_tabs->SetPageText(0, L("Лог", "Log"));
        m_tabs->SetPageText(1, L("Ошибки", "Errors"));
    }

    if (m_advPane) {
        setCollapsibleLabel(m_advPane,
            L("Дополнительные параметры",
                "Additional parameters"));
    }
    updateDetailsPaneLabel();
    updatePauseButton();

    refreshStatusLabels();
    if (m_activeProc == ProcType::None) {
        updateModeUI();
    }

    updateFormatQualityUI();

    relayoutPage(m_playlistPage);
    relayoutPage(m_singlePage);
    if (m_modeBook) {
        m_modeBook->InvalidateBestSize();
        m_modeBook->Layout();
    }
    if (m_tabs) {
        m_tabs->InvalidateBestSize();
        m_tabs->Layout();
    }

    if (m_mainPanel) {
        relayoutCollapsible(m_mainPanel, m_advPane);
        relayoutCollapsible(m_mainPanel, m_detailsPane);
    }
    refreshMainLayout();

    CallAfter([this] {
        relayoutPage(m_playlistPage);
        relayoutPage(m_singlePage);
        if (m_modeBook) {
            m_modeBook->InvalidateBestSize();
            m_modeBook->Layout();
        }
        if (m_tabs) {
            m_tabs->InvalidateBestSize();
            m_tabs->Layout();
        }
        if (m_advPane) { m_advPane->Refresh(); m_advPane->Update(); }
        if (m_detailsPane) { m_detailsPane->Refresh(); m_detailsPane->Update(); }
        refreshMainLayout();
        });
}

// ---------------- browse ----------------
void MainFrame::OnBrowseYtDlp(wxCommandEvent&) {
    wxString p = wxFileSelector(L("Выбор yt-dlp", "Select yt-dlp"),
        m_ytdlpPath->GetValue(), "",
        "", "Executables (*.exe)|*.exe|All files (*.*)|*.*",
        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (!p.IsEmpty()) m_ytdlpPath->SetValue(p);
}
void MainFrame::OnBrowseDeno(wxCommandEvent&) {
    wxString p = wxFileSelector(L("Выбор deno", "Select deno"),
        m_denoPath->GetValue(), "",
        "", "Executables (*.exe)|*.exe|All files (*.*)|*.*",
        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (!p.IsEmpty()) m_denoPath->SetValue(p);
}
void MainFrame::OnBrowseCookies(wxCommandEvent&) {
    wxString p = wxFileSelector(L("Выбор cookies.txt", "Select cookies.txt"),
        m_cookiesPath->GetValue(), "",
        "", "Cookie files (*.txt)|*.txt|All files (*.*)|*.*",
        wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (!p.IsEmpty()) m_cookiesPath->SetValue(p);
}
void MainFrame::OnBrowseOutput(wxCommandEvent&) {
    wxString p = wxDirSelector(L("Выбор папки", "Select folder"),
        m_outputDir->GetValue());
    if (!p.IsEmpty()) m_outputDir->SetValue(p);
}
void MainFrame::OnOpenOutputDir(wxCommandEvent&) {
    wxString dir = m_outputDir->GetValue();
    dir.Trim(true).Trim(false);
    if (dir.IsEmpty()) {
        wxMessageBox(L("Укажите папку вывода.", "Select an output folder."),
            L("Папка не задана", "No folder"),
            wxOK | wxICON_WARNING);
        return;
    }
    dir = wxExpandEnvVars(dir);
    if (!wxDirExists(dir)) {
        wxMessageBox(L("Папка вывода не найдена:\n", "Output folder not found:\n") + dir,
            L("Папка не найдена", "Folder not found"),
            wxOK | wxICON_WARNING);
        return;
    }
    if (!wxLaunchDefaultApplication(dir)) {
        wxMessageBox(L("Не удалось открыть папку:\n", "Could not open folder:\n") + dir,
            L("Ошибка", "Error"), wxOK | wxICON_ERROR);
    }
}

// ---------------- cookie mode ----------------
void MainFrame::OnCookieModeChanged(wxCommandEvent&) {
    bool useBrowser = m_useBrowserCookies->GetValue();
    m_cookiesPath->Enable(!useBrowser);
    m_cookiesBrowseBtn->Enable(!useBrowser);
    m_browserChoice->Enable(useBrowser);
}

void MainFrame::addCookieArgs(wxArrayString& args) const {
    if (m_useBrowserCookies->GetValue()) {
        wxString browser = m_browserChoice->GetStringSelection();
        browser.LowerCase();
        args.Add("--cookies-from-browser");
        args.Add(browser);
    }
    else {
        wxString cookies = m_cookiesPath->GetValue().Trim(true).Trim(false);
        if (!cookies.IsEmpty()) {
            args.Add("--cookies");
            args.Add(cookies);
        }
    }
}

