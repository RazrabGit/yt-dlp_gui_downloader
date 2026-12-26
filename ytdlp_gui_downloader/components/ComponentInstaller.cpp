#include "ComponentInstaller.h"

#include <wx/filename.h>
#include <wx/confbase.h>
#include <wx/utils.h>
#include <wx/zipstrm.h>
#include <wx/wfstream.h>

void ComponentInstaller::SetCallbacks(Callbacks cb) {
    m_cb = std::move(cb);
}

wxString ComponentInstaller::T(const wxString& ru, const wxString& en) const {
    return m_cb.translate ? m_cb.translate(ru, en) : ru;
}

wxString ComponentInstaller::NormalizeDir(const wxString& rawDir) {
    wxString dir = rawDir;
    dir.Trim(true).Trim(false);
    if (dir.IsEmpty()) return wxString();
    dir = wxExpandEnvVars(dir);
    wxFileName fn = wxFileName::DirName(dir);
    if (!fn.IsAbsolute()) fn.MakeAbsolute();
    wxString full = fn.GetFullPath();
    while (full.length() > 3 &&
        (full.Last() == '\\' || full.Last() == '/')) {
        full.RemoveLast();
    }
    return full;
}

wxString ComponentInstaller::FindFile(const wxString& rawDir,
    const wxString& fileName) {
    wxString dir = rawDir;
    dir.Trim(true).Trim(false);
    if (dir.IsEmpty()) return wxString();
    wxString p1 = dir + wxFILE_SEP_PATH + fileName;
    if (wxFileExists(p1)) return p1;
    wxString p2 = dir + wxFILE_SEP_PATH + "bin" + wxFILE_SEP_PATH + fileName;
    if (wxFileExists(p2)) return p2;
    return wxString();
}

wxString ComponentInstaller::FindFfmpegLocation(const wxString& componentsDir,
    const wxString& ytdlpPath, const wxString& denoPath) {
    auto checkDir = [](const wxString& dir) -> wxString {
        if (dir.IsEmpty() || !wxDirExists(dir)) return wxString();
        if (wxFileExists(dir + wxFILE_SEP_PATH + "ffmpeg.exe") ||
            wxFileExists(dir + wxFILE_SEP_PATH + "ffprobe.exe")) {
            return dir;
        }
        wxString bin = dir + wxFILE_SEP_PATH + "bin";
        if (wxFileExists(bin + wxFILE_SEP_PATH + "ffmpeg.exe") ||
            wxFileExists(bin + wxFILE_SEP_PATH + "ffprobe.exe")) {
            return bin;
        }
        return wxString();
    };

    wxString loc = checkDir(NormalizeDir(componentsDir));
    if (!loc.IsEmpty()) return loc;

    wxString p = ytdlpPath;
    p.Trim(true).Trim(false);
    if (!p.IsEmpty()) {
        wxFileName fn(p);
        loc = checkDir(fn.GetPath());
        if (!loc.IsEmpty()) return loc;
    }

    p = denoPath;
    p.Trim(true).Trim(false);
    if (!p.IsEmpty()) {
        wxFileName fn(p);
        loc = checkDir(fn.GetPath());
        if (!loc.IsEmpty()) return loc;
    }
    return wxString();
}

void ComponentInstaller::Start(wxEvtHandler* handler, const wxString& dir,
    bool onlyYtDlp) {
    if (m_busy) return;

    static const wxString kYtDlpUrl =
        "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe";
    static const wxString kDenoUrl =
        "https://github.com/denoland/deno/releases/latest/download/deno-x86_64-pc-windows-msvc.zip";
    static const wxString kFfmpegUrl =
        "https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl-shared.zip";

    m_handler = handler;
    m_busy = true;
    m_currentDir = dir;
    m_currentLabel.clear();
    m_queue.clear();

    m_queue.push_back({ Kind::YtDlp, "yt-dlp", kYtDlpUrl });
    if (!onlyYtDlp) {
        if (FindFile(dir, "deno.exe").IsEmpty()) {
            m_queue.push_back({ Kind::Deno, "Deno", kDenoUrl });
        }
        if (FindFile(dir, "ffmpeg.exe").IsEmpty() ||
            FindFile(dir, "ffprobe.exe").IsEmpty()) {
            m_queue.push_back({ Kind::Ffmpeg, "FFmpeg", kFfmpegUrl });
        }
    }

    startNext();
}

void ComponentInstaller::startNext() {
    if (m_queue.empty()) {
        finish();
        return;
    }
    Task task = m_queue.front();
    m_queue.erase(m_queue.begin());
    m_currentKind = task.kind;
    m_currentLabel = task.label;

    if (m_cb.onProgress)
        m_cb.onProgress(m_currentLabel, 0, 0);

    int reqId = wxWindow::NewControlId();
    wxWebRequest req = wxWebSession::GetDefault().CreateRequest(
        m_handler, task.url, reqId);
    if (!req.IsOk()) {
        finish(T("не удалось создать сетевой запрос.",
            "could not create network request."));
        return;
    }
    req.SetHeader("User-Agent", "yt-dlp-gui-downloader/1.0");
    req.SetStorage(wxWebRequest::Storage_File);

    m_reqId = reqId;
    m_request = req;
    m_request.Start();
}

