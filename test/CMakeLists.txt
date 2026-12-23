cmake_minimum_required(VERSION 3.15.0)

project(weather_routing_pi_tests)
set(CMAKE_CXX_STANDARD 17)
message(STATUS "Building weather routing plugin tests")
# make sure to use a Debug build, for coverage
set(CMAKE_BUILD_TYPE "Debug")

include(CTest)
include(GoogleTest)

message(STATUS "Downloading and building gtest from source (if required)")
# As per https://google.github.io/googletest/quickstart-cmake.html
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.16.0 # Released 2025-02-07
    FIND_PACKAGE_ARGS NAMES googletest VERSION 1.16.0  # Only download and build if it's not already available via find_package
  )
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
# The plugin sets BUILD_SHARED_LIBS globally (cmake/PluginCompiler.cmake); build
# gtest/gmock as static libraries so the test executable needs no extra DLLs.
set(BUILD_SHARED_LIBS OFF)
FetchContent_MakeAvailable(googletest)

# Find required packages
find_package(wxWidgets COMPONENTS 
core 
base 
net
xml
html
adv
aui
REQUIRED)

# The plugin's sources plus a mock of the OpenCPN plugin API, built once as a
# static library so that the unit tests and other headless tools (e.g. the
# end-to-end routing runner) can share it without OpenCPN or a display.
set(HEADLESS_LIB weather_routing_headless)

set(MOCK_SRC
    # Mock source files, in alphabetical order
    mock_plugin_api.cpp
    mock_plugin_impl.c # For functions with "C" linkage
    mock_plugin_impl.cpp # For functions with C++ linkage.
    mock_plugin_objects.cpp # PlugIn_Waypoint, PlugIn_Route etc. members
)

set(PLUGIN_SRC
    # Plugin files, in alphabetical order
    ${CMAKE_SOURCE_DIR}/src/AboutDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/Boat.cpp
    ${CMAKE_SOURCE_DIR}/src/BoatDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/ConfigurationBatchDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/ConfigurationDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/ConfigurationXml.cpp
    ${CMAKE_SOURCE_DIR}/src/ConstraintChecker.cpp
    ${CMAKE_SOURCE_DIR}/src/EditPolarDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/FilterRoutesDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/GribRecord.cpp
    ${CMAKE_SOURCE_DIR}/src/georef.cpp
    ${CMAKE_SOURCE_DIR}/src/icons.cpp
    ${CMAKE_SOURCE_DIR}/src/LineBufferOverlay.cpp
    ${CMAKE_SOURCE_DIR}/src/IsoRoute.cpp
    ${CMAKE_SOURCE_DIR}/src/navobj_util.cpp
    ${CMAKE_SOURCE_DIR}/src/PlotDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/PolygonRegion.cpp
    ${CMAKE_SOURCE_DIR}/src/Polar.cpp
    ${CMAKE_SOURCE_DIR}/src/Position.cpp
    ${CMAKE_SOURCE_DIR}/src/ReportDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/RoutingTablePanel.cpp
    ${CMAKE_SOURCE_DIR}/src/RouteMap.cpp
    ${CMAKE_SOURCE_DIR}/src/RouteMapOverlay.cpp
    ${CMAKE_SOURCE_DIR}/src/RoutePoint.cpp
    ${CMAKE_SOURCE_DIR}/src/RouteSimplifier.cpp
    ${CMAKE_SOURCE_DIR}/src/SettingsDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/StatisticsDialog.cpp
    ${CMAKE_SOURCE_DIR}/src/SunCalculator.cpp
    ${CMAKE_SOURCE_DIR}/src/Utilities.cpp
    ${CMAKE_SOURCE_DIR}/src/WeatherDataProvider.cpp
    ${CMAKE_SOURCE_DIR}/src/WeatherRouting.cpp
    ${CMAKE_SOURCE_DIR}/src/WeatherRoutingUI.cpp
    ${CMAKE_SOURCE_DIR}/src/weather_routing_pi.cpp
    ${CMAKE_SOURCE_DIR}/src/zuFile.cpp
)

