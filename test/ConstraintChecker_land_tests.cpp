/***************************************************************************
 *   Copyright (C) 2026 by OpenCPN development team                        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 **************************************************************************/

#include <gtest/gtest.h>

#include <cmath>
#include <tuple>
#include <vector>

#include <wx/wx.h>

#include "ConstraintChecker.h"
#include "RouteMap.h"
#include "mock_gshhs.h"

namespace {

using Segment = std::tuple<double, double, double, double>;

// ---------------------------------------------------------------------------
// CheckLandConstraint
// ---------------------------------------------------------------------------

class ConstraintCheckerLandTest : public ::testing::Test {
protected:
  void SetUp() override {
    config.DetectLand = true;
    config.SafetyMarginLand = 1.0;  // nautical miles
    calls.clear();
  }

  void TearDown() override { g_mock_gshhs_crosses_land = nullptr; }

  // Install a hook that records every call and answers using `answer`.
  template <typename F>
  void InstallHook(F answer) {
    g_mock_gshhs_crosses_land = [this, answer](double lat1, double lon1,
                                               double lat2, double lon2) {
      calls.emplace_back(lat1, lon1, lat2, lon2);
      return answer(calls.size() - 1);
    };
  }

  RouteMapConfiguration config;
  std::vector<Segment> calls;
};

TEST_F(ConstraintCheckerLandTest, DetectLandDisabledSkipsCheck) {
  config.DetectLand = false;
  InstallHook([](size_t) { return true; });  // Everything is land.

  EXPECT_TRUE(
      ConstraintChecker::CheckLandConstraint(config, 10, 20, 10.1, 20.1, 45));
  EXPECT_TRUE(calls.empty());
}

TEST_F(ConstraintCheckerLandTest, DefaultMockTreatsEverythingAsLand) {
  // With no hook installed the mock returns true, so the check must fail.
  EXPECT_FALSE(
      ConstraintChecker::CheckLandConstraint(config, 10, 20, 10.1, 20.1, 45));
}

TEST_F(ConstraintCheckerLandTest, DirectCrossingFails) {
  InstallHook([](size_t i) { return i == 0; });

  EXPECT_FALSE(
      ConstraintChecker::CheckLandConstraint(config, 10, 20, 10.1, 20.1, 45));
  // Short-circuits after the direct segment.
  ASSERT_EQ(calls.size(), 1u);
  EXPECT_EQ(calls[0], Segment(10, 20, 10.1, 20.1));
}

TEST_F(ConstraintCheckerLandTest, AllClearPasses) {
  InstallHook([](size_t) { return false; });

  EXPECT_TRUE(
      ConstraintChecker::CheckLandConstraint(config, 10, 20, 10.1, 20.1, 45));
  // Direct segment plus four safety-margin segments.
  EXPECT_EQ(calls.size(), 5u);
}

// Each of the four safety-margin segments (calls 1..4) must cause a failure
// on its own, even when the direct segment is clear.
class ConstraintCheckerLandMarginTest
    : public ConstraintCheckerLandTest,
      public ::testing::WithParamInterface<size_t> {};

TEST_P(ConstraintCheckerLandMarginTest, OnlyMarginSegmentCrossingFails) {
  const size_t crossing = GetParam();
  InstallHook([crossing](size_t i) { return i == crossing; });

  EXPECT_FALSE(
      ConstraintChecker::CheckLandConstraint(config, 10, 20, 10.1, 20.1, 45));
  EXPECT_EQ(calls.size(), crossing + 1);
}

INSTANTIATE_TEST_SUITE_P(MarginSegments, ConstraintCheckerLandMarginTest,
                         ::testing::Values(1u, 2u, 3u, 4u));

TEST_F(ConstraintCheckerLandTest, MarginSegmentsAreOffsetFromTrack) {
  InstallHook([](size_t) { return false; });
  config.SafetyMarginLand = 5.0;

  // Due-north course: margin points should be offset east/west of the track.
  ASSERT_TRUE(
      ConstraintChecker::CheckLandConstraint(config, 10, 20, 11, 20, 0));
  ASSERT_EQ(calls.size(), 5u);

  // Calls 1 and 2 are the up (cog-90 = west) and down (cog+90 = east) rails.
  const auto& [upLat1, upLon1, upLat2, upLon2] = calls[1];
  const auto& [dnLat1, dnLon1, dnLat2, dnLon2] = calls[2];
  EXPECT_LT(upLon1, 20);
  EXPECT_LT(upLon2, 20);
  EXPECT_GT(dnLon1, 20);
  EXPECT_GT(dnLon2, 20);
  // 5 nm at lat ~10 is ~5/(60*cos(10deg)) ~= 0.0846 degrees of longitude.
  EXPECT_NEAR(20 - upLon1, 5.0 / (60.0 * cos(10 * M_PI / 180)), 1e-3);
  EXPECT_NEAR(dnLon1 - 20, 5.0 / (60.0 * cos(10 * M_PI / 180)), 1e-3);
}

TEST_F(ConstraintCheckerLandTest, LongitudeAbove360IsNormalisedForDirectCheck) {
  InstallHook([](size_t) { return false; });

  ASSERT_TRUE(
      ConstraintChecker::CheckLandConstraint(config, 10, 359.9, 10, 360.5, 90));
  ASSERT_FALSE(calls.empty());
  EXPECT_DOUBLE_EQ(std::get<1>(calls[0]), 359.9);
  EXPECT_NEAR(std::get<3>(calls[0]), 0.5, 1e-9);
}

TEST_F(ConstraintCheckerLandTest, LongitudeAt360IsNotNormalised) {
  // Documents the existing behaviour: only values strictly greater than 360
  // are wrapped.
  InstallHook([](size_t) { return false; });

  ASSERT_TRUE(
      ConstraintChecker::CheckLandConstraint(config, 10, 359, 10, 360, 90));
  EXPECT_DOUBLE_EQ(std::get<3>(calls[0]), 360);
}

// ---------------------------------------------------------------------------
// CheckCycloneTrackConstraint
// ---------------------------------------------------------------------------

struct CycloneCall {
  double lat1, lon1, lat2, lon2;
  int dayrange;
};

std::vector<CycloneCall> g_cyclone_calls;
int g_cyclone_result = 0;

int FakeCycloneCrossings(double lat1, double lon1, double lat2, double lon2,
                         const wxDateTime&, int dayrange) {
  g_cyclone_calls.push_back({lat1, lon1, lat2, lon2, dayrange});
  return g_cyclone_result;
}

class ConstraintCheckerCycloneTest : public ::testing::Test {
protected:
  void SetUp() override {
    saved = RouteMap::ClimatologyCycloneTrackCrossings;
    RouteMap::ClimatologyCycloneTrackCrossings = &FakeCycloneCrossings;
    g_cyclone_calls.clear();
    g_cyclone_result = 0;
    config.AvoidCycloneTracks = true;
    config.CycloneMonths = 2;
    config.CycloneDays = 5;
  }

