#pragma once
#include <wx/wx.h>
#include <wx/process.h>
#include <wx/timer.h>
#include <wx/notebook.h>
#include <wx/bookctrl.h>
#include <wx/scrolwin.h>
#include <wx/collpane.h>
#include <wx/spinctrl.h>
#include <wx/webrequest.h>
#include <wx/statbmp.h>
#include <wx/tglbtn.h>
#include <wx/dcbuffer.h>
#include <wx/menu.h>
#include <wx/graphics.h>
#include <map>
#include <set>
#include <vector>
#include <memory>
#include <algorithm>
#include <cmath>
#include "ui/FlatButton.h"
#include "ui/FlatGauge.h"
#include "ui/FlatCheckBox.h"
#include "ui/FlatChoice.h"
#include "ui/FlatSpinDouble.h"
#include "ui/FlatTabBook.h"
#include "ui/FlatCollapsiblePane.h"
#include "components/ComponentInstaller.h"

struct TrackInfo {
    wxString id;
    wxString title;
    wxString uploader;
    wxString thumbnailUrl;
    int      playlistIndex = 0;
};

// ---------- Главное окно ----------
class MainFrame : public wxFrame {
public:
    MainFrame();

private:
    enum class Lang { Ru, En };
    enum class ProcType { None, Scan, Download };

    enum class PlaylistState {
        Idle, Scanning, ScanningFound, Preparing, Item, Name, Stopped,
        Completed, CompletedCount
    };
    enum class VideoState {
        Idle, Preparing, Downloading, Stopped, Completed, Failed
    };

    struct LabelTrans {
        wxStaticText* ctrl;
        wxString ru;
        wxString en;
    };
    struct TipTrans {
        wxWindow* ctrl;
        wxString ru;
        wxString en;
    };

    // --- handlers ---
    void OnBrowseYtDlp(wxCommandEvent&);
    void OnBrowseDeno(wxCommandEvent&);
    void OnBrowseCookies(wxCommandEvent&);
    void OnBrowseOutput(wxCommandEvent&);
    void OnOpenOutputDir(wxCommandEvent&);
    void OnStart(wxCommandEvent&);
    void OnStop(wxCommandEvent&);
    void OnPause(wxCommandEvent&);
    void OnTimer(wxTimerEvent&);
    void OnProcessTerminate(wxProcessEvent& event);
    void OnScanTerminate(wxProcessEvent& event);
    void OnCookieModeChanged(wxCommandEvent&);
    void OnThumbnailDone(wxWebRequestEvent& e);
    void OnFormatChanged(wxCommandEvent&);
    void OnModeChanged(wxBookCtrlEvent&);

    // --- helpers ---
    wxString L(const wxString& ru, const wxString& en) const;
    wxStaticText* makeLabel(wxWindow* parent,
        const wxString& ru, const wxString& en);
    wxStaticBitmap* createHelpIcon(wxWindow* parent,
        const wxString& ruTip, const wxString& enTip);
    void addTip(wxWindow* ctrl,
        const wxString& ruTip, const wxString& enTip);
    void applyLanguage();
    void setCollapsibleLabel(FlatCollapsiblePane* pane, const wxString& label);
    void updateModeUI();
    void updateFormatQualityUI();
    void updateDetailsPaneLabel();
    void updatePauseButton();
    void refreshMainLayout();
    bool isSingleMode() const;
    wxString currentUrl() const;

    void setPlaylistState(PlaylistState st, const wxString& name = wxString());
    void setVideoState(VideoState st, const wxString& name = wxString());
    void refreshStatusLabels();

    void processBuffer();
    void parseLine(const wxString& line);
    wxString buildOutputTemplate() const;
    wxArrayString buildArgs() const;
    void addCookieArgs(wxArrayString& args) const;
    void loadSettings();
    void saveSettings();

    void OnBrowseComponentsDir(wxCommandEvent&);
    void OnComponentsDirFocusLost(wxFocusEvent&);
    void OnInstallComponents(wxCommandEvent&);
    void OnUpdateYtDlp(wxCommandEvent&);
    void applyComponentsDir(const wxString& dir, bool updatePaths);
    void updateComponentsStatus();
    void updateComponentProgress(const wxString& label,
        wxFileOffset received, wxFileOffset total);
    void setComponentButtonsEnabled(bool enable);
    void startComponentDownloads(bool onlyYtDlp);
    void OnComponentTimer(wxTimerEvent&);
    void finishComponentDownloads(const wxString& error);
    wxString findComponentFile(const wxString& dir,
        const wxString& fileName) const;
    wxString findFfmpegLocation() const;
    wxString getComponentsDir() const;

    void startScan();
    void startDownload();
    void parseScanLine(const wxString& line);

