/***************************************************************************
 *   Copyright (C) 2026 by OpenCPN development team                        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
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
 *   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301,  USA.         *
 **************************************************************************/

/*
 * Unit tests for the ConstraintChecker checks that depend only on the
 * configuration and their arguments (no GRIB data, no GSHHS land data):
 *   CheckMaxLatitudeConstraint, CheckMaxCourseAngleConstraint,
 *   CheckMaxDivertedCourse, CheckMaxTrueWindConstraint,
 *   CheckMaxApparentWindConstraint, CheckWindVsCurrentConstraint.
 *
 * Expected values were worked out by hand from src/ConstraintChecker.cpp.
 * Where current behaviour looks questionable, the test pins the current
 * behaviour and says so in a "NOTE:" comment, rather than asserting what the
 * behaviour arguably should be.
 */

#include <gtest/gtest.h>

#include <wx/wx.h>

#include "ConstraintChecker.h"
#include "Polar.h"
#include "RouteMap.h"

namespace {

// Sentinel used to detect whether a check wrote to error_code.
constexpr PropagationError kUntouched = PROPAGATION_ANGLE_ERROR;

class ConstraintCheckerTest : public ::testing::Test {
protected:
  void SetUp() override {
    // The default constructor leaves most numeric fields uninitialised, so set
    // every field these checks read. Defaults disable/relax each constraint;
    // individual tests tighten the one under test.
    config.StartLat = 0;
    config.StartLon = 0;
    config.EndLat = 10;
    config.EndLon = 0;
    config.StartEndBearing = 0;  // due north
    config.MaxLatitude = 90;
    config.MaxCourseAngle = 180;     // disabled
    config.MaxDivertedCourse = 180;  // disabled
    config.MaxTrueWindKnots = 100;
    config.MaxApparentWindKnots = 100;
    config.WindVSCurrent = 0;  // disabled
    error_code = kUntouched;
  }

  RouteMapConfiguration config;
  PropagationError error_code;
};

// ---------------------------------------------------------------------------
// CheckMaxLatitudeConstraint
// ---------------------------------------------------------------------------

TEST_F(ConstraintCheckerTest, MaxLatitude_WithinLimitPasses) {
  config.MaxLatitude = 70;
  EXPECT_TRUE(ConstraintChecker::CheckMaxLatitudeConstraint(config, 45.0,
                                                            error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, MaxLatitude_ExactlyAtLimitPasses) {
  config.MaxLatitude = 70;
  EXPECT_TRUE(ConstraintChecker::CheckMaxLatitudeConstraint(config, 70.0,
                                                            error_code));
  EXPECT_TRUE(ConstraintChecker::CheckMaxLatitudeConstraint(config, -70.0,
                                                            error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, MaxLatitude_NorthOfLimitFails) {
  config.MaxLatitude = 70;
  EXPECT_FALSE(ConstraintChecker::CheckMaxLatitudeConstraint(config, 70.001,
                                                             error_code));
  EXPECT_EQ(error_code, PROPAGATION_EXCEEDED_MAX_LATITUDE);
}

TEST_F(ConstraintCheckerTest, MaxLatitude_SouthOfLimitFails) {
  // The limit applies symmetrically to the southern hemisphere.
  config.MaxLatitude = 70;
  EXPECT_FALSE(ConstraintChecker::CheckMaxLatitudeConstraint(config, -71.0,
                                                             error_code));
  EXPECT_EQ(error_code, PROPAGATION_EXCEEDED_MAX_LATITUDE);
}

TEST_F(ConstraintCheckerTest, MaxLatitude_NegativeWithinLimitPasses) {
  config.MaxLatitude = 70;
  EXPECT_TRUE(ConstraintChecker::CheckMaxLatitudeConstraint(config, -45.0,
                                                            error_code));
  EXPECT_EQ(error_code, kUntouched);
}

// ---------------------------------------------------------------------------
// CheckMaxCourseAngleConstraint
// Bearing from start is atan2(dlon * cos(dlat) / 2, dlat - StartLat).
// ---------------------------------------------------------------------------

TEST_F(ConstraintCheckerTest, MaxCourseAngle_DisabledAt180AlwaysPasses) {
  config.MaxCourseAngle = 180;
  // Due south, directly away from the northerly start->end bearing.
  EXPECT_TRUE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, -5.0, 0.0));
}

TEST_F(ConstraintCheckerTest, MaxCourseAngle_DisabledAbove180AlwaysPasses) {
  config.MaxCourseAngle = 200;
  EXPECT_TRUE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, -5.0, 0.0));
}

TEST_F(ConstraintCheckerTest, MaxCourseAngle_OnCoursePasses) {
  config.MaxCourseAngle = 10;
  EXPECT_TRUE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, 1.0, 0.0));
}

