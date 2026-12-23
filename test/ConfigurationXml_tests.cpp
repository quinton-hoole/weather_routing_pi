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
  in.UseCurrentTime = false;  // Not initialised by the constructor.
  in.StartTime = wxDateTime(21, wxDateTime::Oct, 2026, 6, 0, 0);
  in.DeltaTime = 3600;
  in.MaxDivertedCourse = 100;
  in.MaxCourseAngle = 150;
  in.MaxSearchAngle = 110;
  in.MaxTrueWindKnots = 35;
  in.MaxApparentWindKnots = 30;
  in.MaxSwellMeters = 4.5;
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

// TinyXML's SetAttribute() only has int overloads, so writing a double field
// with it silently dropped the fractional part.
TEST(ConfigurationXmlTest, FractionalValuesAreNotTruncatedOnWrite) {
  RouteMapConfiguration in;
  in.UseCurrentTime = false;
  in.StartTime = wxDateTime(21, wxDateTime::Oct, 2026, 6, 0, 0);
  in.DeltaTime = 1800.5;
  in.MaxDivertedCourse = 90.5;
  in.MaxCourseAngle = 170.5;
  in.MaxSearchAngle = 120.5;
  in.MaxTrueWindKnots = 35.5;
  in.MaxApparentWindKnots = 25.5;
  in.MaxLatitude = 55.5;
  in.MaxNoProgressHours = 36.5;
  in.TackingTime = 2.5;
  in.JibingTime = 1.5;
  in.SailPlanChangeTime = 3.5;
  in.WindVSCurrent = 0.5;

  std::unique_ptr<TiXmlElement> e(WriteRouteMapConfiguration(in));
  RouteMapConfiguration out;
  ReadRouteMapConfiguration(e.get(), out, "");
  EXPECT_DOUBLE_EQ(out.DeltaTime, 1800.5);
  EXPECT_DOUBLE_EQ(out.MaxDivertedCourse, 90.5);
  EXPECT_DOUBLE_EQ(out.MaxCourseAngle, 170.5);
  EXPECT_DOUBLE_EQ(out.MaxSearchAngle, 120.5);
  EXPECT_DOUBLE_EQ(out.MaxTrueWindKnots, 35.5);
  EXPECT_DOUBLE_EQ(out.MaxApparentWindKnots, 25.5);
  EXPECT_DOUBLE_EQ(out.MaxLatitude, 55.5);
  EXPECT_DOUBLE_EQ(out.MaxNoProgressHours, 36.5);
  EXPECT_DOUBLE_EQ(out.TackingTime, 2.5);
  EXPECT_DOUBLE_EQ(out.JibingTime, 1.5);
  EXPECT_DOUBLE_EQ(out.SailPlanChangeTime, 3.5);
  EXPECT_DOUBLE_EQ(out.WindVSCurrent, 0.5);
}