add_library(${HEADLESS_LIB} STATIC ${PLUGIN_SRC} ${MOCK_SRC})

set(SRC
    # Test source files, in alphabetical order
    ConfigurationXml_tests.cpp
    ConstraintChecker_land_tests.cpp
    ConstraintChecker_tests.cpp
    e2e_climatology_tests.cpp
    e2e_gshhs_tests.cpp
    e2e/climatology.cpp
    e2e/gshhs.cpp
    georef_tests.cpp
    IsoRoute_tests.cpp
    Polar_tests.cpp
    PolygonRegion_tests.cpp
    Position_tests.cpp
    RouteMap_tests.cpp
    RoutePoint_tests
    Utilities_tests.cpp
    wx_assert_handler.cpp  # Non-interactive wx asserts (no dialog on Windows)
)
add_executable(${PROJECT_NAME} ${SRC})
target_link_libraries(${PROJECT_NAME} PRIVATE ${HEADLESS_LIB})

# Compile and link with code coverage (only for GCC or Clang)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${HEADLESS_LIB} PUBLIC -coverage)
    target_link_options(${HEADLESS_LIB} PUBLIC -coverage)
endif()

# Uncomment include directories as needed - @todo tests should inherit this from main plugin
target_include_directories(${HEADLESS_LIB}
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_BINARY_DIR}/include
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/opencpn-libs/${PKG_API_LIB}/include
        ${CMAKE_SOURCE_DIR}/opencpn-libs/libtess2/include
        ${CMAKE_SOURCE_DIR}/opencpn-libs/tinyxml/include
        ${CMAKE_SOURCE_DIR}/opencpn-libs/plugin_dc/dc_utils/include
        ${CMAKE_SOURCE_DIR}/opencpn-libs/jsonlib/include
        ${CMAKE_SOURCE_DIR}/opencpn-libs/odapi
        ${CMAKE_SOURCE_DIR}/opencpn-libs/pugixml
        ${wxWidgets_INCLUDE_DIRS}
)

# Uncomment required libraries as needed - @todo tests should inherit this from main plugin
target_link_libraries(${HEADLESS_LIB}
    PUBLIC
        ${wxWidgets_LIBRARIES}
        ocpn::api
        ocpn::libtess2
        ocpn::pugixml
        ocpn::tinyxml
        ocpn::plugin-dc  # dc-utils plus OpenGL and GLU, as the plugin links
        ocpn::jsonlib
        # ocpn::api_wx32
        # ocpn::iso8211
        # ocpn::json-schema-validator
        # ocpn::wxsvg
        ocpn::bzip2
        ocpn::zlib
)
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        GTest::gtest_main
        GTest::gmock_main
)

# MSVC only defines M_PI and friends in <cmath> with _USE_MATH_DEFINES.
if (MSVC)
  target_compile_definitions(${HEADLESS_LIB} PUBLIC _USE_MATH_DEFINES)
endif ()

# opencpn-libs' ocpn_plugin.h uses uint8_t/uint64_t without including
# <cstdint>. Older toolchains pulled it in indirectly; GCC 15 (flatpak SDK
# 25.08) does not, so files that include ocpn_plugin.h first fail to compile.
# Force-include it for the test build until the header is fixed upstream.
if (NOT MSVC)
  target_compile_options(${PROJECT_NAME} PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:-include$<SEMICOLON>cstdint>
  )
endif ()

# MSVC: ocpn_plugin.h marks the API classes DECL_EXP (__declspec(dllexport)),
# which makes every translation unit emit their vtables and so import every
# virtual method (incl. unused classes such as PlugInChartBase) from
# opencpn.exe, which the test executable then needs at runtime. A test
# executable exports nothing, so define DECL_EXP empty for it and for the
# static dc_utils library (which includes ocpn_plugin.h via pidc.h). This only
# affects test builds; the packaged plugin is built separately.
if (MSVC)
  target_compile_definitions(${HEADLESS_LIB} PUBLIC DECL_EXP=)
  if (TARGET _DC_UTILS)
    target_compile_definitions(_DC_UTILS PRIVATE DECL_EXP=)
  endif ()