TEST_F(ConstraintCheckerTest, MaxCourseAngle_PerpendicularCourse) {
  // (0,1) from (0,0): bearing 90 degrees off the northerly start->end bearing.
  config.MaxCourseAngle = 45;
  EXPECT_FALSE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, 0.0, 1.0));
  config.MaxCourseAngle = 89.9;
  EXPECT_FALSE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, 0.0, 1.0));
  config.MaxCourseAngle = 90.1;
  EXPECT_TRUE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, 0.0, 1.0));
}

TEST_F(ConstraintCheckerTest, MaxCourseAngle_ReverseCourseFails) {
  config.MaxCourseAngle = 179;
  EXPECT_FALSE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, -1.0, 0.0));
}

TEST_F(ConstraintCheckerTest, MaxCourseAngle_LatitudeCorrection) {
  // The longitude difference is scaled by cos(lat). Near the equator (1,1)
  // has a bearing of atan2(cos(1 deg), 1) = 44.996 degrees from (0,0).
  config.MaxCourseAngle = 45;
  EXPECT_TRUE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, 1.0, 1.0));
  config.MaxCourseAngle = 44.9;
  EXPECT_FALSE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, 1.0, 1.0));

  // At 60N a degree of longitude is about half a degree of latitude, so
  // (61,2) from (60,0) is roughly north-east: atan2(2 cos(61), 1) = 44.12.
  config.StartLat = 60;
  config.MaxCourseAngle = 44.2;
  EXPECT_TRUE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, 61.0, 2.0));
  config.MaxCourseAngle = 44;
  EXPECT_FALSE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, 61.0, 2.0));
}

TEST_F(ConstraintCheckerTest, MaxCourseAngle_WrapsAround180) {
  // Start->end bearing 170, candidate bearing about -170.0002: the raw
  // difference is about 340 but heading_resolve() wraps it to about -20.
  config.StartEndBearing = 170;
  config.MaxCourseAngle = 25;
  EXPECT_TRUE(ConstraintChecker::CheckMaxCourseAngleConstraint(
      config, -1.0, -0.17635));
  config.MaxCourseAngle = 15;
  EXPECT_FALSE(ConstraintChecker::CheckMaxCourseAngleConstraint(
      config, -1.0, -0.17635));
}

TEST_F(ConstraintCheckerTest, MaxCourseAngle_SouthernHemisphere) {
  // Start in the southern hemisphere heading south (bearing 180).
  config.StartLat = -30;
  config.StartLon = 150;
  config.StartEndBearing = 180;
  config.MaxCourseAngle = 10;
  EXPECT_TRUE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, -31.0, 150.0));
  // Due east of start is 90 degrees off course.
  EXPECT_FALSE(
      ConstraintChecker::CheckMaxCourseAngleConstraint(config, -30.0, 151.0));
}

// ---------------------------------------------------------------------------
// CheckMaxDivertedCourse
// Start (0,0), End (10,0) from the fixture.
// ---------------------------------------------------------------------------

TEST_F(ConstraintCheckerTest, MaxDivertedCourse_DisabledAt180AlwaysPasses) {
  config.MaxDivertedCourse = 180;
  EXPECT_TRUE(ConstraintChecker::CheckMaxDivertedCourse(config, 5.0, 5.0));
}

TEST_F(ConstraintCheckerTest, MaxDivertedCourse_OnDirectLinePasses) {
  config.MaxDivertedCourse = 1;
  EXPECT_TRUE(ConstraintChecker::CheckMaxDivertedCourse(config, 5.0, 0.0));
}

TEST_F(ConstraintCheckerTest, MaxDivertedCourse_OffLine) {
  // For (5,5): bearing end->pos = 135.11, bearing pos->start = -135.11
  // (both with the cos(5 deg) longitude scale), resolved difference = 89.78,
  // i.e. the ~90 degree turn at the corner of this right-angled triangle.
  // term = (2/16)^4 + 1 = 1.00024, so the check passes when
  // MaxDivertedCourse * 1.00024 >= 89.78, i.e. MaxDivertedCourse >= 89.76.
  config.MaxDivertedCourse = 45;
  EXPECT_FALSE(ConstraintChecker::CheckMaxDivertedCourse(config, 5.0, 5.0));
  config.MaxDivertedCourse = 89.7;
  EXPECT_FALSE(ConstraintChecker::CheckMaxDivertedCourse(config, 5.0, 5.0));
  config.MaxDivertedCourse = 89.8;
  EXPECT_TRUE(ConstraintChecker::CheckMaxDivertedCourse(config, 5.0, 5.0));
}

