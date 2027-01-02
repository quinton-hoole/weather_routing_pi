/***************************************************************************
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#include <memory>

#include <gtest/gtest.h>
#include <wx/filename.h>

#include "tinyxml.h"

#include "ConfigurationXml.h"

namespace {

std::unique_ptr<TiXmlElement> Parse(const char* xml) {
  TiXmlDocument doc;
  doc.Parse(xml);
  EXPECT_FALSE(doc.Error()) << doc.ErrorDesc();
  return std::unique_ptr<TiXmlElement>(
      static_cast<TiXmlElement*>(doc.RootElement()->Clone()));
}

// Any existing file will do: the reader only checks that the boat file exists.
const wxString kTestData = wxString(TESTDATADIR) + wxFileName::GetPathSeparator() +
                           "polars" + wxFileName::GetPathSeparator();
const char* kExistingFile = "Hallberg-Rassy_40_test.pol";

}  // namespace

TEST(ConfigurationXmlTest, MissingAttributesGetPluginDefaults) {
  auto e = Parse(
      "<Configuration Start=\"A\" End=\"B\" StartDate=\"2026-10-21\" "
      "StartTime=\"06:30:00\" />");
  RouteMapConfiguration c;
  ReadRouteMapConfiguration(e.get(), c, "");

  EXPECT_EQ(c.Start, "A");
  EXPECT_EQ(c.End, "B");
  EXPECT_EQ(c.StartType, RouteMapConfiguration::START_FROM_POSITION);
  EXPECT_FALSE(c.UseCurrentTime);
  EXPECT_EQ(c.StartTime.FormatISOCombined(' '), "2026-10-21 06:30:00");
  EXPECT_EQ(c.DeltaTime, 0);
  EXPECT_EQ(c.boatFileName, "");
  EXPECT_EQ(c.MaxDivertedCourse, 90);
  EXPECT_EQ(c.MaxCourseAngle, 180);
  EXPECT_EQ(c.MaxSearchAngle, 120);
  EXPECT_EQ(c.MaxTrueWindKnots, 50);
  EXPECT_EQ(c.MaxApparentWindKnots, 50);
  EXPECT_EQ(c.MaxSwellMeters, 20);
  EXPECT_EQ(c.MaxCAPE, 0);  // No CAPE limit in older configurations.
  EXPECT_EQ(c.MaxLatitude, 90);
  EXPECT_EQ(c.MaxNoProgressHours, 48);
  EXPECT_TRUE(c.UseGrib);
  EXPECT_EQ(c.ClimatologyType, RouteMapConfiguration::CUMULATIVE_MAP);
  EXPECT_TRUE(c.DetectLand);
  EXPECT_TRUE(c.Currents);
  EXPECT_FALSE(c.DetectBoundary);
  EXPECT_EQ(c.ByDegrees, 5);
  EXPECT_FALSE(c.UseMotor);
  EXPECT_EQ(c.MotorSpeed, 5.0);
}

TEST(ConfigurationXmlTest, WriteThenReadRoundTrips) {
  RouteMapConfiguration in;
  in.Start = "Nuku'alofa, Tonga";
  in.End = "Vuda Marina, Fiji";
  in.StartTime = wxDateTime(21, wxDateTime::Oct, 2026, 6, 0, 0);
  in.DeltaTime = 3600;
  in.MaxDivertedCourse = 100;
  in.MaxCourseAngle = 150;
  in.MaxSearchAngle = 110;
  in.MaxTrueWindKnots = 35;
  in.MaxApparentWindKnots = 30;
  in.MaxSwellMeters = 4.5;
  in.MaxCAPE = 1500;
  in.MaxLatitude = 60;
  in.MaxNoProgressHours = 24;
  in.TackingTime = 10;
  in.UseGrib = true;
  in.ClimatologyType = RouteMapConfiguration::CUMULATIVE_MAP;
  in.AllowDataDeficient = true;
  in.WindStrength = 1.1;
  in.DetectLand = true;
  in.SafetyMarginLand = 2.5;
  in.Currents = false;
  in.FromDegree = 10;
  in.ToDegree = 170;
  in.ByDegrees = 2.5;
  in.UseMotor = true;
  in.MotorSpeedThreshold = 3.5;
  in.MotorSpeed = 6.5;

  std::unique_ptr<TiXmlElement> e(WriteRouteMapConfiguration(in));
  ASSERT_STREQ(e->Value(), "Configuration");

  RouteMapConfiguration out;
  ReadRouteMapConfiguration(e.get(), out, "");
  EXPECT_EQ(out.Start, in.Start);
  EXPECT_EQ(out.End, in.End);
  EXPECT_EQ(out.StartTime, in.StartTime);
  EXPECT_EQ(out.DeltaTime, in.DeltaTime);
  EXPECT_EQ(out.MaxDivertedCourse, in.MaxDivertedCourse);
  EXPECT_EQ(out.MaxCourseAngle, in.MaxCourseAngle);
  EXPECT_EQ(out.MaxSearchAngle, in.MaxSearchAngle);
  EXPECT_EQ(out.MaxTrueWindKnots, in.MaxTrueWindKnots);
  EXPECT_EQ(out.MaxApparentWindKnots, in.MaxApparentWindKnots);
  EXPECT_EQ(out.MaxSwellMeters, in.MaxSwellMeters);
  EXPECT_EQ(out.MaxCAPE, in.MaxCAPE);
  EXPECT_EQ(out.MaxLatitude, in.MaxLatitude);
  EXPECT_EQ(out.MaxNoProgressHours, in.MaxNoProgressHours);
  EXPECT_EQ(out.TackingTime, in.TackingTime);
  EXPECT_EQ(out.UseGrib, in.UseGrib);
  EXPECT_EQ(out.ClimatologyType, in.ClimatologyType);
  EXPECT_EQ(out.AllowDataDeficient, in.AllowDataDeficient);
  EXPECT_DOUBLE_EQ(out.WindStrength, in.WindStrength);
  EXPECT_EQ(out.DetectLand, in.DetectLand);
  EXPECT_DOUBLE_EQ(out.SafetyMarginLand, in.SafetyMarginLand);
  EXPECT_EQ(out.Currents, in.Currents);
  EXPECT_DOUBLE_EQ(out.FromDegree, in.FromDegree);
  EXPECT_DOUBLE_EQ(out.ToDegree, in.ToDegree);
  EXPECT_DOUBLE_EQ(out.ByDegrees, in.ByDegrees);
  EXPECT_EQ(out.UseMotor, in.UseMotor);
  EXPECT_DOUBLE_EQ(out.MotorSpeedThreshold, in.MotorSpeedThreshold);
  EXPECT_DOUBLE_EQ(out.MotorSpeed, in.MotorSpeed);
}

TEST(ConfigurationXmlTest, BoatFileIsLookedUpInBoatsDirWhenNotFound) {
  auto e = Parse(
      wxString::Format("<Configuration Boat=\"%s\" />", kExistingFile)
          .utf8_str());
  RouteMapConfiguration c;
  ReadRouteMapConfiguration(e.get(), c, kTestData);
  EXPECT_EQ(c.boatFileName, kTestData + kExistingFile);
}

TEST(ConfigurationXmlTest, ExistingBoatPathIsKept) {
  wxString path = kTestData + kExistingFile;
  auto e = Parse(
      wxString::Format("<Configuration Boat=\"%s\" />", path).utf8_str());
  RouteMapConfiguration c;
  ReadRouteMapConfiguration(e.get(), c, "/nonexistent/");
  EXPECT_EQ(c.boatFileName, path);
}

TEST(ConfigurationXmlTest, MissingBoatFileGivesEmptyName) {
  auto e = Parse("<Configuration Boat=\"NoSuchBoat.xml\" />");
  RouteMapConfiguration c;
  ReadRouteMapConfiguration(e.get(), c, kTestData);
  EXPECT_EQ(c.boatFileName, "");
}

// The settings the configuration dialog enters with integer spin controls
// (angles, latitude, wind and CAPE limits, times in seconds) are saved as
// integers;
// those it enters with fractional ones (swell, motor speeds, safety margin
// from land) keep their fractions.
TEST(ConfigurationXmlTest, IntegerSettingsAreSavedAsIntegers) {
  // A fraction (which the dialog can't enter) is not saved.
  RouteMapConfiguration in;
  in.DeltaTime = 1800.25;
  in.MaxDivertedCourse = 90.25;
  in.MaxCourseAngle = 170.25;
  in.MaxSearchAngle = 120.25;
  in.MaxTrueWindKnots = 35.25;
  in.MaxApparentWindKnots = 25.25;
  in.MaxCAPE = 1200.25;
  in.MaxLatitude = 55.25;
  in.MaxNoProgressHours = 36.25;
  in.TackingTime = 20.25;
  in.JibingTime = 10.25;
  in.SailPlanChangeTime = 30.25;
  in.WindVSCurrent = 1.25;

  std::unique_ptr<TiXmlElement> e(WriteRouteMapConfiguration(in));
  EXPECT_STREQ(e->Attribute("dt"), "1800");
  EXPECT_STREQ(e->Attribute("MaxDivertedCourse"), "90");
  EXPECT_STREQ(e->Attribute("MaxCourseAngle"), "170");
  EXPECT_STREQ(e->Attribute("MaxSearchAngle"), "120");
  EXPECT_STREQ(e->Attribute("MaxTrueWindKnots"), "35");
  EXPECT_STREQ(e->Attribute("MaxApparentWindKnots"), "25");
  EXPECT_STREQ(e->Attribute("MaxCAPE"), "1200");
  EXPECT_STREQ(e->Attribute("MaxLatitude"), "55");
  EXPECT_STREQ(e->Attribute("MaxNoProgressHours"), "36");
  EXPECT_STREQ(e->Attribute("TackingTime"), "20");
  EXPECT_STREQ(e->Attribute("JibingTime"), "10");
  EXPECT_STREQ(e->Attribute("SailPlanChangeTime"), "30");
  EXPECT_STREQ(e->Attribute("WindVSCurrent"), "1");
}

TEST(ConfigurationXmlTest, FractionalSettingsKeepTheirFractions) {
  RouteMapConfiguration in;
  in.MaxSwellMeters = 2.5;
  in.SafetyMarginLand = 0.3;
  in.MotorSpeedThreshold = 2.5;
  in.MotorSpeed = 6.5;

  std::unique_ptr<TiXmlElement> e(WriteRouteMapConfiguration(in));
  RouteMapConfiguration out;
  ReadRouteMapConfiguration(e.get(), out, "");
  EXPECT_DOUBLE_EQ(out.MaxSwellMeters, 2.5);
  EXPECT_DOUBLE_EQ(out.SafetyMarginLand, 0.3);
  EXPECT_DOUBLE_EQ(out.MotorSpeedThreshold, 2.5);
  EXPECT_DOUBLE_EQ(out.MotorSpeed, 6.5);
}

// A default-constructed configuration should have the same settings as one
// read from a <Configuration> element with no attributes, and none of its
// settings should be left uninitialised.
TEST(ConfigurationXmlTest, DefaultConstructedMatchesXmlDefaults) {
  RouteMapConfiguration def;
  RouteMapConfiguration xml;
  auto e = Parse("<Configuration />");
  ReadRouteMapConfiguration(e.get(), xml, "");

  EXPECT_EQ(def.StartType, xml.StartType);
  EXPECT_EQ(def.UseCurrentTime, xml.UseCurrentTime);
  EXPECT_EQ(def.DeltaTime, xml.DeltaTime);
  EXPECT_EQ(def.Integrator, xml.Integrator);
  EXPECT_EQ(def.MaxDivertedCourse, xml.MaxDivertedCourse);
  EXPECT_EQ(def.MaxCourseAngle, xml.MaxCourseAngle);
  EXPECT_EQ(def.MaxSearchAngle, xml.MaxSearchAngle);
  EXPECT_EQ(def.MaxTrueWindKnots, xml.MaxTrueWindKnots);
  EXPECT_EQ(def.MaxApparentWindKnots, xml.MaxApparentWindKnots);
  EXPECT_EQ(def.MaxSwellMeters, xml.MaxSwellMeters);
  EXPECT_EQ(def.MaxCAPE, xml.MaxCAPE);
  EXPECT_EQ(def.MaxLatitude, xml.MaxLatitude);
  EXPECT_EQ(def.MaxNoProgressHours, xml.MaxNoProgressHours);
  EXPECT_EQ(def.TackingTime, xml.TackingTime);
  EXPECT_EQ(def.JibingTime, xml.JibingTime);
  EXPECT_EQ(def.SailPlanChangeTime, xml.SailPlanChangeTime);
  EXPECT_EQ(def.WindVSCurrent, xml.WindVSCurrent);
  EXPECT_EQ(def.AvoidCycloneTracks, xml.AvoidCycloneTracks);
  EXPECT_EQ(def.CycloneMonths, xml.CycloneMonths);
  EXPECT_EQ(def.CycloneDays, xml.CycloneDays);
  EXPECT_EQ(def.UseGrib, xml.UseGrib);
  EXPECT_EQ(def.ClimatologyType, xml.ClimatologyType);
  EXPECT_EQ(def.AllowDataDeficient, xml.AllowDataDeficient);
  EXPECT_EQ(def.WindStrength, xml.WindStrength);
  EXPECT_EQ(def.UpwindEfficiency, xml.UpwindEfficiency);
  EXPECT_EQ(def.DownwindEfficiency, xml.DownwindEfficiency);
  EXPECT_EQ(def.NightCumulativeEfficiency, xml.NightCumulativeEfficiency);
  EXPECT_EQ(def.DetectLand, xml.DetectLand);
  EXPECT_EQ(def.SafetyMarginLand, xml.SafetyMarginLand);
  EXPECT_EQ(def.DetectBoundary, xml.DetectBoundary);
  EXPECT_EQ(def.Currents, xml.Currents);
  EXPECT_EQ(def.OptimizeTacking, xml.OptimizeTacking);
  EXPECT_EQ(def.InvertedRegions, xml.InvertedRegions);
  EXPECT_EQ(def.Anchoring, xml.Anchoring);
  EXPECT_EQ(def.FromDegree, xml.FromDegree);
  EXPECT_EQ(def.ToDegree, xml.ToDegree);
  EXPECT_EQ(def.ByDegrees, xml.ByDegrees);
  EXPECT_EQ(def.UseMotor, xml.UseMotor);
  EXPECT_EQ(def.MotorSpeedThreshold, xml.MotorSpeedThreshold);
  EXPECT_EQ(def.MotorSpeed, xml.MotorSpeed);

  // Runtime fields are zeroed rather than indeterminate.
  EXPECT_EQ(def.UsedDeltaTime, 0);
  EXPECT_EQ(def.StartLat, 0);
  EXPECT_EQ(def.StartLon, 0);
  EXPECT_EQ(def.EndLat, 0);
  EXPECT_EQ(def.EndLon, 0);
  EXPECT_FALSE(def.land_crossing);
  EXPECT_FALSE(def.boundary_crossing);
}