endif ()

# Windows: OpenGL headers (GL/glext.h etc.) come from opencpn-libs/WindowsHeaders,
# as for the main plugin (see cmake/PluginLibs.cmake).
if (TARGET windows::headers)
  target_link_libraries(${HEADLESS_LIB} PUBLIC windows::headers)
endif ()

# Workaround as per https://discourse.cmake.org/t/how-to-get-an-lc-rpath-and-rpath-prefix-on-a-dylib-on-macos/5540/5
# TODO: Quinton: Make this robust on non-Mac platforms.
set_target_properties(${PROJECT_NAME} PROPERTIES
    BUILD_RPATH "../lib"
    INSTALL_RPATH "../lib"    
    )

    target_compile_definitions(weather_routing_pi_tests
    PUBLIC
        USE_MOCK_DEFS CMAKE_BINARY_DIR="${CMAKE_BINARY_DIR}"
        TESTDATADIR="${CMAKE_CURRENT_LIST_DIR}/testdata"
        UNIT_TESTS
)

# Add the test
add_test(NAME weather_routing_pi_tests COMMAND weather_routing_pi_tests)
# PRE_TEST: list the tests when ctest runs, not as a post-build step, so the
# runtime environment (e.g. PATH for DLLs on Windows) only matters to ctest.
gtest_discover_tests(${PROJECT_NAME} DISCOVERY_MODE PRE_TEST)

# Create UNIT_UNDER_TEST_OBJECT_DIR variable
set(OBJECT_DIR ${CMAKE_BINARY_DIR}/test/CMakeFiles/${HEADLESS_LIB}.dir)
set(UNIT_UNDER_TEST_OBJECT_DIR ${OBJECT_DIR}/__/src)
message("-- Object files under test are assumed to be under: ${UNIT_UNDER_TEST_OBJECT_DIR}")

# Create the coverage target. Run coverage tests with 'make coverage'
add_custom_target(coverage
    COMMAND ${CMAKE_MAKE_PROGRAM} test
)

