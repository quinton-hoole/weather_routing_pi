// Stub implementations of the members of OpenCPN's PlugIn_Waypoint,
// PlugIn_Route, PlugIn_Track etc., which the plugin uses but which are
// normally provided by OpenCPN itself.
// @todo: Mock these classes properly using gmock.

#include <wx/wx.h>

#include <ocpn_plugin.h>

// Every field is initialised (C++ Core Guidelines C.41), and constructor
// arguments are kept, as OpenCPN does.

DECL_EXP PlugIn_Waypoint::PlugIn_Waypoint()
    : m_lat(0), m_lon(0), m_IsVisible(true), m_HyperlinkList(nullptr) {}
DECL_EXP PlugIn_Waypoint::PlugIn_Waypoint(double lat, double lon,
                                          const wxString &icon_ident,
                                          const wxString &wp_name,
                                          const wxString &GUID)
    : m_lat(lat),
      m_lon(lon),
      m_GUID(GUID),
      m_MarkName(wp_name),
      m_IsVisible(true),
      m_IconName(icon_ident),
      m_HyperlinkList(nullptr) {}
DECL_EXP PlugIn_Waypoint::~PlugIn_Waypoint() {}

DECL_EXP PlugIn_Waypoint_Ex::PlugIn_Waypoint_Ex()
    : PlugIn_Waypoint_Ex(0, 0, wxEmptyString, wxEmptyString) {}
DECL_EXP PlugIn_Waypoint_Ex::PlugIn_Waypoint_Ex(
    double lat, double lon, const wxString &icon_ident, const wxString &wp_name,
    const wxString &GUID, const double ScaMin, const bool bNameVisible,
    const int nRanges, const double RangeDistance, const wxColor RangeColor)
    : m_lat(lat),
      m_lon(lon),
      m_GUID(GUID),
      m_MarkName(wp_name),
      IsVisible(true),
      IsActive(false),
      scamin(ScaMin),
      b_useScamin(false),
      IsNameVisible(bNameVisible),
      nrange_rings(nRanges),
      RangeRingSpace(RangeDistance),
      RangeRingColor(RangeColor),
      IconName(icon_ident),
      m_HyperlinkList(nullptr) {}
DECL_EXP PlugIn_Waypoint_Ex::~PlugIn_Waypoint_Ex() {}

DECL_EXP PlugIn_Route::PlugIn_Route(void) : pWaypointList(nullptr) {}
DECL_EXP PlugIn_Route::~PlugIn_Route(void) {}

DECL_EXP PlugIn_Track::PlugIn_Track() : pWaypointList(nullptr) {}
DECL_EXP PlugIn_Track::~PlugIn_Track() {}

DECL_EXP PlugIn_Route_Ex::PlugIn_Route_Ex(void)
    : m_isActive(false), m_isVisible(true), pWaypointList(nullptr) {}
DECL_EXP PlugIn_Route_Ex::~PlugIn_Route_Ex(void) {}
