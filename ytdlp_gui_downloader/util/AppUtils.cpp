#include "AppUtils.h"

#include <wx/filename.h>
#include <wx/utils.h>
#include <map>
#include <vector>

#ifdef __WXMSW__
#include <windows.h>
#include <tlhelp32.h>
#endif

namespace app {

wxString quoteArg(const wxString& arg) {
    if (arg.IsEmpty()) return wxT("\"\"");
    if (arg.Find(' ') == wxNOT_FOUND &&
        arg.Find('\t') == wxNOT_FOUND &&
        arg.Find('"') == wxNOT_FOUND) {
        return arg;
    }
    wxString res = wxT("\"");
    for (size_t i = 0; i < arg.length(); ++i) {
        size_t backslashes = 0;
        while (i < arg.length() && arg[i] == '\\') { ++backslashes; ++i; }
        if (i == arg.length()) {
            res += wxString('\\', backslashes * 2);
            break;
        }
        else if (arg[i] == '"') {
            res += wxString('\\', backslashes * 2 + 1);
            res += '"';
        }
        else {
            res += wxString('\\', backslashes);
            res += arg[i];
        }
    }
    res += wxT("\"");
    return res;
}

bool findExecutable(const wxString& exe) {
    if (exe.IsEmpty()) return false;
    if (wxIsAbsolutePath(exe))
        return wxFileExists(exe) && !wxDirExists(exe);
    if (wxDirExists(exe)) return false;
    if (wxFileExists(exe)) return true;

    wxPathList pathList;
    pathList.AddEnvList("PATH");
    for (size_t i = 0; i < pathList.GetCount(); ++i) {
        const wxString& dir = pathList[i];
        if (dir.IsEmpty()) continue;
        wxFileName fn(dir, exe);
        if (fn.FileExists() && !fn.IsDir()) return true;
    }
    return false;
}

#ifdef __WXMSW__
static void collectProcessTree(DWORD rootPid, std::vector<DWORD>& out) {
    out.clear();
    std::map<DWORD, std::vector<DWORD>> children;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe;
        pe.dwSize = sizeof(pe);
        if (Process32FirstW(snap, &pe)) {
            do {
                children[pe.th32ParentProcessID].push_back(pe.th32ProcessID);
            } while (Process32NextW(snap, &pe));
        }
        CloseHandle(snap);
    }

    std::vector<DWORD> queue;
    queue.push_back(rootPid);
    out.push_back(rootPid);
    while (!queue.empty()) {
        DWORD p = queue.back();
        queue.pop_back();
        auto it = children.find(p);
        if (it != children.end()) {
            for (DWORD c : it->second) {
                out.push_back(c);
                queue.push_back(c);
            }
        }
    }
}
#endif

bool setProcessTreeSuspended(unsigned long rootPid, bool suspend) {
#ifdef __WXMSW__
    if (rootPid == 0) return false;

    std::vector<DWORD> pids;
    collectProcessTree((DWORD)rootPid, pids);

    bool any = false;
    for (DWORD pid : pids) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        if (snap == INVALID_HANDLE_VALUE) continue;

        THREADENTRY32 te;
        te.dwSize = sizeof(te);
        if (Thread32First(snap, &te)) {
            do {
                if (te.th32OwnerProcessID == pid) {
                    HANDLE th = OpenThread(THREAD_SUSPEND_RESUME, FALSE,
                        te.th32ThreadID);
                    if (th) {
                        if (suspend) {
                            if (SuspendThread(th) != (DWORD)-1) any = true;
                        }
                        else {
                            if (ResumeThread(th) != (DWORD)-1) any = true;
                        }
                        CloseHandle(th);
                    }
                }
            } while (Thread32Next(snap, &te));
        }
        CloseHandle(snap);
    }
    return any;
#else
    (void)rootPid;
    (void)suspend;
    return false;
#endif
}

bool isNaString(const wxString& s) {
    wxString t = s;
    t.Trim(true).Trim(false);
    if (t.IsEmpty()) return true;
    wxString low = t.Lower();
    return low == "na" || low == "none" || low == "null" || low == "undefined";
}

} // namespace app
