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

#include <wx/filename.h>

#include "tinyxml.h"

#include "ConfigurationXml.h"
#include "Utilities.h"

void ReadRouteMapConfiguration(TiXmlElement* e,
                               RouteMapConfiguration& configuration,
                               const wxString& boats_dir) {
  configuration.RouteGUID = wxString::FromUTF8(e->Attribute("GUID"));
  configuration.StartType =
      (RouteMapConfiguration::StartDataType)AttributeInt(
          e, "StartType", RouteMapConfiguration::START_FROM_POSITION);
  configuration.Start = wxString::FromUTF8(e->Attribute("Start"));
  configuration.UseCurrentTime =
      AttributeBool(e, "UseCurrentTime", false);
  if (configuration.UseCurrentTime) {
    // The current time will be overridden when the route is computed.
    configuration.StartTime = wxDateTime::Now().ToUTC();
  } else {
    wxDateTime date;
    date.ParseISODate(wxString::FromUTF8(e->Attribute("StartDate")));
    wxDateTime time;
    time.ParseISOTime(wxString::FromUTF8(e->Attribute("StartTime")));
    if (date.IsValid()) {
      if (time.IsValid()) {
        date.SetHour(time.GetHour());
        date.SetMinute(time.GetMinute());
        date.SetSecond(time.GetSecond());
      }
      configuration.StartTime = date;
    } else {
      configuration.StartTime = wxDateTime::Now();
    }
  }

  configuration.End = wxString::FromUTF8(e->Attribute("End"));
  configuration.DeltaTime = AttributeDouble(e, "dt", 0);

  configuration.boatFileName = wxString::FromUTF8(e->Attribute("Boat"));
  if (!wxFileName::FileExists(configuration.boatFileName)) {
    configuration.boatFileName = boats_dir + configuration.boatFileName;
    if (!wxFileName::FileExists(configuration.boatFileName)) {
      configuration.boatFileName = wxEmptyString;
    }
  }

  configuration.Integrator =
      (RouteMapConfiguration::IntegratorType)AttributeInt(e, "Integrator",
                                                          0);

  configuration.MaxDivertedCourse =
      AttributeDouble(e, "MaxDivertedCourse", 90);
  configuration.MaxCourseAngle =
      AttributeDouble(e, "MaxCourseAngle", 180);
  configuration.MaxSearchAngle =
      AttributeDouble(e, "MaxSearchAngle", 120);
  configuration.MaxTrueWindKnots =
      AttributeDouble(e, "MaxTrueWindKnots", 50);
  configuration.MaxApparentWindKnots =
      AttributeDouble(e, "MaxApparentWindKnots", 50);

  configuration.MaxSwellMeters =
      AttributeDouble(e, "MaxSwellMeters", 20.);
  configuration.MaxCAPE = AttributeDouble(e, "MaxCAPE", 0);
  configuration.MaxLatitude = AttributeDouble(e, "MaxLatitude", 90);
  configuration.MaxNoProgressHours =
      AttributeDouble(e, "MaxNoProgressHours", 48);
  configuration.TackingTime = AttributeDouble(e, "TackingTime", 0);
  configuration.JibingTime = AttributeDouble(e, "JibingTime", 0);
  configuration.SailPlanChangeTime =
      AttributeDouble(e, "SailPlanChangeTime", 0);
  configuration.WindVSCurrent = AttributeDouble(e, "WindVSCurrent", 0);

  configuration.AvoidCycloneTracks =
      AttributeBool(e, "AvoidCycloneTracks", false);
  configuration.CycloneMonths = AttributeInt(e, "CycloneMonths", 2);
  configuration.CycloneDays = AttributeInt(e, "CycloneDays", 0);

  configuration.UseGrib = AttributeBool(e, "UseGrib", true);
  configuration.ClimatologyType =
      (RouteMapConfiguration::ClimatologyDataType)AttributeInt(
          e, "ClimatologyType", RouteMapConfiguration::CUMULATIVE_MAP);
  configuration.AllowDataDeficient =
      AttributeBool(e, "AllowDataDeficient", false);
  configuration.WindStrength = AttributeDouble(e, "WindStrength", 1);

  configuration.UpwindEfficiency =
      AttributeDouble(e, "UpwindEfficiency", 1.);
  configuration.DownwindEfficiency =
      AttributeDouble(e, "DownwindEfficiency", 1.);
  configuration.NightCumulativeEfficiency =
      AttributeDouble(e, "NightCumulativeEfficiency", 1.);

  configuration.DetectLand = AttributeBool(e, "DetectLand", true);
  configuration.SafetyMarginLand =
      AttributeDouble(e, "SafetyMarginLand", 0.);
  configuration.DetectBoundary =
      AttributeBool(e, "DetectBoundary", false);
  configuration.Currents = AttributeBool(e, "Currents", true);
  configuration.OptimizeTacking =
      AttributeBool(e, "OptimizeTacking", false);

  configuration.InvertedRegions =
      AttributeBool(e, "InvertedRegions", false);
  configuration.Anchoring = AttributeBool(e, "Anchoring", false);

  configuration.FromDegree = AttributeDouble(e, "FromDegree", 0);
  configuration.ToDegree = AttributeDouble(e, "ToDegree", 180);
  configuration.ByDegrees = AttributeDouble(e, "ByDegrees", 5.);

  // Motor configuration loading
  configuration.UseMotor = AttributeBool(e, "UseMotor", false);
  configuration.MotorSpeedThreshold =
      AttributeDouble(e, "MotorSpeedThreshold", 2.0);
  configuration.MotorSpeed = AttributeDouble(e, "MotorSpeed", 5.0);
}

