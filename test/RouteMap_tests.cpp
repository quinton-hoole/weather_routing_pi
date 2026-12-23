// End-to-end tests of RouteMap::Propagate: when a route reaches its
// destination, and when it gives up after making no progress.

#include <gtest/gtest.h>

#include "Polar.h"
#include "RouteMap.h"

namespace {

// RouteMap is abstract only for its locking and abort hooks.
class TestRouteMap : public RouteMap {
public:
  void Lock() override {}
  void Unlock() override {}
  bool TestAbort() override { return false; }
  const IsoChronList& Isochrones() const { return origin; }
};

// Constant 12 knot northerly, standing in for climatology data.
bool Northerly12(int /*setting*/, const wxDateTime& /*time*/, double /*lat*/,
                 double /*lon*/, double& dir, double& speed) {
  dir = 0;
  speed = 12;
  return true;
}

class RouteMapTest : public ::testing::Test {
protected:
  void SetUp() override {
    saved_climatology_ = RouteMap::ClimatologyData;
    RouteMap::ClimatologyData = Northerly12;
    saved_positions_ = RouteMap::Positions;
    RouteMap::Positions.clear();
    RouteMap::Positions.push_back(RouteMapPosition("Start", 10, -30));
    // 60 nm dead upwind, and 60 nm dead downwind.
    RouteMap::Positions.push_back(RouteMapPosition("Upwind", 11, -30));
    RouteMap::Positions.push_back(RouteMapPosition("Downwind", 9, -30));
  }

  void TearDown() override {
    RouteMap::ClimatologyData = saved_climatology_;
    RouteMap::Positions = saved_positions_;
  }

  // A complete configuration: no GRIB, constant climatology wind, a 40 ft
  // boat, 1 hour steps, and no land, boundary or cyclone checks.
  static RouteMapConfiguration MakeConfiguration(const wxString& end) {
    RouteMapConfiguration c;
    c.StartType = RouteMapConfiguration::START_FROM_POSITION;
    c.Start = "Start";
    c.End = end;
    c.StartTime = wxDateTime(1, wxDateTime::Jan, 2026, 12, 0, 0);
    c.time = c.StartTime;
    c.UseCurrentTime = false;
    c.DeltaTime = c.UsedDeltaTime = 3600;
    c.Integrator = RouteMapConfiguration::NEWTON;
    c.MaxDivertedCourse = 180;
    c.MaxCourseAngle = 180;
    c.MaxSearchAngle = 180;
    c.MaxTrueWindKnots = 100;
    c.MaxApparentWindKnots = 100;
    c.MaxSwellMeters = 100;
    c.MaxLatitude = 90;
    c.MaxNoProgressHours = 48;
    c.TackingTime = c.JibingTime = c.SailPlanChangeTime = 0;
    c.WindVSCurrent = 0;
    c.SafetyMarginLand = 0;
    c.AvoidCycloneTracks = false;
    c.CycloneMonths = c.CycloneDays = 0;
    c.UseGrib = false;
    c.ClimatologyType = RouteMapConfiguration::AVERAGE;
    c.AllowDataDeficient = false;
    c.WindStrength = 1;
    c.UpwindEfficiency = c.DownwindEfficiency = 1;
    c.NightCumulativeEfficiency = 1;
    c.DetectLand = c.DetectBoundary = false;
    c.Currents = false;
    c.OptimizeTacking = false;
    c.InvertedRegions = c.Anchoring = false;
    c.UseMotor = false;
    c.MotorSpeedThreshold = c.MotorSpeed = 0;
    c.FromDegree = 0;
    c.ToDegree = 180;
    c.ByDegrees = 30;  // coarse, to keep the tests fast
    c.grib = nullptr;
    c.grib_is_data_deficient = false;
    c.polar_status = POLAR_SPEED_SUCCESS;
    c.land_crossing = c.boundary_crossing = false;

    Polar polar;
    wxString message;
    EXPECT_TRUE(polar.Open(
        wxString(TESTDATADIR) + "/polars/Hallberg-Rassy_40_test.pol", message))
        << message;
    c.boat.Polars.push_back(polar);
    c.boat.GenerateCrossOverChart();
    return c;
  }

  // Propagates until the route map finishes, or max_steps. Returns the number
  // of steps.
  static int Run(TestRouteMap& map, int max_steps = 2000) {
    int steps = 0;
    while (!map.Finished() && steps < max_steps) {
      map.Propagate();
      steps++;
    }
    return steps;
  }

  bool (*saved_climatology_)(int, const wxDateTime&, double, double, double&,
                             double&);
  std::list<RouteMapPosition> saved_positions_;
};

TEST_F(RouteMapTest, ReachesDownwindDestination) {
  TestRouteMap map;
  map.SetConfiguration(MakeConfiguration("Downwind"));
  map.Reset();

  Run(map);

  EXPECT_TRUE(map.Finished());
  EXPECT_TRUE(map.ReachedDestination());
  EXPECT_FALSE(map.NoProgress());
}

TEST_F(RouteMapTest, GivesUpWhenNoProgressForMaxNoProgressHours) {
  // An apparent wind limit of 10 knots in 12 knots of true wind rules out
  // anything closer than a broad reach, so the boat can only sail away from
  // the upwind destination. The route must give up MaxNoProgressHours after
  // its closest approach (the start, which is the first isochrone), not
  // expand indefinitely. (12 rather than the default 48 hours keeps the test
  // fast: the isochrones grow quickly.)
  RouteMapConfiguration c = MakeConfiguration("Upwind");
  c.MaxApparentWindKnots = 10;
  c.MaxNoProgressHours = 12;
  TestRouteMap map;
  map.SetConfiguration(c);
  map.Reset();

  const int steps = Run(map);

  ASSERT_TRUE(map.Finished()) << "still running after " << steps << " steps";
  EXPECT_FALSE(map.ReachedDestination());
  EXPECT_TRUE(map.NoProgress());
  // Stopped at, or just after, 12 hours from the first isochrone.
  const IsoChronList& isochrones = map.Isochrones();
  ASSERT_GE(isochrones.size(), 2u);
  const double hours =
      (isochrones.back()->time - isochrones.front()->time).GetSeconds()
          .ToDouble() / 3600;
  EXPECT_GE(hours, 12);
  EXPECT_LT(hours, 14);
  // The apparent wind limit is the main reason headings were rejected.
  EXPECT_EQ(map.GetRejectionSummary(1).BeforeLast(' '),
            "Exceeded maximum apparent wind");
}

TEST_F(RouteMapTest, RejectionSummaryEmptyBeforeRouting) {
  TestRouteMap map;
  map.SetConfiguration(MakeConfiguration("Upwind"));
  map.Reset();
  EXPECT_EQ(map.GetRejectionSummary(), "");
}

}  // namespace
