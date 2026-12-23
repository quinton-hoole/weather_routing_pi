// Make wxWidgets assertion failures non-interactive in the unit tests.
//
// The default wx assert handler on Windows shows a modal dialog, which hangs
// a headless test run (e.g. CI). Print the failure to stderr and continue, as
// wx does by default on Linux, so tests behave the same on all platforms.

#include <cstdio>

#include <wx/debug.h>
#include <wx/string.h>

#include "wx_assert_handler.h"

int g_wx_assert_count = 0;

#if wxDEBUG_LEVEL

static void PrintAssert(const wxString& file, int line, const wxString& func,
                        const wxString& cond, const wxString& msg) {
  ++g_wx_assert_count;
  std::fprintf(stderr, "%s(%d): assert \"%s\" failed in %s(): %s\n",
               static_cast<const char*>(file.utf8_str()), line,
               static_cast<const char*>(cond.utf8_str()),
               static_cast<const char*>(func.utf8_str()),
               static_cast<const char*>(msg.utf8_str()));
}

static const bool g_assert_handler_installed =
    (wxSetAssertHandler(PrintAssert), true);

#endif  // wxDEBUG_LEVEL
