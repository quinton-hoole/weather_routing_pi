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

#ifndef WEATHER_ROUTING_E2E_GSHHS_H
#define WEATHER_ROUTING_E2E_GSHHS_H

#include <cstdio>
#include <memory>
#include <vector>

#include <wx/wx.h>

// Headless land detection for the e2e runner: answers
// PlugIn_GSHHS_CrossesLand() from an OpenCPN GSHHG coastline file
// (poly-<c|l|i|h|f>-1.dat), as OpenCPN does.
//
// Ported from OpenCPN's gui/src/gshhs.cpp (GshhsPolyReader::crossing1,
// GshhsPolyCell::ReadPolygonFile/ReadPoly and gshhsCrossesLand), OpenCPN
// commit 0d3e5d905, Copyright (C) 2008 Jacques Zaninetti, 2012 Jesper
// Weissglass, 2012 David S. Register, GPL v2 or later. OpenCPN uses the best
// quality file installed; the runner uses the one it is given.
namespace e2e_gshhs {

class GshhsPolyCell;

// Reads the coastline cells of one poly-?-1.dat file on demand, as OpenCPN's
// GshhsPolyReader does.
class GshhsPolyReader {
public:
  GshhsPolyReader();
  GshhsPolyReader(const GshhsPolyReader&) = delete;
  GshhsPolyReader& operator=(const GshhsPolyReader&) = delete;
  GshhsPolyReader(GshhsPolyReader&&) = delete;
  GshhsPolyReader& operator=(GshhsPolyReader&&) = delete;
  ~GshhsPolyReader();

  // Opens a poly-?-1.dat file. Returns false and sets `error` on failure.
  bool Open(const wxString& path, wxString& error);

  // True if the segment from (lat1, lon1) to (lat2, lon2) crosses a
  // coastline. False if no file is open.
  bool CrossesLand(double lat1, double lon1, double lat2, double lon2);

private:
  struct FileCloser {
    void operator()(FILE* f) const;
  };
  struct Header {
    int version = 0;
    int pasx = 0;  // cell size, degrees
    int pasy = 0;
    int xmin = 0, ymin = 0, xmax = 0, ymax = 0;
    int p1 = 0, p2 = 0, p3 = 0, p4 = 0, p5 = 0;
  };

  bool crossing1(double x1, double y1, double x2, double y2);

  std::unique_ptr<FILE, FileCloser> fpoly_;
  Header header_;
  // 1 degree cells, read when first needed: [longitude * 180 + latitude + 90].
  std::vector<std::unique_ptr<GshhsPolyCell>> cells_;
};

}  // namespace e2e_gshhs

#endif
