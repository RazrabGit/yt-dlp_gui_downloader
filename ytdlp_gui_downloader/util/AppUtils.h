#pragma once
#include <wx/wx.h>

namespace app {

wxString quoteArg(const wxString& arg);
bool findExecutable(const wxString& exe);
bool setProcessTreeSuspended(unsigned long rootPid, bool suspend);
bool isNaString(const wxString& s);

} // namespace app
