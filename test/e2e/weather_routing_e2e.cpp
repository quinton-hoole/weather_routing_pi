/***************************************************************************
 *
 * Project:  OpenCPN Weather Routing plugin
 *
 ***************************************************************************
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 ***************************************************************************
 */

// weather_routing_e2e: computes one routing scenario headless, using the
// plugin's own routing code, and writes the outcome, route quality and
// computation cost as JSON.
//
//   weather_routing_e2e [--out result.json] [--max-steps N]
//                       [--max-seconds S] [--climatology DIR]
//                       [--gshhs poly-X-1.dat] [--verbose] <scenario-dir>
//
// A scenario directory contains scenario.xml: a WeatherRoutingConfiguration
// file (the plugin's format) with the <Position>s used and exactly one
// <Configuration>, plus a <Scenario> element describing the weather source:
//
//   <Scenario Name="..." Description="..."
//             Grib="forecast.grb2[;more.grb2]"
//             SyntheticWind="dir_deg speed_kn"
//             Climatology="1"
//             Land="gshhs" />
//
// Grib files are read and served as grib_pi serves them to the plugin;
// outside their time range there is no GRIB data, as with grib_pi, so routing
// falls back to climatology if the configuration allows it.
// SyntheticWind supplies a constant wind as climatology.
// Climatology="1" supplies climatology_pi's wind atlas and current data, read
// from --climatology DIR (default: $WEATHER_ROUTING_E2E_CLIMATOLOGY). Without
// a data directory such a scenario is skipped (exit status 77).
// Land="gshhs" detects land with an OpenCPN GSHHG coastline file, given by
// --gshhs FILE (default: $WEATHER_ROUTING_E2E_GSHHS); skipped without one.
// Otherwise the whole world is sea.
//
// Relative file names (Boat=, polar FileName=) are resolved against the
// scenario directory. Exit status: 0 if the scenario ran (whether or not a
// route was found; that is reported in the JSON), 2 on usage or setup errors,
// 77 if the scenario was skipped.

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <ctime>
#include <string>
#include <utility>
#include <vector>

#include <wx/wx.h>
#include <wx/ffile.h>
#include <wx/filefn.h>
#include <wx/filename.h>
#include <wx/init.h>
#include <wx/tokenzr.h>

#ifndef _WIN32
#include <sys/resource.h>
#endif

#include "tinyxml.h"

#include "ConfigurationXml.h"
#include "GribRecordSet.h"
#include "RouteMapOverlay.h"
#include "Utilities.h"
#include "climatology.h"
#include "georef.h"
#include "gshhs.h"
#include "mock_gshhs.h"
#include "mock_plugin_api.h"
#include "grib_timeline.h"

namespace {

// The plugin's routing class, driven synchronously instead of from a worker
// thread and the plugin's GRIB request timer.
class E2ERouteMap : public RouteMapOverlay {};

// ---------------------------------------------------------------------------
// Synthetic weather: a constant wind everywhere, supplied through the same
// hook climatology_pi uses. That hook (RouteMap::ClimatologyData) is a plain
// function pointer with no context argument, so the wind has to be global
// state (deviation from C++ Core Guidelines I.2), set once before routing.
struct SyntheticWind {
  double dir_deg = 0;
  double speed_kn = 0;
};
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables): see above
SyntheticWind g_synthetic_wind;

bool SyntheticClimatology(int setting, const wxDateTime&, double, double,
                          double& dir, double& speed) {
  if (setting != 0 /* WIND */) return false;
  dir = g_synthetic_wind.dir_deg;
  speed = g_synthetic_wind.speed_kn;
  return true;
}

// ---------------------------------------------------------------------------
// Minimal JSON output.
std::string JsonString(const wxString& s) {
  std::string in = s.ToStdString(wxConvUTF8);
  std::string out = "\"";
  for (unsigned char c : in) {
    switch (c) {
      case '"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        if (c < 0x20) {
          char buf[8];
          snprintf(buf, sizeof buf, "\\u%04x", c);
          out += buf;
        } else
          out += static_cast<char>(c);
    }
  }
  return out + "\"";
}

