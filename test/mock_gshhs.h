/***************************************************************************
 *   Copyright (C) 2026 by OpenCPN development team                        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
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
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 **************************************************************************/

#ifndef _WEATHER_ROUTING_MOCK_GSHHS_H_
#define _WEATHER_ROUTING_MOCK_GSHHS_H_

#include <functional>

/**
 * Optional override for the mocked PlugIn_GSHHS_CrossesLand().
 * When empty (the default), the mock returns true for every segment.
 */
extern std::function<bool(double lat1, double lon1, double lat2, double lon2)>
    g_mock_gshhs_crosses_land;

#endif