TEST_F(ConstraintCheckerTest, MaxDivertedCourse_OnDiagonalLinePasses) {
  // A point on a diagonal start-end line is not a diversion: both bearings
  // use the same latitude correction, so they are identical. (Before that
  // fix only one bearing was corrected, giving an 18.5 degree "diversion"
  // here.)
  config.EndLat = 10;
  config.EndLon = 10;
  config.MaxDivertedCourse = 1;
  EXPECT_TRUE(ConstraintChecker::CheckMaxDivertedCourse(config, 5.0, 5.0));
}

TEST_F(ConstraintCheckerTest, MaxDivertedCourse_RelaxedNearDestination) {
  // Close to the end, dist -> 0 so term = ((dist1+dist)/dist/16)^4 + 1 grows
  // enormous and a ~90 degree diversion is allowed.
  config.MaxDivertedCourse = 10;
  EXPECT_TRUE(ConstraintChecker::CheckMaxDivertedCourse(config, 10.0, 0.001));
}

TEST_F(ConstraintCheckerTest, MaxDivertedCourse_AtDestinationPasses) {
  // NOTE: at exactly the end point dist == 0, so term divides by zero and
  // becomes +inf; the check passes. Pinned as current behaviour.
  config.MaxDivertedCourse = 10;
  EXPECT_TRUE(ConstraintChecker::CheckMaxDivertedCourse(config, 10.0, 0.0));
}

TEST_F(ConstraintCheckerTest, MaxDivertedCourse_MirrorSymmetric) {
  // A diversion to the west should be judged the same as one to the east.
  config.MaxDivertedCourse = 45;
  EXPECT_FALSE(ConstraintChecker::CheckMaxDivertedCourse(config, 5.0, -5.0));
  config.MaxDivertedCourse = 89.7;
  EXPECT_FALSE(ConstraintChecker::CheckMaxDivertedCourse(config, 5.0, -5.0));
  config.MaxDivertedCourse = 89.8;
  EXPECT_TRUE(ConstraintChecker::CheckMaxDivertedCourse(config, 5.0, -5.0));
}

// ---------------------------------------------------------------------------
// CheckMaxTrueWindConstraint
// ---------------------------------------------------------------------------

