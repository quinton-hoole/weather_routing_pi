/***************************************************************************
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

// Ported from OpenCPN's grib_pi (plugins/grib_pi/src/grib_ui_dlg.cpp,
// GRIBFile::GRIBFile and GRIBUICtrlBar::GetTimeLineRecordSet), keeping its
// logic so the e2e runner sees the same weather the plugin gets from
// grib_pi. Only this file and grib_pi/ include grib_pi's headers: they
// define the same class and macro names as the plugin's own copies.

#include "grib_timeline.h"

#include <set>

#include <wx/wx.h>

#include "grib_pi/grib_reader.h"
#include "grib_pi/grib_record_set.h"

using gribpi::GribReader;
using gribpi::GribRecord;
using gribpi::GribRecordSet;

namespace {

// Which slot of a GribRecordSet a record goes in, as in GRIBFile::GRIBFile.
// Sets polar_wind / polar_current when a record is a direction or speed.
int RecordSetIndex(const GribRecord* rec, bool& polar_wind, bool& polar_current,
                   bool& sig_wave, bool& sig_h) {
  using namespace gribpi;
  auto isobaric = [&](int i300, int i500, int i700, int i850) {
    switch (rec->GetLevelValue()) {
      case 300:
        return i300;
      case 500:
        return i500;
      case 700:
        return i700;
      case 850:
        return i850;
    }
    return -1;
  };
  bool iso = rec->GetLevelType() == LV_ISOBARIC;
  switch (rec->GetDataType()) {
    case GRB_WIND_DIR:
      polar_wind = true;
      // fall through
    case GRB_WIND_VX:
      return iso ? isobaric(Idx_WIND_VX300, Idx_WIND_VX500, Idx_WIND_VX700,
                            Idx_WIND_VX850)
                 : Idx_WIND_VX;
    case GRB_WIND_SPEED:
      polar_wind = true;
      // fall through
    case GRB_WIND_VY:
      return iso ? isobaric(Idx_WIND_VY300, Idx_WIND_VY500, Idx_WIND_VY700,
                            Idx_WIND_VY850)
                 : Idx_WIND_VY;
    case GRB_CUR_DIR:
      polar_current = true;
      // fall through
    case GRB_UOGRD:
      return Idx_SEACURRENT_VX;
    case GRB_CUR_SPEED:
      polar_current = true;
      // fall through
    case GRB_VOGRD:
      return Idx_SEACURRENT_VY;
    case GRB_WIND_GUST:
      return Idx_WIND_GUST;
    case GRB_PRESSURE:
      return Idx_PRESSURE;
    case GRB_HTSGW:
      sig_h = true;
      return Idx_HTSIGW;
    case GRB_PER:
      sig_wave = true;
      return Idx_WVPER;
    case GRB_DIR:
      sig_wave = true;
      return Idx_WVDIR;
    case GRB_WVHGT:
      return Idx_HTSIGW;  // Translation from NOAA WW3
    case GRB_WVPER:
      return Idx_WVPER;
    case GRB_WVDIR:
      return Idx_WVDIR;
    case GRB_PRECIP_RATE:
    case GRB_PRECIP_TOT:
      return Idx_PRECIP_TOT;
    case GRB_CLOUD_TOT:
      return Idx_CLOUD_TOT;
    case GRB_TEMP:
      return iso ? isobaric(Idx_AIR_TEMP300, Idx_AIR_TEMP500, Idx_AIR_TEMP700,
                            Idx_AIR_TEMP850)
                 : Idx_AIR_TEMP;
    case GRB_WTMP:
      return Idx_SEA_TEMP;
    case GRB_CAPE:
      return Idx_CAPE;
    case GRB_COMP_REFL:
      return Idx_COMP_REFL;
    case GRB_HUMID_REL:
      return iso ? isobaric(Idx_HUMID_RE300, Idx_HUMID_RE500, Idx_HUMID_RE700,
                            Idx_HUMID_RE850)
                 : -1;
    case GRB_GEOPOT_HGT:
      return iso ? isobaric(Idx_GEOP_HGT300, Idx_GEOP_HGT500, Idx_GEOP_HGT700,
                            Idx_GEOP_HGT850)
                 : -1;
  }
  return -1;
}

}  // namespace

GribTimeline::GribTimeline() = default;
GribTimeline::~GribTimeline() = default;

size_t GribTimeline::GribRecordSize() { return sizeof(GribRecord); }
size_t GribTimeline::GribRecordSetSize() { return sizeof(GribRecordSet); }

bool GribTimeline::Open(const std::vector<wxString>& files, wxString& error) {
  using namespace gribpi;
  m_reader = std::make_unique<GribReader>();
  for (const wxString& file : files) {
    if (!wxFileExists(file)) {
      error = file + ": no such file";
      return false;
    }
    // grib_pi's GRIBFile reads each file in turn into the same reader.
    m_reader->OpenFile(file);
    if (!m_reader->IsOk()) {
      error = file + ": can't be read";
      return false;
    }
  }

  // Fix up accumulation records, and copy the first cumulative and missing
  // wave records (grib_pi's defaults for both options are on).
  m_reader->ComputeAccumulationRecords(GRB_PRECIP_TOT, LV_GND_SURF, 0);
  m_reader->ComputeAccumulationRecords(GRB_PRECIP_RATE, LV_GND_SURF, 0);
  m_reader->ComputeAccumulationRecords(GRB_CLOUD_TOT, LV_ATMOS_ALL, 0);
  m_reader->CopyFirstCumulativeRecord();
  m_reader->CopyMissingWaveRecords();
  m_record_count = m_reader->GetTotalNumberOfGribRecords();

  // grib_pi numbers each file it opens; one timeline here opens one set.
  const unsigned int id = ++m_file_counter;
  m_sets.clear();
  for (time_t t : m_reader->GetListDates()) {
    m_sets.push_back(std::make_unique<GribRecordSet>(id));
    m_sets.back()->m_Reference_Time = t;
  }

  bool polar_wind = false, polar_current = false, sig_wave = false,
       sig_h = false;
  for (auto& entry : *m_reader->GetGribMap()) {
    for (GribRecord* rec : *entry.second) {
      time_t t = rec->GetRecordCurrentDate();
      for (auto& set : m_sets) {
        if (set->m_Reference_Time != t) continue;
        int idx =
            RecordSetIndex(rec, polar_wind, polar_current, sig_wave, sig_h);
        if (idx == -1) break;
        bool skip = false;
        if (GribRecord* old = set->m_GribRecordPtrArray[idx]) {
          if (idx == Idx_PRESSURE) {
            skip = old->GetLevelType() == LV_MSL;
          } else {
            // Prefer u/v over direction/speed, averages (time range 3),
            // and significant wave height/direction/period.
            if (polar_wind && (old->GetDataType() == GRB_WIND_VY ||
                               old->GetDataType() == GRB_WIND_VX))
              skip = true;
            if (polar_current && (old->GetDataType() == GRB_UOGRD ||
                                  old->GetDataType() == GRB_VOGRD))
              skip = true;
            if (!skip && old->GetTimeRange() == 3) skip = true;
            if (sig_h && old->GetDataType() == GRB_HTSGW) skip = true;
            if (sig_wave && (old->GetDataType() == GRB_DIR ||
                             old->GetDataType() == GRB_PER))
              skip = true;
          }
        }
        if (!skip) set->m_GribRecordPtrArray[idx] = rec;
        break;
      }
    }
  }

  // Convert direction/speed pairs to u/v in place.
  if (polar_wind || polar_current) {
    for (auto& set : m_sets) {
      GribRecord** r = set->m_GribRecordPtrArray;
      const int pairs[][2] = {{Idx_WIND_VX, Idx_WIND_VY},
                              {Idx_WIND_VX850, Idx_WIND_VY850},
                              {Idx_WIND_VX700, Idx_WIND_VY700},
                              {Idx_WIND_VX500, Idx_WIND_VY500},
                              {Idx_WIND_VX300, Idx_WIND_VY300}};
      if (polar_wind)
        for (auto& p : pairs)
          if (r[p[0]] && r[p[0]]->GetDataType() == GRB_WIND_DIR && r[p[1]] &&
              r[p[1]]->GetDataType() == GRB_WIND_SPEED)
            GribRecord::Polar2UV(r[p[0]], r[p[1]]);
      if (polar_current && r[Idx_SEACURRENT_VX] &&
          r[Idx_SEACURRENT_VX]->GetDataType() == GRB_CUR_DIR &&
          r[Idx_SEACURRENT_VY] &&
          r[Idx_SEACURRENT_VY]->GetDataType() == GRB_CUR_SPEED)
        GribRecord::Polar2UV(r[Idx_SEACURRENT_VX], r[Idx_SEACURRENT_VY]);
    }
  }

  if (m_sets.empty()) {
    error = "no GRIB records";
    return false;
  }
  return true;
}

time_t GribTimeline::FirstTime() const {
  return m_sets.empty() ? 0 : m_sets.front()->m_Reference_Time;
}

time_t GribTimeline::LastTime() const {
  return m_sets.empty() ? 0 : m_sets.back()->m_Reference_Time;
}

void GribTimeline::RecordSetDeleter::operator()(GribRecordSet* set) const {
  std::default_delete<GribRecordSet>()(set);
}

GribTimeline::RecordSetPtr GribTimeline::RecordSetAt(time_t t) const {
  using namespace gribpi;
  if (m_sets.empty()) return nullptr;
  const unsigned int id = m_sets.front()->m_ID;
  const wxDateTime time(t);
  const wxDateTime mintime(FirstTime());

  RecordSetPtr set(new GribRecordSet(id));
  for (int i = 0; i < Idx_COUNT; i++) {
    // Already filled by the 2D interpolation of its x component.
    if (set->m_GribRecordPtrArray[i]) continue;

    GribRecordSet *GRS1 = nullptr, *GRS2 = nullptr;
    GribRecord *GR1 = nullptr, *GR2 = nullptr;
    wxDateTime GR1time, GR2time;
    for (const auto& s : m_sets) {
      GribRecord* GR = s->m_GribRecordPtrArray[i];
      if (!GR) continue;
      wxDateTime curtime(s->m_Reference_Time);
      if (curtime <= time) GR1time = curtime, GRS1 = s.get(), GR1 = GR;
      if (curtime >= time) {
        GR2time = curtime, GRS2 = s.get(), GR2 = GR;
        break;
      }
    }
    if (!GR1 || !GR2) continue;

    double minute2 = (GR2time - mintime).GetMinutes();
    double minute1 = (GR1time - mintime).GetMinutes();
    double nminute = (time - mintime).GetMinutes();
    if (minute2 < minute1 || nminute < minute1 || nminute > minute2) continue;

    if (minute1 == minute2) {
      // A reference to the record itself, as grib_pi does.
      set->m_GribRecordPtrArray[i] = GR1;
      continue;
    }
    double interp_const = (nminute - minute1) / (minute2 - minute1);

    // Vectors use the 2D method.
    if (i < Idx_WIND_VY) {
      GribRecord* GR1y = GRS1->m_GribRecordPtrArray[i + Idx_WIND_VY];
      GribRecord* GR2y = GRS2->m_GribRecordPtrArray[i + Idx_WIND_VY];
      if (GR1y && GR2y) {
        GribRecord* Ry = nullptr;
        set->SetUnRefGribRecord(
            i, GribRecord::Interpolated2DRecord(Ry, *GR1, *GR1y, *GR2, *GR2y,
                                                interp_const));
        set->SetUnRefGribRecord(i + Idx_WIND_VY, Ry);
        continue;
      }
    } else if (i <= Idx_WIND_VY300)
      continue;
    else if (i == Idx_SEACURRENT_VX) {
      GribRecord* GR1y = GRS1->m_GribRecordPtrArray[Idx_SEACURRENT_VY];
      GribRecord* GR2y = GRS2->m_GribRecordPtrArray[Idx_SEACURRENT_VY];
      if (GR1y && GR2y) {
        GribRecord* Ry = nullptr;
        set->SetUnRefGribRecord(
            i, GribRecord::Interpolated2DRecord(Ry, *GR1, *GR1y, *GR2, *GR2y,
                                                interp_const));
        set->SetUnRefGribRecord(Idx_SEACURRENT_VY, Ry);
        continue;
      }
    } else if (i == Idx_SEACURRENT_VY)
      continue;

    set->SetUnRefGribRecord(i, GribRecord::InterpolatedRecord(
                                   *GR1, *GR2, interp_const, i == Idx_WVDIR));
  }
  set->m_Reference_Time = t;
  return set;
}
