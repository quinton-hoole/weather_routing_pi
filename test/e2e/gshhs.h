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

// Opens a poly-?-1.dat file. Returns false and sets `error` on failure.
bool Open(const wxString& path, wxString& error);

// True if the segment from (lat1, lon1) to (lat2, lon2) crosses a coastline.
bool CrossesLand(double lat1, double lon1, double lat2, double lon2);

void Close();

}  // namespace e2e_gshhs

#endif