TEST_F(ConstraintCheckerTest, MaxTrueWind_BelowLimitPasses) {
  config.MaxTrueWindKnots = 30;
  EXPECT_TRUE(
      ConstraintChecker::CheckMaxTrueWindConstraint(config, 20.0, error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, MaxTrueWind_ExactlyAtLimitPasses) {
  config.MaxTrueWindKnots = 30;
  EXPECT_TRUE(
      ConstraintChecker::CheckMaxTrueWindConstraint(config, 30.0, error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, MaxTrueWind_AboveLimitFails) {
  config.MaxTrueWindKnots = 30;
  EXPECT_FALSE(
      ConstraintChecker::CheckMaxTrueWindConstraint(config, 30.01, error_code));
  EXPECT_EQ(error_code, PROPAGATION_EXCEEDED_MAX_WIND);
}

// ---------------------------------------------------------------------------
// CheckMaxApparentWindConstraint
// ---------------------------------------------------------------------------

TEST_F(ConstraintCheckerTest, MaxApparentWind_UpwindExceedsFails) {
  // stw 6, tws 20, twa 0 -> aws = 26 > 25.
  config.MaxApparentWindKnots = 25;
  EXPECT_FALSE(ConstraintChecker::CheckMaxApparentWindConstraint(
      config, 6.0, 0.0, 20.0, error_code));
  // NOTE: on failure this check does not set error_code (unlike the other
  // wind checks), and PROPAGATION_EXCEEDED_APPARENT_WIND is never used.
  // Pinned as current behaviour; looks like a latent bug.
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, MaxApparentWind_DownwindPasses) {
  // Same speeds downwind: stw + tws = 26 > 25, but aws = 14.
  config.MaxApparentWindKnots = 25;
  EXPECT_TRUE(ConstraintChecker::CheckMaxApparentWindConstraint(
      config, 6.0, 180.0, 20.0, error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, MaxApparentWind_ShortCircuitWhenSumWithinLimit) {
  // stw + tws = 25, not > 25, so it passes without computing aws.
  config.MaxApparentWindKnots = 25;
  EXPECT_TRUE(ConstraintChecker::CheckMaxApparentWindConstraint(
      config, 5.0, 0.0, 20.0, error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, MaxApparentWind_ExactlyAtLimitPasses) {
  // Beam reach: aws = sqrt(5^2 + 20^2) ~ 20.6. A limit set to exactly that
  // value passes, and anything slightly lower fails.
  const double aws = Polar::VelocityApparentWind(5.0, 90.0, 20.0);
  config.MaxApparentWindKnots = aws;
  EXPECT_TRUE(ConstraintChecker::CheckMaxApparentWindConstraint(
      config, 5.0, 90.0, 20.0, error_code));
  config.MaxApparentWindKnots = aws - 0.01;
  EXPECT_FALSE(ConstraintChecker::CheckMaxApparentWindConstraint(
      config, 5.0, 90.0, 20.0, error_code));
}

TEST_F(ConstraintCheckerTest, MaxApparentWind_NegativeTwaSymmetric) {
  config.MaxApparentWindKnots = 21;
  EXPECT_TRUE(ConstraintChecker::CheckMaxApparentWindConstraint(
      config, 5.0, -90.0, 20.0, error_code));
  config.MaxApparentWindKnots = 20;
  EXPECT_FALSE(ConstraintChecker::CheckMaxApparentWindConstraint(
      config, 5.0, -90.0, 20.0, error_code));
}

// ---------------------------------------------------------------------------
// CheckWindVsCurrentConstraint
// Fails when W . C + WindVSCurrent < 0, where W is the wind vector (from twd)
// and C is the current vector rotated by 180 degrees.
// ---------------------------------------------------------------------------

TEST_F(ConstraintCheckerTest, WindVsCurrent_DisabledAlwaysPasses) {
  config.WindVSCurrent = 0;
  // Strong wind directly against strong current.
  EXPECT_TRUE(ConstraintChecker::CheckWindVsCurrentConstraint(
      config, 40.0, 0.0, 5.0, 0.0, error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, WindVsCurrent_WindAgainstCurrentFails) {
  // Wind from 0, current towards 0: W . C = 20 * 2 * cos(pi) = -40.
  config.WindVSCurrent = 30;
  EXPECT_FALSE(ConstraintChecker::CheckWindVsCurrentConstraint(
      config, 20.0, 0.0, 2.0, 0.0, error_code));
  EXPECT_EQ(error_code, PROPAGATION_EXCEEDED_WIND_VS_CURRENT);
}

TEST_F(ConstraintCheckerTest, WindVsCurrent_WithinTolerancePasses) {
  config.WindVSCurrent = 50;  // -40 + 50 >= 0
  EXPECT_TRUE(ConstraintChecker::CheckWindVsCurrentConstraint(
      config, 20.0, 0.0, 2.0, 0.0, error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, WindVsCurrent_ExactlyAtThresholdPasses) {
  // -40 + 40 == 0, which is not < 0.
  config.WindVSCurrent = 40;
  EXPECT_TRUE(ConstraintChecker::CheckWindVsCurrentConstraint(
      config, 20.0, 0.0, 2.0, 0.0, error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, WindVsCurrent_WindWithCurrentPasses) {
  // Wind from 0, current towards 180: W . C = +40.
  config.WindVSCurrent = 1;
  EXPECT_TRUE(ConstraintChecker::CheckWindVsCurrentConstraint(
      config, 20.0, 0.0, 2.0, 180.0, error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, WindVsCurrent_CrossCurrentPasses) {
  // Perpendicular wind and current: W . C ~ 0.
  config.WindVSCurrent = 1;
  EXPECT_TRUE(ConstraintChecker::CheckWindVsCurrentConstraint(
      config, 20.0, 0.0, 2.0, 90.0, error_code));
  EXPECT_EQ(error_code, kUntouched);
}

TEST_F(ConstraintCheckerTest, WindVsCurrent_NegativeSettingFailsWithNoCurrent) {
  // NOTE: WindVSCurrent is both the enable flag (non-zero) and an additive
  // tolerance. A negative value is treated as enabled and makes the check
  // fail even with no current at all. Pinned as current behaviour.
  config.WindVSCurrent = -1;
  EXPECT_FALSE(ConstraintChecker::CheckWindVsCurrentConstraint(
      config, 20.0, 0.0, 0.0, 0.0, error_code));
  EXPECT_EQ(error_code, PROPAGATION_EXCEEDED_WIND_VS_CURRENT);
}

}  // namespace