  void TearDown() override {
    RouteMap::ClimatologyCycloneTrackCrossings = saved;
  }

  decltype(RouteMap::ClimatologyCycloneTrackCrossings) saved = nullptr;
  RouteMapConfiguration config;
};

TEST_F(ConstraintCheckerCycloneTest, DisabledSkipsCheck) {
  config.AvoidCycloneTracks = false;
  g_cyclone_result = 3;

  EXPECT_TRUE(
      ConstraintChecker::CheckCycloneTrackConstraint(config, 1, 2, 3, 4));
  EXPECT_TRUE(g_cyclone_calls.empty());
}

TEST_F(ConstraintCheckerCycloneTest, NullFunctionPointerPasses) {
  RouteMap::ClimatologyCycloneTrackCrossings = nullptr;

  EXPECT_TRUE(
      ConstraintChecker::CheckCycloneTrackConstraint(config, 1, 2, 3, 4));
}

TEST_F(ConstraintCheckerCycloneTest, NoCrossingsPasses) {
  g_cyclone_result = 0;

  EXPECT_TRUE(
      ConstraintChecker::CheckCycloneTrackConstraint(config, 1, 2, 3, 4));
  ASSERT_EQ(g_cyclone_calls.size(), 1u);
  EXPECT_DOUBLE_EQ(g_cyclone_calls[0].lat1, 1);
  EXPECT_DOUBLE_EQ(g_cyclone_calls[0].lon1, 2);
  EXPECT_DOUBLE_EQ(g_cyclone_calls[0].lat2, 3);
  EXPECT_DOUBLE_EQ(g_cyclone_calls[0].lon2, 4);
}

TEST_F(ConstraintCheckerCycloneTest, CrossingsFail) {
  g_cyclone_result = 1;

  EXPECT_FALSE(
      ConstraintChecker::CheckCycloneTrackConstraint(config, 1, 2, 3, 4));
}

TEST_F(ConstraintCheckerCycloneTest, DayRangeIsMonthsTimes30PlusDays) {
  ConstraintChecker::CheckCycloneTrackConstraint(config, 1, 2, 3, 4);

  ASSERT_EQ(g_cyclone_calls.size(), 1u);
  EXPECT_EQ(g_cyclone_calls[0].dayrange, 2 * 30 + 5);
}

// ---------------------------------------------------------------------------
// CheckSwellConstraint
// ---------------------------------------------------------------------------

TEST(ConstraintCheckerSwellTest, NoGribDataPasses) {
  RouteMapConfiguration config;
  config.grib = nullptr;
  config.RouteGUID = wxEmptyString;
  config.MaxSwellMeters = 0.0;  // Any real swell value would exceed this.

  double swell = 123.0;
  PropagationError error_code = PROPAGATION_NO_ERROR;

  EXPECT_TRUE(ConstraintChecker::CheckSwellConstraint(config, 10, 20, swell,
                                                      error_code));
  EXPECT_TRUE(std::isnan(swell));
  EXPECT_EQ(error_code, PROPAGATION_NO_ERROR);
}

// ---------------------------------------------------------------------------
// CheckMaxCAPEConstraint
// ---------------------------------------------------------------------------

TEST(ConstraintCheckerCAPETest, NoLimitSkipsTheLookup) {
  RouteMapConfiguration config;
  config.MaxCAPE = 0;  // No limit.

  double cape = 123.0;
  PropagationError error_code = PROPAGATION_NO_ERROR;
  EXPECT_TRUE(ConstraintChecker::CheckMaxCAPEConstraint(config, 10, 20, cape,
                                                        error_code));
  EXPECT_TRUE(std::isnan(cape));
  EXPECT_EQ(error_code, PROPAGATION_NO_ERROR);
}

TEST(ConstraintCheckerCAPETest, NoGribDataPasses) {
  RouteMapConfiguration config;
  config.grib = nullptr;
  config.RouteGUID = wxEmptyString;
  config.MaxCAPE = 1;  // Any real CAPE value above 1 J/kg would exceed this.

  double cape = 123.0;
  PropagationError error_code = PROPAGATION_NO_ERROR;
  EXPECT_TRUE(ConstraintChecker::CheckMaxCAPEConstraint(config, 10, 20, cape,
                                                        error_code));
  EXPECT_TRUE(std::isnan(cape));
  EXPECT_EQ(error_code, PROPAGATION_NO_ERROR);
}

// The exceeded-CAPE path is covered end to end by the e2e.cape-limit-exceeded
// scenario, which routes on a real ECMWF GRIB containing CAPE.

// The exceeded-swell path is not tested here: GetSwell() only returns a real
// value from a WR_GribRecordSet holding an Idx_HTSIGW GribRecord (or from a
// GRIB request over the plugin messaging API when RouteGUID is set), and
// neither can be faked cleanly without a real GRIB file or extra mocking of
// WeatherDataProvider.

}  // namespace
