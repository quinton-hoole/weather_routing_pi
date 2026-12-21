// Counter of wxWidgets assertion failures seen by the test assert handler
// (see wx_assert_handler.cpp). Tests can check it is unchanged to verify that
// code ran without tripping any wx asserts. Always 0 if wx asserts are
// compiled out (wxDEBUG_LEVEL == 0).
#pragma once

extern int g_wx_assert_count;
