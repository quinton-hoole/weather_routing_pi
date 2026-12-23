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

#ifndef _WEATHER_ROUTING_CONFIGURATION_XML_H_
#define _WEATHER_ROUTING_CONFIGURATION_XML_H_

#include <wx/wx.h>

#include "RouteMap.h"

class TiXmlElement;

/**
 * Reads a routing configuration from a `<Configuration>` element of a
 * WeatherRoutingConfiguration.xml file.
 *
 * Attributes that are missing get the same defaults the plugin has always
 * used. If the `Boat` file does not exist as given, it is looked up by name
 * in @p boats_dir; if it is not found there either, boatFileName is left
 * empty. The boat itself is not loaded.
 *
 * This has no GUI dependencies, so it can be used by headless tools.
 */
void ReadRouteMapConfiguration(TiXmlElement* e,
                               RouteMapConfiguration& configuration,
                               const wxString& boats_dir);

/**
 * Creates a `<Configuration>` element for @p configuration, in the format
 * read by ReadRouteMapConfiguration(). The caller owns the element.
 */
TiXmlElement* WriteRouteMapConfiguration(
    const RouteMapConfiguration& configuration);

#endif