    void addErrorRow(const wxString& trackId, const wxString& reason,
        int fallbackIndex = 0);
    void updateErrorIndex(const wxString& id, int newIndex);
    void addPlaylistError(const wxString& reason);
    void loadThumbnail(const wxString& url, const wxString& trackId);
    void clearErrors();
    wxString normalizeUnavailableTitle(const wxString& t) const;

    // --- controls ---
    wxScrolledWindow* m_mainPanel = nullptr;
    wxStaticText* m_subtitleLabel = nullptr;

    wxBitmapToggleButton* m_langRuBtn = nullptr;
    wxBitmapToggleButton* m_langEnBtn = nullptr;

    wxTextCtrl* m_ytdlpPath = nullptr;
    wxTextCtrl* m_denoPath = nullptr;
    wxTextCtrl* m_cookiesPath = nullptr;
    wxTextCtrl* m_outputDir = nullptr;

    wxTextCtrl* m_componentsDir = nullptr;
    wxButton* m_componentsBrowseBtn = nullptr;
    wxStaticText* m_componentStatusLabel = nullptr;
    wxStaticText* m_componentProgressLabel = nullptr;
    FlatButton* m_installComponentsBtn = nullptr;
    FlatButton* m_updateYtDlpBtn = nullptr;
    ComponentInstaller m_componentInstaller;
    wxString m_componentCurrentDir;

    FlatTabBook* m_modeBook = nullptr;
    wxPanel* m_playlistPage = nullptr;
    wxPanel* m_singlePage = nullptr;

    wxTextCtrl* m_playlistUrl = nullptr;
    wxTextCtrl* m_singleVideoUrl = nullptr;

    FlatCheckBox* m_useBrowserCookies = nullptr;
    FlatChoice* m_browserChoice = nullptr;
    wxButton* m_cookiesBrowseBtn = nullptr;

    FlatCheckBox* m_redownloadAll = nullptr;

    FlatChoice* m_format = nullptr;

    wxStaticText* m_qualityLabel = nullptr;
    wxPanel* m_qualityChoicePanel = nullptr;
    wxBoxSizer* m_qualityChoiceSizer = nullptr;
    wxStaticBitmap* m_qualityIcon = nullptr;
    FlatChoice* m_audioQuality = nullptr;
    FlatChoice* m_videoQuality = nullptr;

    wxStaticText* m_codecLabel = nullptr;
    FlatChoice* m_videoCodec = nullptr;
    wxStaticBitmap* m_codecIcon = nullptr;

    FlatCollapsiblePane* m_advPane = nullptr;
    FlatSpinDouble* m_sleepRequestsSpin = nullptr;
    FlatSpinDouble* m_sleepIntervalSpin = nullptr;

    FlatGauge* m_playlistGauge = nullptr;
    FlatGauge* m_videoGauge = nullptr;
    wxStaticText* m_playlistLabel = nullptr;
    wxStaticText* m_videoLabel = nullptr;

    FlatButton* m_startBtn = nullptr;
    FlatButton* m_stopBtn = nullptr;
    FlatButton* m_pauseBtn = nullptr;
    FlatButton* m_openOutputBtn = nullptr;

    wxStaticText* m_playlistErrorLabel = nullptr;
    FlatCollapsiblePane* m_detailsPane = nullptr;

    FlatTabBook* m_tabs = nullptr;
    wxTextCtrl* m_log = nullptr;
    wxPanel* m_errorsTab = nullptr;
    wxScrolledWindow* m_errorPanel = nullptr;
    wxBoxSizer* m_errorSizer = nullptr;

    // --- state ---
    wxProcess* m_process = nullptr;
    wxProcess* m_scanProcess = nullptr;
    ProcType m_activeProc = ProcType::None;

    Lang m_lang = Lang::Ru;

    wxTimer  m_timer;
    wxTimer  m_componentTimer;
    wxString m_buffer;
    wxString m_scanBuffer;

    int  m_totalItems = 0;
    int  m_currentItem = 0;
    bool m_running = false;
    bool m_stoppedByUser = false;
    bool m_paused = false;

    PlaylistState m_playlistState = PlaylistState::Idle;
    VideoState    m_videoState = VideoState::Idle;
    wxString      m_playlistName;
    wxString      m_currentVideoName;

    std::map<wxString, TrackInfo>       m_trackInfo;
    std::map<wxString, wxStaticBitmap*> m_errorBitmaps;
    std::map<wxString, wxStaticText*>   m_errorTitleLabels;
    std::map<wxString, wxString>        m_errorBaseTitles;
    std::map<wxString, int>             m_itemNumberById;
    std::set<wxString>                  m_reportedErrorIds;
    wxString m_lastExtractedId;
    int m_scanLineCount = 0;

    std::map<int, wxWebRequest> m_activeRequests;
    std::map<int, wxString>     m_reqIdToTrack;

    std::vector<LabelTrans> m_labelTrans;
    std::vector<TipTrans>   m_tipTrans;
};