bool ComponentInstaller::HandleWebRequestEvent(wxWebRequestEvent& e) {
    if (m_reqId == -1 || e.GetId() != m_reqId) return false;

    wxWebRequest::State state = e.GetState();
    if (state == wxWebRequest::State_Active) {
        wxFileOffset total = 0;
        if (e.GetResponse().IsOk())
            total = e.GetResponse().GetContentLength();
        if (m_cb.onProgress)
            m_cb.onProgress(m_currentLabel, e.GetRequest().GetBytesReceived(), total);
        return true;
    }
    if (state == wxWebRequest::State_Completed) {
        wxString dataFile = e.GetDataFile();
        if (dataFile.IsEmpty() && e.GetResponse().IsOk())
            dataFile = e.GetResponse().GetDataFile();
        m_reqId = -1;
        wxString err;
        if (!processDownloaded(m_currentKind, dataFile, err)) {
            finish(err);
            return true;
        }
        startNext();
        return true;
    }
    if (state == wxWebRequest::State_Failed ||
        state == wxWebRequest::State_Cancelled ||
        state == wxWebRequest::State_Unauthorized) {
        m_reqId = -1;
        wxString err = e.GetErrorDescription();
        if (err.IsEmpty() && e.GetResponse().IsOk())
            err = e.GetResponse().GetStatusText();
        if (err.IsEmpty()) err = T("ошибка сети", "network error");
        finish(err);
        return true;
    }
    return true;
}

void ComponentInstaller::UpdateProgress() {
    if (!m_busy || m_reqId == -1) return;
    wxFileOffset total = 0;
    if (m_request.GetResponse().IsOk())
        total = m_request.GetResponse().GetContentLength();
    if (m_cb.onProgress)
        m_cb.onProgress(m_currentLabel, m_request.GetBytesReceived(), total);
}

bool ComponentInstaller::processDownloaded(Kind kind, const wxString& srcFile,
    wxString& err) {
    if (srcFile.IsEmpty() || !wxFileExists(srcFile)) {
        err = T("скачанный файл не найден.", "downloaded file not found.");
        return false;
    }
    if (kind == Kind::YtDlp) {
        wxString target = m_currentDir + wxFILE_SEP_PATH + "yt-dlp.exe";
        wxString tmp = target + ".new";
        if (!wxCopyFile(srcFile, tmp, true)) {
            err = T("не удалось сохранить yt-dlp.exe.",
                "could not save yt-dlp.exe.");
            return false;
        }
        if (!wxRenameFile(tmp, target, true)) {
            wxRemoveFile(tmp);
            err = T(
                "не удалось заменить yt-dlp.exe (возможно, файл сейчас используется).",
                "could not replace yt-dlp.exe (the file may be in use).");
            return false;
        }
        return true;
    }
    return extractArchive(kind, srcFile, err);
}

bool ComponentInstaller::extractArchive(Kind kind, const wxString& zipPath,
    wxString& err) {
    wxFileInputStream fis(zipPath);
    if (!fis.IsOk()) {
        err = T("не удалось открыть скачанный архив.",
            "could not open downloaded archive.");
        return false;
    }
    wxZipInputStream zip(fis);
    wxZipEntry* entry = nullptr;
    bool gotMain = false;
    while ((entry = zip.GetNextEntry()) != nullptr) {
        wxString name = entry->GetName();
        wxString base = wxFileName(name).GetFullName().Lower();
        wxString destName;
        if (kind == Kind::Deno) {
            if (base == "deno.exe") destName = "deno.exe";
            else if (base == "license" || base == "license.txt" ||
                base == "license.md") destName = "Deno-LICENSE.txt";
        }
        else if (kind == Kind::Ffmpeg) {
            if (base == "ffmpeg.exe" || base == "ffprobe.exe" ||
                base == "ffplay.exe" || base.EndsWith(".dll")) {
                destName = base;
            }
            else if (base == "license" || base == "license.txt") {
                destName = "FFmpeg-LICENSE.txt";
            }
        }

        if (!destName.IsEmpty()) {
            wxString destPath = m_currentDir + wxFILE_SEP_PATH + destName;
            wxFileOutputStream out(destPath);
            if (!out.IsOk()) {
                delete entry;
                err = T("не удалось записать файл: ", "could not write file: ")
                    + destPath;
                return false;
            }
            zip.Read(out);
            out.Close();
            if (destName == "deno.exe" || destName == "ffmpeg.exe" ||
                destName == "ffprobe.exe") {
                gotMain = true;
            }
        }
        delete entry;
    }
    if (!gotMain) {
        err = T("в архиве не найдены нужные исполняемые файлы.",
            "required executables were not found in the archive.");
        return false;
    }
    return true;
}

void ComponentInstaller::finish(const wxString& error) {
    m_busy = false;
    m_reqId = -1;
    m_queue.clear();
    if (m_cb.onFinished)
        m_cb.onFinished(error);
}
