/***************************************************************************
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
 *   (at your option) any later version.                                   *
 ***************************************************************************/

#ifndef _WEATHER_ROUTING_E2E_GRIB_TIMELINE_H_
#define _WEATHER_ROUTING_E2E_GRIB_TIMELINE_H_

#include <ctime>
#include <memory>
#include <vector>

#include <wx/string.h>

namespace gribpi {
class GribReader;
class GribRecordSet;
}  // namespace gribpi

/**
 * GRIB files read and served the way grib_pi serves them to the weather
 * routing plugin.
 *
 * Open() does what grib_pi's GRIBFile constructor does: reads the files with
 * grib_pi's own GribReader (vendored in grib_pi/), fixes up accumulation and
 * missing cumulative/wave records (grib_pi's defaults), and groups records by
 * forecast time, preferring u/v over direction/speed and converting the latter
 * to u/v. RecordSetAt() does what GRIBUICtrlBar::GetTimeLineRecordSet does in
 * reply to the plugin's GRIB_TIMELINE_RECORD_REQUEST: a record set
 * interpolated to the requested time, or none outside the files' time range.
 *
 * The record sets are grib_pi objects; the plugin uses them through its own
 * layout-compatible copies of GribRecordSet and GribRecord (see
 * RouteMap::SetNewGrib), and so does the e2e runner.
 */
class GribTimeline {
public:
  GribTimeline();
  GribTimeline(const GribTimeline&) = delete;
  GribTimeline& operator=(const GribTimeline&) = delete;
  GribTimeline(GribTimeline&&) = delete;
  GribTimeline& operator=(GribTimeline&&) = delete;
  ~GribTimeline();

  /** Reads @p files. Returns false and sets @p error on failure. */
  bool Open(const std::vector<wxString>& files, wxString& error);

  /**
   * The record set for @p time, interpolated as grib_pi does. Outside the
   * data's time range the set holds no records (null only if no file is
   * open).
   */
  // Deletes in grib_timeline.cpp, where grib_pi's GribRecordSet is complete.
  struct RecordSetDeleter {
    void operator()(gribpi::GribRecordSet* set) const;
  };
  using RecordSetPtr = std::unique_ptr<gribpi::GribRecordSet, RecordSetDeleter>;
  RecordSetPtr RecordSetAt(time_t time) const;

  time_t FirstTime() const;
  time_t LastTime() const;
  size_t RecordCount() const { return m_record_count; }

  /** sizeof grib_pi's GribRecord and GribRecordSet, for layout checks. */
  static size_t GribRecordSize();
  static size_t GribRecordSetSize();

private:
  std::unique_ptr<gribpi::GribReader> m_reader;
  std::vector<std::unique_ptr<gribpi::GribRecordSet>> m_sets;
  size_t m_record_count = 0;
  unsigned int m_file_counter = 0;
};

#endif
