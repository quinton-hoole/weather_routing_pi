#include <gmock/gmock.h>
#include <ocpn_plugin.h>

// @todo: Mock these classes properly using gmock.
// For now we just define stub implementations of the 
// actual members of PlugIn_Waypoint, PlugIn_Track, etc
// So that tests compile and link correctly.
class PlugIn_Waypoint_Mock : public PlugIn_Waypoint {
    public:
        // MOCK_METHOD(, Plugin_Waypoint_Mock, ());
};

// The stub definitions of the PlugIn_Waypoint, PlugIn_Route, PlugIn_Track
// etc. members are in mock_plugin_objects.cpp, part of the headless library.