TiXmlElement* WriteRouteMapConfiguration(
    const RouteMapConfiguration& configuration) {
  TiXmlElement* c = new TiXmlElement("Configuration");

  if (!configuration.RouteGUID.IsEmpty())
    c->SetAttribute("GUID", configuration.RouteGUID.mb_str());

  c->SetAttribute("StartType", configuration.StartType);
  c->SetAttribute("Start", configuration.Start.mb_str());
  c->SetAttribute("UseCurrentTime", configuration.UseCurrentTime);
  if (!configuration.UseCurrentTime) {
    c->SetAttribute("StartDate",
                    configuration.StartTime.FormatISODate().mb_str());
    c->SetAttribute("StartTime",
                    configuration.StartTime.FormatISOTime().mb_str());
  }
  c->SetAttribute("End", configuration.End.mb_str());
  c->SetAttribute("dt", configuration.DeltaTime);

  c->SetAttribute("Boat", configuration.boatFileName.ToUTF8());

  c->SetAttribute("Integrator", configuration.Integrator);

  c->SetAttribute("MaxDivertedCourse", configuration.MaxDivertedCourse);
  c->SetAttribute("MaxCourseAngle", configuration.MaxCourseAngle);
  c->SetAttribute("MaxSearchAngle", configuration.MaxSearchAngle);
  c->SetAttribute("MaxTrueWindKnots", configuration.MaxTrueWindKnots);
  c->SetAttribute("MaxApparentWindKnots", configuration.MaxApparentWindKnots);

  c->SetDoubleAttribute("MaxSwellMeters", configuration.MaxSwellMeters);
  c->SetAttribute("MaxCAPE", configuration.MaxCAPE);
  c->SetAttribute("MaxLatitude", configuration.MaxLatitude);
  c->SetAttribute("MaxNoProgressHours", configuration.MaxNoProgressHours);
  c->SetAttribute("TackingTime", configuration.TackingTime);
  c->SetAttribute("JibingTime", configuration.JibingTime);
  c->SetAttribute("SailPlanChangeTime", configuration.SailPlanChangeTime);
  c->SetAttribute("WindVSCurrent", configuration.WindVSCurrent);

  c->SetAttribute("AvoidCycloneTracks", configuration.AvoidCycloneTracks);
  c->SetAttribute("CycloneMonths", configuration.CycloneMonths);
  c->SetAttribute("CycloneDays", configuration.CycloneDays);

  c->SetAttribute("UseGrib", configuration.UseGrib);
  c->SetAttribute("ClimatologyType", configuration.ClimatologyType);
  c->SetAttribute("AllowDataDeficient", configuration.AllowDataDeficient);
  c->SetDoubleAttribute("WindStrength", configuration.WindStrength);

  c->SetDoubleAttribute("UpwindEfficiency", configuration.UpwindEfficiency);
  c->SetDoubleAttribute("DownwindEfficiency",
                        configuration.DownwindEfficiency);
  c->SetDoubleAttribute("NightCumulativeEfficiency",
                        configuration.NightCumulativeEfficiency);

  c->SetAttribute("DetectLand", configuration.DetectLand);
  c->SetDoubleAttribute("SafetyMarginLand", configuration.SafetyMarginLand);
  c->SetAttribute("DetectBoundary", configuration.DetectBoundary);
  c->SetAttribute("Currents", configuration.Currents);
  c->SetAttribute("OptimizeTacking", configuration.OptimizeTacking);

  c->SetAttribute("InvertedRegions", configuration.InvertedRegions);
  c->SetAttribute("Anchoring", configuration.Anchoring);

  c->SetDoubleAttribute("FromDegree", configuration.FromDegree);
  c->SetDoubleAttribute("ToDegree", configuration.ToDegree);
  c->SetDoubleAttribute("ByDegrees", configuration.ByDegrees);

  // Motor configuration saving
  c->SetAttribute("UseMotor", configuration.UseMotor);
  c->SetDoubleAttribute("MotorSpeedThreshold",
                        configuration.MotorSpeedThreshold);
  c->SetDoubleAttribute("MotorSpeed", configuration.MotorSpeed);

  return c;
}
