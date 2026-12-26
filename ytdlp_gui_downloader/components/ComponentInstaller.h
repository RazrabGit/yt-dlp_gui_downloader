#pragma once
#include <wx/wx.h>
#include <wx/webrequest.h>
#include <functional>
#include <vector>

class ComponentInstaller {
public:
    enum class Kind { YtDlp, Deno, Ffmpeg };

    struct Callbacks {
        std::function<wxString(const wxString& ru, const wxString& en)> translate;
        std::function<void(const wxString& label, wxFileOffset received,
            wxFileOffset total)> onProgress;
        std::function<void(const wxString& error)> onFinished;
    };

    ComponentInstaller() = default;

    void SetCallbacks(Callbacks cb);
    bool IsBusy() const { return m_busy; }
    int CurrentRequestId() const { return m_reqId; }
    const wxString& CurrentDir() const { return m_currentDir; }
    const wxString& CurrentLabel() const { return m_currentLabel; }

    void Start(wxEvtHandler* handler, const wxString& dir, bool onlyYtDlp);
    bool HandleWebRequestEvent(wxWebRequestEvent& e);
    void UpdateProgress();

    static wxString NormalizeDir(const wxString& rawDir);
    static wxString FindFile(const wxString& rawDir, const wxString& fileName);
    static wxString FindFfmpegLocation(const wxString& componentsDir,
        const wxString& ytdlpPath, const wxString& denoPath);

private:
    struct Task {
        Kind kind;
        wxString label;
        wxString url;
    };

    void startNext();
    bool processDownloaded(Kind kind, const wxString& srcFile, wxString& err);
    bool extractArchive(Kind kind, const wxString& zipPath, wxString& err);
    void finish(const wxString& error = wxString());
    wxString T(const wxString& ru, const wxString& en) const;

    Callbacks m_cb;
    wxEvtHandler* m_handler = nullptr;
    bool m_busy = false;
    int m_reqId = -1;
    wxWebRequest m_request;
    Kind m_currentKind = Kind::YtDlp;
    wxString m_currentDir;
    wxString m_currentLabel;
    std::vector<Task> m_queue;
};
