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

#ifndef WEATHER_ROUTING_E2E_CLIMATOLOGY_H
#define WEATHER_ROUTING_E2E_CLIMATOLOGY_H

#include <wx/wx.h>

// Headless climatology for the e2e runner: reads climatology_pi's monthly
// wind atlas (windMM[.gz], wind-extrasMM[.gz]) and surface current
// (currentMM[.gz]) files and answers the plugin's RouteMap::ClimatologyData
// and RouteMap::ClimatologyWindAtlasData queries the way climatology_pi does.
//
// The file readers and interpolation are ported from climatology_pi
// (https://github.com/rgleason/climatology_pi, commit dc8bd15,
// src/ClimatologyOverlayFactory.cpp and src/ClimatologyMath.cpp,
// Copyright (C) 2016-2018 Sean D'Epagnier, GPL v3 or later), keeping their
// arithmetic so routes match those computed in OpenCPN with the same data.
// Cyclone tracks are not read yet.
namespace e2e_climatology {

// Loads all twelve months of wind and current data from `dir`. Returns false
// and sets `error` if any wind or current month is missing or corrupt.
bool Load(const wxString& dir, wxString& error);

// Installs the query functions in RouteMap's climatology hooks.
void Install();

// Discards the loaded data.
void Free();

}  // namespace e2e_climatology

#endif