std::string JsonInteger(long v) { return std::to_string(v); }

std::string JsonNumber(double v) {
  if (!std::isfinite(v)) return "null";
  char buf[64];
  snprintf(buf, sizeof buf, "%.6g", v);
  return buf;
}

std::string JsonTime(const wxDateTime& t) {
  if (!t.IsValid()) return "null";
  return JsonString(t.FormatISOCombined(' '));
}

double PeakRssMb() {
#ifndef _WIN32
  struct rusage ru{};
  if (getrusage(RUSAGE_SELF, &ru) == 0) {
    // glibc declares ru_maxrss inside a union; reading it is the documented
    // way to use getrusage().
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access)
    const auto max_rss = static_cast<double>(ru.ru_maxrss);
#ifdef __APPLE__
    return max_rss / (1024.0 * 1024.0);  // bytes
#else
    return max_rss / 1024.0;  // kilobytes
#endif
  }
#endif
  return NAN;
}

// The same failure description the plugin shows in its State column
// (WeatherRouting::UpdateRouteMap).
wxString StateText(E2ERouteMap& map) {
  if (!map.Valid()) {
    wxString state = "Invalid Start/End";
    wxString error = map.GetError();
    wxString weatherError = map.GetWeatherForecastError();
    if (!error.IsEmpty())
      state += ": " + error;
    else if (!weatherError.IsEmpty())
      state += ": " + weatherError;
    return state;
  }
  if (!map.Finished()) return "Stopped (step or time limit)";
  if (map.ReachedDestination()) return "Complete";
  wxString state = "No route found";
  wxString weatherStatus = map.GetWeatherForecastError();
  if (!weatherStatus.IsEmpty())
    state += ": Grib: " + weatherStatus;
  else if (map.NoProgress())
    state +=
        wxString::Format(": no progress towards the destination for %g hours",
                         map.GetConfiguration().MaxNoProgressHours);
  wxString reasons = map.GetRejectionSummary();
  if (!reasons.IsEmpty()) state += ". Most common reasons: " + reasons;
  return state;
}

int Usage(const char* argv0) {
  fprintf(stderr,
          "usage: %s [--out result.json] [--max-steps N] [--max-seconds S] "
          "[--climatology DIR] [--gshhs poly-X-1.dat] [--verbose] "
          "<scenario-dir>\n",
          argv0);
  return 2;
}

int Fail(const wxString& msg) {
  fprintf(stderr, "weather_routing_e2e: %s\n", msg.ToStdString().c_str());
  return 2;
}

}  // namespace