# Add a custom command to the coverage target that runs gcov, only for src files
add_custom_command(TARGET coverage
    COMMAND gcov -n -s ${CMAKE_SOURCE_DIR}/src -r ${UNIT_UNDER_TEST_OBJECT_DIR}/*.o 
)
# End-to-end routing runner: computes a scenario (test/e2e/scenarios/<name>)
# with the plugin's routing code and prints outcome, route quality and cost
# as JSON. See test/e2e/README.md.
# grib_pi's GRIB reader, vendored from OpenCPN (see e2e/grib_pi/VENDORED.md).
set(E2E_GRIB_SRC
    e2e/grib_pi/grib_reader.cpp
    e2e/grib_pi/grib_record.cpp
    e2e/grib_pi/grib_v1_record.cpp
    e2e/grib_pi/grib_v2_record.cpp
    e2e/grib_timeline.cpp
    e2e/climatology.cpp
    e2e/gshhs.cpp
)
add_executable(weather_routing_e2e e2e/weather_routing_e2e.cpp ${E2E_GRIB_SRC})
# Reading climatology data loops over ~50 million bytes; unoptimised (Debug)
# that takes ~15 s per scenario.
if(NOT MSVC)
  set_source_files_properties(e2e/climatology.cpp PROPERTIES
      COMPILE_OPTIONS "-O2")
endif()
target_link_libraries(weather_routing_e2e PRIVATE ${HEADLESS_LIB})
target_include_directories(weather_routing_e2e PRIVATE ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/e2e)
set_target_properties(weather_routing_e2e PROPERTIES
    BUILD_RPATH "../lib"
    INSTALL_RPATH "../lib"
)

# Smoke tests of the runner itself; the full scenario suite and baseline
# comparison are run separately.
set(E2E_SCENARIOS ${CMAKE_CURRENT_LIST_DIR}/e2e/scenarios)

# Scenarios that route beyond their GRIB use climatology_pi's data, and
# scenarios that detect land an OpenCPN GSHHG coastline file. The
# e2e.fetch-climatology and e2e.fetch-gshhs tests download them (pinned and
# checksummed) on first use. With WR_E2E_FETCH_DATA off, scenarios needing
# them are skipped unless the data is already in place.
option(WR_E2E_FETCH_DATA "Download climatology and GSHHG data for e2e tests"
    ON)
set(WR_E2E_CLIMATOLOGY_DIR ${CMAKE_BINARY_DIR}/e2e-climatology CACHE PATH
    "climatology_pi data directory for the e2e scenarios")
set(WR_E2E_GSHHS_DIR ${CMAKE_BINARY_DIR}/e2e-gshhs CACHE PATH
    "Directory of the GSHHG coastline file for the e2e scenarios")
set(WR_E2E_GSHHS_QUALITY h CACHE STRING
    "GSHHG coastline resolution for the e2e scenarios: c, l, i, h or f")
set(E2E_GSHHS_FILE ${WR_E2E_GSHHS_DIR}/poly-${WR_E2E_GSHHS_QUALITY}-1.dat)
if(WR_E2E_FETCH_DATA)
  add_test(NAME e2e.fetch-climatology
      COMMAND ${CMAKE_COMMAND} -DDEST=${WR_E2E_CLIMATOLOGY_DIR}
          -P ${CMAKE_CURRENT_LIST_DIR}/e2e/fetch_climatology.cmake)
  set_tests_properties(e2e.fetch-climatology PROPERTIES
      FIXTURES_SETUP e2e_climatology)
  add_test(NAME e2e.fetch-gshhs
      COMMAND ${CMAKE_COMMAND} -DDEST=${WR_E2E_GSHHS_DIR}
          -DQUALITY=${WR_E2E_GSHHS_QUALITY}
          -P ${CMAKE_CURRENT_LIST_DIR}/e2e/fetch_gshhs.cmake)
  set_tests_properties(e2e.fetch-gshhs PROPERTIES FIXTURES_SETUP e2e_gshhs)
endif()

# add_e2e_scenario(<name> <pass-regex> [CLIMATOLOGY] [LAND]): runs
# scenarios/<name>, passing if its JSON result matches <pass-regex>.
function(add_e2e_scenario name regex)
  cmake_parse_arguments(ARG "CLIMATOLOGY;LAND" "" "" ${ARGN})
  set(args)
  set(fixtures)
  if(ARG_CLIMATOLOGY)
    list(APPEND args --climatology ${WR_E2E_CLIMATOLOGY_DIR})
    list(APPEND fixtures e2e_climatology)
  endif()
  if(ARG_LAND)
    list(APPEND args --gshhs ${E2E_GSHHS_FILE})
    list(APPEND fixtures e2e_gshhs)
  endif()
  add_test(NAME e2e.${name}
      COMMAND weather_routing_e2e ${args} ${E2E_SCENARIOS}/${name})
  set_tests_properties(e2e.${name} PROPERTIES
      PASS_REGULAR_EXPRESSION "${regex}"
      SKIP_REGULAR_EXPRESSION "weather_routing_e2e: skipped")
  if(fixtures)
    set_tests_properties(e2e.${name} PROPERTIES FIXTURES_REQUIRED "${fixtures}")
  endif()
endfunction()

add_e2e_scenario(synthetic-reach "\"reached\": true")
add_e2e_scenario(synthetic-no-progress "\"no_progress\": true")
add_e2e_scenario(niue-vavau-2026-09-14
    "\"reached\": true.*\"land_crossings\": 0," LAND)
add_e2e_scenario(synthetic-around-oahu
    "\"reached\": true.*\"land_crossings\": 0," LAND)
add_e2e_scenario(niue-vavau-grib-ends "Isochrone exceeds GRIB data range")
add_e2e_scenario(niue-vavau-grib-then-climatology "\"reached\": true"
    CLIMATOLOGY)
add_e2e_scenario(santa-cruz-kaneohe-2026-09-23 "\"reached\": true"
    CLIMATOLOGY)