int main(int argc, char** argv) {
  // Results must not depend on the machine's time zone.
#ifdef _WIN32
  _putenv_s("TZ", "UTC");
  _tzset();
#else
  setenv("TZ", "UTC", 1);
  tzset();
#endif

  wxString out_path;
  wxString scenario_dir;
  long max_steps = 100000;
  double max_seconds = 3600;
  bool verbose = false;
  wxString climatology_dir;
  wxGetEnv("WEATHER_ROUTING_E2E_CLIMATOLOGY", &climatology_dir);
  wxString gshhs_file;
  wxGetEnv("WEATHER_ROUTING_E2E_GSHHS", &gshhs_file);
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--out") && i + 1 < argc)
      out_path = argv[++i];
    else if (!strcmp(argv[i], "--max-steps") && i + 1 < argc)
      max_steps = atol(argv[++i]);
    else if (!strcmp(argv[i], "--max-seconds") && i + 1 < argc)
      max_seconds = atof(argv[++i]);
    else if (!strcmp(argv[i], "--climatology") && i + 1 < argc)
      climatology_dir = argv[++i];
    else if (!strcmp(argv[i], "--gshhs") && i + 1 < argc)
      gshhs_file = argv[++i];
    else if (!strcmp(argv[i], "--verbose"))
      verbose = true;
    else if (argv[i][0] == '-')
      return Usage(argv[0]);
    else if (scenario_dir.IsEmpty())
      scenario_dir = argv[i];
    else
      return Usage(argv[0]);
  }
  if (scenario_dir.IsEmpty()) return Usage(argv[0]);

  wxInitializer initializer;
  if (!initializer.IsOk()) return Fail("failed to initialise wxWidgets");
  // The routing code logs a lot at debug level; keep warnings and errors.
  if (!verbose) wxLog::SetLogLevel(wxLOG_Warning);

  wxFileName dir = wxFileName::DirName(scenario_dir);
  dir.MakeAbsolute();
  wxString scenario_file = dir.GetPathWithSep() + "scenario.xml";
  if (!out_path.IsEmpty()) {
    wxFileName o(out_path);
    o.MakeAbsolute();
    out_path = o.GetFullPath();
  }
  // Boat files name their polars relative to the current directory.
  if (!wxSetWorkingDirectory(dir.GetPath()))
    return Fail("cannot enter " + dir.GetPath());

  TiXmlDocument doc;
  if (!doc.LoadFile(scenario_file.mb_str()))
    return Fail("cannot load " + scenario_file);
  TiXmlElement* root = doc.RootElement();
  if (!root || strcmp(root->Value(), "OpenCPNWeatherRoutingConfiguration"))
    return Fail(scenario_file + ": not a WeatherRoutingConfiguration file");

  wxString name = dir.GetDirs().Last();
  wxString description;
  bool have_configuration = false;
  bool have_weather = false;
  bool use_climatology = false;
  const char* climatology_model = "none";
  bool use_gshhs = false;
  std::vector<wxString> grib_files;
  RouteMapConfiguration configuration;
  RouteMap::Positions.clear();
  for (TiXmlElement* e = root->FirstChildElement(); e;
       e = e->NextSiblingElement()) {
    if (!strcmp(e->Value(), "Position")) {
      RouteMap::Positions.push_back(
          RouteMapPosition(wxString::FromUTF8(e->Attribute("Name")),
                           AttributeDouble(e, "Latitude", NAN),
                           AttributeDouble(e, "Longitude", NAN),
                           wxString::FromUTF8(e->Attribute("GUID"))));
    } else if (!strcmp(e->Value(), "Configuration")) {
      if (have_configuration)
        return Fail(scenario_file + ": more than one <Configuration>");
      ReadRouteMapConfiguration(e, configuration, dir.GetPathWithSep());
      have_configuration = true;
    } else if (!strcmp(e->Value(), "Scenario")) {
      if (e->Attribute("Name")) name = wxString::FromUTF8(e->Attribute("Name"));
      description = wxString::FromUTF8(e->Attribute("Description"));
      if (const char* wind = e->Attribute("SyntheticWind")) {
        if (sscanf(wind, "%lf %lf", &g_synthetic_wind.dir_deg,
                   &g_synthetic_wind.speed_kn) != 2)
          return Fail(scenario_file + ": bad SyntheticWind");
        RouteMap::ClimatologyData = SyntheticClimatology;
        climatology_model = "synthetic";
        have_weather = true;
      }
      if (const char* grib = e->Attribute("Grib")) {
        wxStringTokenizer files(wxString::FromUTF8(grib), ";");
        while (files.HasMoreTokens()) {
          wxFileName f(files.GetNextToken().Trim().Trim(false));
          f.MakeAbsolute(dir.GetPath());
          grib_files.push_back(f.GetFullPath());
        }
        have_weather = have_weather || !grib_files.empty();
      }
      int climatology = 0;
      if (e->QueryIntAttribute("Climatology", &climatology) == TIXML_SUCCESS &&
          climatology) {
        use_climatology = true;
        climatology_model = "climatology_pi";
        have_weather = true;
      }
      if (const char* land = e->Attribute("Land")) {
        if (strcmp(land, "gshhs"))
          return Fail(scenario_file + ": Land must be \"gshhs\"");
        use_gshhs = true;
      }
    }
  }
  if (!have_configuration) return Fail(scenario_file + ": no <Configuration>");
  if (!have_weather)
    return Fail(scenario_file + ": <Scenario> gives no weather source");
  if (configuration.boatFileName.IsEmpty())
    return Fail(scenario_file + ": boat file not found");

  // The plugin writes files (e.g. polar cross-over contours, and the boat file
  // they are recorded in) under its data directory. Use a private temporary
  // one, and a copy of the boat file, so scenario files are never modified.
  wxString work_dir = wxFileName::CreateTempFileName("weather_routing_e2e");
  wxRemoveFile(work_dir);
  if (!wxFileName::Mkdir(work_dir, wxS_DIR_DEFAULT, wxPATH_MKDIR_FULL))
    return Fail("cannot create " + work_dir);
  class RemoveWorkDir {
  public:
    explicit RemoveWorkDir(wxString dir) : dir_(std::move(dir)) {}
    RemoveWorkDir(const RemoveWorkDir&) = delete;
    RemoveWorkDir& operator=(const RemoveWorkDir&) = delete;
    RemoveWorkDir(RemoveWorkDir&&) = delete;
    RemoveWorkDir& operator=(RemoveWorkDir&&) = delete;
    ~RemoveWorkDir() { wxFileName::Rmdir(dir_, wxPATH_RMDIR_RECURSIVE); }

  private:
    wxString dir_;
  } remove_work_dir(work_dir);
  SetMockPrivateApplicationDataLocation(work_dir);

  // Without land data the whole world is sea (the unit-test mock's default
  // is the opposite: everything is land).
  wxString land_model = "none";
  e2e_gshhs::GshhsPolyReader land;
  if (use_gshhs) {
    if (gshhs_file.IsEmpty() || !wxFileExists(gshhs_file)) {
      fprintf(stderr,
              "weather_routing_e2e: skipped %s: it needs a GSHHG coastline "
              "file; give --gshhs FILE or set WEATHER_ROUTING_E2E_GSHHS\n",
              name.ToStdString().c_str());
      return 77;
    }
    wxString gshhs_error;
    if (!land.Open(gshhs_file, gshhs_error)) return Fail(gshhs_error);
    g_mock_gshhs_crosses_land = [&land](double lat1, double lon1, double lat2,
                                        double lon2) {
      return land.CrossesLand(lat1, lon1, lat2, lon2);
    };
    land_model = "gshhs " + wxFileName(gshhs_file).GetFullName();
  } else
    g_mock_gshhs_crosses_land = [](double, double, double, double) {
      return false;
    };
  wxString boat_copy = work_dir + wxFileName::GetPathSeparator() +
                       wxFileName(configuration.boatFileName).GetFullName();
  if (!wxCopyFile(configuration.boatFileName, boat_copy))
    return Fail("cannot copy " + configuration.boatFileName);
  configuration.boatFileName = boat_copy;

  wxString error;
  auto t0 = std::chrono::steady_clock::now();

  // The plugin uses grib_pi's record sets through its own copies of grib_pi's
  // GribRecordSet and GribRecord classes, which must have the same layout.
  if (sizeof(::GribRecord) != GribTimeline::GribRecordSize() ||
      sizeof(::GribRecordSet) != GribTimeline::GribRecordSetSize())
    return Fail(
        "the plugin's GribRecord/GribRecordSet layout differs from "
        "grib_pi's");
  GribTimeline grib;
  if (!grib_files.empty() && !grib.Open(grib_files, error))
    return Fail("GRIB: " + error);

  if (use_climatology) {
    if (climatology_dir.IsEmpty() || !wxDirExists(climatology_dir)) {
      fprintf(stderr,
              "weather_routing_e2e: skipped %s: it needs climatology data; "
              "give --climatology DIR or set "
              "WEATHER_ROUTING_E2E_CLIMATOLOGY to an existing directory\n",
              name.ToStdString().c_str());
      return 77;
    }
    if (!e2e_climatology::Load(climatology_dir, error))
      return Fail("climatology data in " + climatology_dir + ": " + error);
    e2e_climatology::Install();
  }

  E2ERouteMap map;
  map.SetConfiguration(configuration);
  error = map.LoadBoat();
  if (!error.IsEmpty()) return Fail("loading boat: " + error);
  map.Reset();

  auto t1 = std::chrono::steady_clock::now();

  long steps = 0;
  bool limit_hit = false;
  while (!map.Finished()) {
    if (steps >= max_steps ||
        std::chrono::duration<double>(std::chrono::steady_clock::now() - t1)
                .count() > max_seconds) {
      limit_hit = true;
      break;
    }
    // What the plugin's GRIB_TIMELINE_RECORD_REQUEST / grib_pi reply does:
    // the record set interpolated to the time the route map needs, or none
    // outside the GRIB data (then routing falls back to climatology, if
    // allowed). SetNewGrib() copies the records it uses.
    if (map.NeedsGrib()) {
      if (GribTimeline::RecordSetPtr set =
              grib.RecordSetAt(map.NewTime().GetTicks())) {
        // grib_pi hands the plugin its own GribRecordSet through a message;
        // the plugin reads it as its copy of the class. The two have the
        // same layout (checked above), so this cast is what OpenCPN does
        // in effect (deviation from C++ Core Guidelines Type.1).
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
        map.SetNewGrib(reinterpret_cast<::GribRecordSet*>(set.get()));
      }
      map.RequestedGrib();
    }
    if (map.Propagate()) map.UpdateDestination();
    steps++;
  }

  auto t2 = std::chrono::steady_clock::now();

  RouteMapConfiguration c = map.GetConfiguration();
  int isochrones = 0, routes = 0, invroutes = 0, skippositions = 0,
      positions = 0;
  map.GetStatistics(isochrones, routes, invroutes, skippositions, positions);

  bool reached = map.Finished() && map.ReachedDestination();
  wxDateTime start = map.StartTime();
  wxDateTime end = reached ? map.EndTime() : wxDateTime();
  double duration_hours = reached && end.IsValid()
                              ? (end - start).GetSeconds().ToDouble() / 3600
                              : NAN;
  double great_circle_nm =
      DistGreatCircle(c.StartLat, c.StartLon, c.EndLat, c.EndLon);
  double closest_nm = NAN;
  // Legs of the route (between isochrone positions) that cross land: should
  // be 0 when land is detected.
  double land_crossings = NAN;
  if (Position* last = map.GetLastDestination()) {
    closest_nm = DistGreatCircle(last->lat, last->lon, c.EndLat, c.EndLon);
    if (use_gshhs) {
      land_crossings = 0;
      for (Position* p = last; p->parent; p = p->parent)
        if (land.CrossesLand(p->parent->lat, p->parent->lon, p->lat, p->lon))
          land_crossings++;
    }
  }

  std::string json = "{\n";
  json += "  \"scenario\": " + JsonString(name) + ",\n";
  json += "  \"description\": " + JsonString(description) + ",\n";
  json += "  \"weather\": {\n";
  json += "    \"grib_files\": " +
          JsonInteger(static_cast<long>(grib_files.size())) + ",\n";
  json += "    \"grib_records\": " +
          JsonInteger(static_cast<long>(grib.RecordCount())) + ",\n";
  json += "    \"grib_first_time\": " +
          JsonTime(grib_files.empty() ? wxDateTime()
                                      : wxDateTime(grib.FirstTime())) +
          ",\n";
  json += "    \"grib_last_time\": " +
          JsonTime(grib_files.empty() ? wxDateTime()
                                      : wxDateTime(grib.LastTime())) +
          ",\n";
  json += "    \"climatology\": " + JsonString(climatology_model) + ",\n";
  json += "    \"land\": " + JsonString(land_model) + "\n";
  json += "  },\n";
  json += "  \"outcome\": {\n";
  json += "    \"reached\": " + std::string(reached ? "true" : "false") + ",\n";
  json += "    \"state\": " + JsonString(StateText(map)) + ",\n";
  json += "    \"no_progress\": " +
          std::string(map.NoProgress() ? "true" : "false") + ",\n";
  json +=
      "    \"limit_hit\": " + std::string(limit_hit ? "true" : "false") + "\n";
  json += "  },\n";
  json += "  \"route\": {\n";
  json += "    \"start_time\": " + JsonTime(start) + ",\n";
  json += "    \"end_time\": " + JsonTime(end) + ",\n";
  json += "    \"duration_hours\": " + JsonNumber(duration_hours) + ",\n";
  json += "    \"distance_nm\": " +
          JsonNumber(map.RouteInfo(RouteMapOverlay::DISTANCE)) + ",\n";
  json += "    \"great_circle_nm\": " + JsonNumber(great_circle_nm) + ",\n";
  json += "    \"closest_approach_nm\": " + JsonNumber(closest_nm) + ",\n";
  json += "    \"land_crossings\": " + JsonNumber(land_crossings) + ",\n";
  json += "    \"avg_speed_kn\": " +
          JsonNumber(map.RouteInfo(RouteMapOverlay::AVGSPEED)) + ",\n";
  json += "    \"avg_wind_kn\": " +
          JsonNumber(map.RouteInfo(RouteMapOverlay::AVGWIND)) + ",\n";
  json += "    \"max_wind_kn\": " +
          JsonNumber(map.RouteInfo(RouteMapOverlay::MAXWIND)) + ",\n";
  json += "    \"upwind_percent\": " +
          JsonNumber(map.RouteInfo(RouteMapOverlay::PERCENTAGE_UPWIND)) + ",\n";
  json +=
      "    \"tacks\": " + JsonNumber(map.RouteInfo(RouteMapOverlay::TACKS)) +
      ",\n";
  json +=
      "    \"jibes\": " + JsonNumber(map.RouteInfo(RouteMapOverlay::JIBES)) +
      ",\n";
  json += "    \"sail_plan_changes\": " +
          JsonNumber(map.RouteInfo(RouteMapOverlay::SAIL_PLAN_CHANGES)) + ",\n";
  json += "    \"comfort\": " +
          JsonNumber(map.RouteInfo(RouteMapOverlay::COMFORT)) + "\n";
  json += "  },\n";
  json += "  \"cost\": {\n";
  json += "    \"steps\": " + JsonInteger(steps) + ",\n";
  json += "    \"isochrones\": " + JsonInteger(isochrones) + ",\n";
  json += "    \"routes\": " + JsonInteger(routes) + ",\n";
  json += "    \"positions\": " + JsonInteger(positions) + ",\n";
  json += "    \"load_seconds\": " +
          JsonNumber(std::chrono::duration<double>(t1 - t0).count()) + ",\n";
  json += "    \"route_seconds\": " +
          JsonNumber(std::chrono::duration<double>(t2 - t1).count()) + ",\n";
  json += "    \"peak_rss_mb\": " + JsonNumber(PeakRssMb()) + "\n";
  json += "  }\n";
  json += "}\n";

  if (out_path.IsEmpty()) {
    fputs(json.c_str(), stdout);
  } else {
    wxFFile f(out_path, "w");
    if (!f.IsOpened() || f.Write(json.data(), json.size()) != json.size())
      return Fail("cannot write " + out_path);
  }
  return 0;
}
