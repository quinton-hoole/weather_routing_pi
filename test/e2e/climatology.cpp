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

// Ported from climatology_pi; see climatology.h. Function names follow the
// originals so the two can be compared side by side.

#include "climatology.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <vector>

#include <wx/filename.h>

#include "RouteMap.h"
#include "zuFile.h"

namespace e2e_climatology {
namespace {

enum class Coord { U, V, MAG, DIRECTION };
// ClimatologyOverlaySettings; RouteMap passes it as an int.
enum class Setting { WIND = 0, CURRENT = 1 };

double positive_degrees(double degrees) {
  while (degrees < 0) degrees += 360;
  while (degrees >= 360) degrees -= 360;
  return degrees;
}

// climatology::InterpolateMissing
double interp_value(double first, double second, double fraction) {
  if (!std::isfinite(first)) return second;
  if (!std::isfinite(second)) return first;
  return (1.0 - fraction) * first + fraction * second;
}

// climatology::InterpolateAngleRadians
double interp_angle(double first, double second, double fraction) {
  if (!std::isfinite(first)) return second;
  if (!std::isfinite(second)) return first;
  double delta = std::fmod(second - first, 2.0 * M_PI);
  if (delta > M_PI)
    delta -= 2.0 * M_PI;
  else if (delta < -M_PI)
    delta += 2.0 * M_PI;
  double value = first + fraction * delta;
  if (value > M_PI)
    value -= 2.0 * M_PI;
  else if (value < -M_PI)
    value += 2.0 * M_PI;
  return value;
}

struct WindData {
  struct WindPolar {
    wxUint8 gale = 0, calm = 0, directions[8] = {}, speeds[8] = {};
    double Value(Coord coord, int dir_cnt) const;
  };

  WindData(int lats, int lons, int dirs, float dir_res, float spd_mul)
      : latitudes(lats),
        longitudes(lons),
        dir_cnt(dirs),
        direction_resolution(dir_res),
        speed_multiplier(spd_mul),
        data(static_cast<size_t>(lats) * lons) {}

  double InterpWind(Coord coord, double lat, double lon) const;
  const WindPolar* GetPolar(double lat, double lon) const {
    if (!std::isfinite(lat) || !std::isfinite(lon) || lat < -90 || lat > 90)
      return nullptr;
    int lati = static_cast<int>(floor(latitudes * (lat + 90.0) / 180.0));
    if (lati == latitudes) lati = latitudes - 1;
    lon = positive_degrees(lon);
    int loni = static_cast<int>(floor(longitudes * lon / 360.0));
    const WindPolar* polar = &data[lati * longitudes + loni];
    if (polar->gale == 255) return nullptr;
    return polar;
  }

  int latitudes, longitudes, dir_cnt;
  float direction_resolution, speed_multiplier;
  std::vector<WindPolar> data;
};

struct CurrentData {
  CurrentData(int lats, int lons, int mul)
      : latitudes(lats), longitudes(lons), multiplier(mul) {
    size_t elems = static_cast<size_t>(latitudes) * longitudes;
    data[0].assign(elems, 0.0f);
    data[1].assign(elems, 0.0f);
  }

  double Value(Coord coord, int xi, int yi) const;
  double InterpCurrent(Coord coord, double lat, double lon) const;

  int latitudes, longitudes, multiplier;
  std::vector<float> data[2];
};

// The loaded data, one per month. Global state (deviation from C++ Core
// Guidelines I.2) because RouteMap's climatology hooks are plain function
// pointers with no context argument.
// NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables)
std::unique_ptr<WindData> g_wind[12];
std::unique_ptr<CurrentData> g_current[12];
// NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables)

double WindData::WindPolar::Value(Coord coord, int dir_cnt) const {
  if (gale == 255) return NAN;
  if (coord == Coord::DIRECTION)
    return atan2(Value(Coord::U, dir_cnt), Value(Coord::V, dir_cnt));

  int totald = 0, totals = 0;
  for (int i = 0; i < dir_cnt; i++) {
    totald += directions[i];
    double mul = 0;
    switch (coord) {
      case Coord::U:
        mul = sin(i * 2 * M_PI / dir_cnt);
        break;
      case Coord::V:
        mul = cos(i * 2 * M_PI / dir_cnt);
        break;
      case Coord::MAG:
        mul = 1;
        break;
      default:
        break;
    }
    // As in climatology_pi, the sum is accumulated in an int (truncating
    // each partial sum); kept so results match the plugin's.
    totals = static_cast<int>(totals + mul * speeds[i] * directions[i]);
  }
  return totald ? static_cast<double>(totals) / totald : NAN;
}

double WindData::InterpWind(Coord coord, double x, double y) const {
  if (!std::isfinite(x) || !std::isfinite(y) || x < -90.0 || x > 90.0)
    return NAN;
  double latoff = 90.0 / latitudes, lonoff = 180.0 / longitudes;

  double xi = latitudes * (.5 + (x - latoff) / 180.0);
  double yi = longitudes * positive_degrees(y - lonoff) / 360.0;

  int h = longitudes, d = dir_cnt;
  if (yi < 0) yi += h;
  if (xi < 0) xi = 0;
  if (xi > latitudes - 1) xi = latitudes - 1;
  int x0 = static_cast<int>(floor(xi)), x1 = x0 + 1;
  int y0 = static_cast<int>(floor(yi)), y1 = y0 + 1;
  int y1v = y1;
  if (x1 == latitudes) x1 = x0;
  if (y1v == h) y1v = 0;

  double v00 = data[x0 * h + y0].Value(coord, d),
         v01 = data[x0 * h + y1v].Value(coord, d);
  double v10 = data[x1 * h + y0].Value(coord, d),
         v11 = data[x1 * h + y1v].Value(coord, d);

  if (coord == Coord::DIRECTION) {
    double a0 = interp_angle(v00, v01, yi - y0);
    double a1 = interp_angle(v10, v11, yi - y0);
    return interp_angle(a0, a1, xi - x0) * 180 / M_PI;
  }

  double v0 = interp_value(v00, v01, yi - y0);
  double v1 = interp_value(v10, v11, yi - y0);
  return interp_value(v0, v1, xi - x0) / speed_multiplier;
}

double CurrentData::Value(Coord coord, int xi, int yi) const {
  if (xi < 0 || xi >= latitudes || yi < 0 || yi >= longitudes) return NAN;
  double u = data[0][xi * longitudes + yi], v = data[1][xi * longitudes + yi];
  switch (coord) {
    case Coord::U:
      return u;
    case Coord::V:
      return v;
    case Coord::MAG:
      return hypot(u, v);
    case Coord::DIRECTION:
      return u == 0 && v == 0 ? NAN : atan2(u, v);
  }
  return NAN;
}

double CurrentData::InterpCurrent(Coord coord, double x, double y) const {
  if (!std::isfinite(x) || !std::isfinite(y) || x < -80.0 || x > 80.0)
    return NAN;
  y = positive_degrees(y);
  if (coord == Coord::MAG || coord == Coord::DIRECTION) {
    const double u = InterpCurrent(Coord::U, x, y);
    const double v = InterpCurrent(Coord::V, x, y);
    if (std::isnan(u) || std::isnan(v)) return NAN;
    if (coord == Coord::MAG) return hypot(u, v);
    return (u == 0 && v == 0) ? NAN : atan2(u, v) * 180 / M_PI;
  }
  double xi = (latitudes - 1) * (.5 - x / 160.0);
  double yi = longitudes * y / 360.0;
  int h = longitudes;

  int x0 = static_cast<int>(floor(xi)), x1 = x0 + 1;
  int y0 = static_cast<int>(floor(yi)), y1 = y0 + 1;
  int y1v = y1;
  if (x1 == latitudes) x1 = x0;
  if (y1v == h) y1v = 0;

  double v00 = Value(coord, x0, y0), v01 = Value(coord, x0, y1v);
  double v10 = Value(coord, x1, y0), v11 = Value(coord, x1, y1v);

  double v0 = interp_value(v00, v01, yi - y0);
  double v1 = interp_value(v10, v11, yi - y0);
  return interp_value(v0, v1, xi - x0);
}

// ClimatologyOverlayFactory::GetDateInterpolation, with a date given, and
// climatology::MonthInterpolation.
void GetDateInterpolation(const wxDateTime& date, int& month, int& nmonth,
                          double& dpos) {
  month = date.GetMonth();
  const double day_fraction =
      (date.GetHour() * 3600.0 + date.GetMinute() * 60.0 + date.GetSecond()) /
      86400.0;
  const int daysinmonth =
      wxDateTime::GetNumberOfDays(date.GetMonth(), date.GetYear());
  const double position = std::max(
      0.0, std::min(1.0, (date.GetDay() - 0.5 + day_fraction) / daysinmonth));
  if (position > 0.5) {
    nmonth = (month + 1) % 12;
    dpos = 1.5 - position;
  } else {
    nmonth = (month + 11) % 12;
    dpos = 0.5 + position;
  }
}

double getValueMonth(Coord coord, int setting, double lat, double lon,
                     int month) {
  if (std::isnan(lat) || std::isnan(lon)) return NAN;
  switch (static_cast<Setting>(setting)) {
    case Setting::WIND:
      if (g_wind[month]) return g_wind[month]->InterpWind(coord, lat, lon);
      break;
    case Setting::CURRENT:
      if (g_current[month])
        return g_current[month]->InterpCurrent(coord, lat, lon);
      break;
  }
  return NAN;
}

double getValue(Coord coord, int setting, double lat, double lon,
                const wxDateTime& date) {
  int month = 0, nmonth = 0;
  double dpos = 0;
  GetDateInterpolation(date, month, nmonth, dpos);

  double v1 = getValueMonth(coord, setting, lat, lon, month);
  double v2 = getValueMonth(coord, setting, lat, lon, nmonth);

  if (coord == Coord::DIRECTION) {
    if (std::isnan(v1)) return v2;
    if (std::isnan(v2)) return v1;
    if (v1 - v2 > 180) v1 -= 360;
    if (v2 - v1 > 180) v2 -= 360;
    return positive_degrees(dpos * v1 + (1 - dpos) * v2);
  }
  return interp_value(v2, v1, dpos);
}

bool InterpolateWindAtlasTime(int month, int nmonth, double dpos, double lat,
                              double lon, double* directions, double* speeds,
                              double& gale, double& calm) {
  if (!g_wind[month] || !g_wind[nmonth]) return false;
  const WindData::WindPolar* polar1 =
      g_wind[month]->GetPolar(lat, positive_degrees(lon));
  const WindData::WindPolar* polar2 =
      g_wind[nmonth]->GetPolar(lat, positive_degrees(lon));
  if (!polar1 || !polar2) return false;

  gale = (dpos * polar1->gale + (1 - dpos) * polar2->gale) / 100.0;
  calm = (dpos * polar1->calm + (1 - dpos) * polar2->calm) / 100.0;

  int dir_cnt = g_wind[month]->dir_cnt;
  for (int i = 0; i < dir_cnt; i++) {
    double direction1 = static_cast<float>(polar1->directions[i]) /
                        g_wind[month]->direction_resolution;
    double direction2 = static_cast<float>(polar2->directions[i]) /
                        g_wind[nmonth]->direction_resolution;
    directions[i] = dpos * direction1 + (1 - dpos) * direction2;

    double speed1 = static_cast<double>(polar1->speeds[i]) /
                    g_wind[month]->speed_multiplier;
    double speed2 = static_cast<double>(polar2->speeds[i]) /
                    g_wind[nmonth]->speed_multiplier;
    if (direction1 != 0) {
      if (direction2 != 0)
        speeds[i] = dpos * speed1 + (1 - dpos) * speed2;
      else
        speeds[i] = speed1;
    } else if (direction2 != 0)
      speeds[i] = speed2;
    else
      speeds[i] = 0;
  }
  return true;
}

double interpquad(double v1, double v2, double v3, double v4, double d1,
                  double d2) {
  double w1 = d1 * v3 + (1 - d1) * v1;
  double w2 = d1 * v4 + (1 - d1) * v2;
  return d2 * w2 + (1 - d2) * w1;
}

bool InterpolateWindAtlas(const wxDateTime& date, double lat, double lon,
                          double* directions, double* speeds, double& gale,
                          double& calm) {
  int month = 0, nmonth = 0;
  double dpos = 0;
  GetDateInterpolation(date, month, nmonth, dpos);

  double idirections[4][8], ispeeds[4][8], igale[4], icalm[4];
  double lats[2] = {floor(lat), ceil(lat)}, lons[2] = {floor(lon), ceil(lon)};
  double latd = lat - lats[0], lond = lon - lons[0];
  bool havedata[4];

  for (int lati = 0; lati < 2; lati++)
    for (int loni = 0; loni < 2; loni++) {
      int i = 2 * lati + loni;
      havedata[i] = InterpolateWindAtlasTime(month, nmonth, dpos, lats[lati],
                                             lons[loni], idirections[i],
                                             ispeeds[i], igale[i], icalm[i]);
    }

  // Fill in missing corners from their neighbours.
  int searchdata[4][3] = {{1, 2, 3}, {0, 3, 2}, {3, 0, 1}, {2, 1, 0}};
  for (int i = 0; i < 4; i++)
    if (!havedata[i]) {
      bool found = false;
      for (int j = 0; j < 3 && !found; j++) {
        int k = searchdata[i][j];
        if (havedata[k]) {
          memcpy(idirections[i], idirections[k], sizeof *idirections);
          memcpy(ispeeds[i], ispeeds[k], sizeof *ispeeds);
          igale[i] = igale[k];
          icalm[i] = icalm[k];
          found = true;
        }
      }
      if (!found) return false;
    }

  int dir_cnt = g_wind[month]->dir_cnt;
  for (int i = 0; i < dir_cnt; i++) {
    directions[i] =
        interpquad(idirections[0][i], idirections[1][i], idirections[2][i],
                   idirections[3][i], latd, lond);
    speeds[i] = interpquad(ispeeds[0][i], ispeeds[1][i], ispeeds[2][i],
                           ispeeds[3][i], latd, lond);
  }
  gale = interpquad(igale[0], igale[1], igale[2], igale[3], latd, lond);
  calm = interpquad(icalm[0], icalm[1], icalm[2], icalm[3], latd, lond);
  return true;
}

// The functions RouteMap calls (climatology_pi.cpp).
bool ClimatologyData(int setting, const wxDateTime& date, double lat,
                     double lon, double& dir, double& speed) {
  speed = getValue(Coord::MAG, setting, lat, lon, date);
  if (std::isnan(speed)) return false;
  dir = getValue(Coord::DIRECTION, setting, lat, lon, date);
  if (std::isnan(dir)) return false;
  return true;
}

bool ClimatologyWindAtlasData(const wxDateTime& date, double lat, double lon,
                              int& count, double* directions, double* speeds,
                              double& storm, double& calm) {
  if (count != 8) return false;
  return InterpolateWindAtlas(date, lat, lon, directions, speeds, storm, calm);
}

// ---------------------------------------------------------------------------
// File readers.

// A whole (decompressed) data file in memory; climatology_pi reads the same
// bytes one at a time through zu_read(), which is slow.
class DataFile {
public:
  bool Open(const wxString& dir, const wxString& name) {
    for (const wxString& suffix : {wxString(".gz"), wxString()}) {
      wxString path = wxFileName(dir, name + suffix).GetFullPath();
      if (!wxFileExists(path)) continue;
      ZUFILE* f = zu_open(path.mb_str(), "rb", ZU_COMPRESS_AUTO);
      if (!f) continue;
      unsigned char chunk[1 << 16];
      int n = 0;
      while ((n = zu_read(f, chunk, sizeof chunk)) > 0)
        bytes_.insert(bytes_.end(), chunk, chunk + n);
      zu_close(f);
      return true;
    }
    return false;
  }
  bool Read(void* out, size_t len) {
    if (pos_ + len > bytes_.size()) return false;
    memcpy(out, &bytes_[pos_], len);
    pos_ += len;
    return true;
  }
  bool ReadLE16(wxUint16& value) {
    unsigned char b[2];
    if (!Read(b, sizeof b)) return false;
    value = static_cast<wxUint16>(b[0] | b[1] << 8);
    return true;
  }

private:
  std::vector<unsigned char> bytes_;
  size_t pos_ = 0;
};

// ClimatologyOverlayFactory::ReadWindData
bool ReadWindData(const wxString& dir, int month, wxString& error) {
  wxString name = wxString::Format("wind%02d", month + 1);
  DataFile f;
  if (!f.Open(dir, name)) {
    error = "missing " + name;
    return false;
  }
  wxUint16 header[7];
  bool ok = true;
  for (wxUint16& h : header) ok = ok && f.ReadLE16(h);
  ok = ok && header[0] == 0xfefe && header[1] != 0 && header[1] <= 180 * 16 &&
       header[2] != 0 && header[2] <= 360 * 16 && header[3] == 8 &&
       header[4] != 0 && header[5] != 0 && header[6] != 0;
  if (ok) {
    auto wind = std::make_unique<WindData>(
        header[1], header[2], header[3], header[4],
        static_cast<float>(header[5]) / static_cast<float>(header[6]));
    int dirs = wind->dir_cnt;
    for (int pass = 0; ok && pass < 2 * dirs + 1; pass++)
      for (int lati = 0; ok && lati < header[1]; lati++)
        for (int loni = 0; ok && loni < header[2]; loni++) {
          WindData::WindPolar& wp = wind->data[lati * wind->longitudes + loni];
          wxUint8 value = 0;
          if (pass == 0) {
            if (!f.Read(&value, 1)) {
              ok = false;
              break;
            }
            if (value > 200)
              wp.gale = 255;
            else if (value >= 100) {
              wp.gale = static_cast<wxUint8>(value - 100);
              wp.calm = 0;
            } else {
              wp.gale = 0;
              wp.calm = value;
            }
          } else if (wp.gale != 255) {
            if (pass < dirs + 1) {
              if (!f.Read(&value, 1)) {
                ok = false;
                break;
              }
              wp.directions[pass - 1] = value;
            } else {
              if (wp.directions[pass - dirs - 1] == 0)
                value = 0;
              else if (!f.Read(&value, 1)) {
                ok = false;
                break;
              }
              wp.speeds[pass - dirs - 1] = value;
            }
          }
        }
    if (ok) g_wind[month] = std::move(wind);
  }
  if (!ok) error = "corrupt " + name;
  return ok;
}

// ClimatologyOverlayFactory::ReadWindExtras: optional calm/gale
// probabilities that replace those in the atlas.
void ReadWindExtras(const wxString& dir, int month) {
  WindData* wind = g_wind[month].get();
  DataFile f;
  if (!wind || !f.Open(dir, wxString::Format("wind-extras%02d", month + 1)))
    return;
  unsigned char magic[4];
  wxUint16 latitudes = 0, longitudes = 0;
  bool ok = f.Read(magic, sizeof magic) &&
            memcmp(magic, "WEX1", sizeof magic) == 0 && f.ReadLE16(latitudes) &&
            f.ReadLE16(longitudes) && latitudes == wind->latitudes &&
            longitudes == wind->longitudes;
  const size_t cells = static_cast<size_t>(wind->latitudes) * wind->longitudes;
  std::vector<wxUint8> calm(cells), gale(cells);
  ok = ok && f.Read(&calm[0], cells) && f.Read(&gale[0], cells);
  if (!ok) return;

  for (size_t index = 0; index < cells; ++index) {
    const WindData::WindPolar& polar = wind->data[index];
    if (calm[index] == 255 || gale[index] == 255) {
      if (polar.gale != 255) return;
    } else if (calm[index] > 100 || gale[index] > 100 || polar.gale == 255)
      return;
  }
  for (size_t index = 0; index < cells; ++index)
    if (wind->data[index].gale != 255) {
      wind->data[index].calm = calm[index];
      wind->data[index].gale = gale[index];
    }
}

// ClimatologyOverlayFactory::ReadCurrentData
bool ReadCurrentData(const wxString& dir, int month, wxString& error) {
  wxString name = wxString::Format("current%02d", month + 1);
  DataFile f;
  if (!f.Open(dir, name)) {
    error = "missing " + name;
    return false;
  }
  wxUint16 header[3];
  bool ok = true;
  for (wxUint16& h : header) ok = ok && f.ReadLE16(h);
  ok = ok && header[0] != 0 && header[0] <= 4096 && header[1] != 0 &&
       header[1] <= 8192 && header[2] != 0;
  if (ok) {
    auto current =
        std::make_unique<CurrentData>(header[0], header[1], header[2]);
    for (int dim = 0; ok && dim < 2; dim++)
      for (int lati = 0; ok && lati < current->latitudes; lati++)
        for (int loni = 0; loni < current->longitudes; loni++) {
          int ind = current->longitudes * lati + loni;
          signed char v = 0;
          if (!f.Read(&v, 1)) {
            ok = false;
            break;
          }
          current->data[dim][ind] =
              v == -128 ? NAN
                        : static_cast<float>(v) /
                              static_cast<float>(current->multiplier);
        }
    if (ok) g_current[month] = std::move(current);
  }
  if (!ok) error = "corrupt " + name;
  return ok;
}

}  // namespace

bool Load(const wxString& dir, wxString& error) {
  Free();
  for (int month = 0; month < 12; month++) {
    if (!ReadWindData(dir, month, error)) return false;
    ReadWindExtras(dir, month);
    if (!ReadCurrentData(dir, month, error)) return false;
  }
  return true;
}

void Install() {
  RouteMap::ClimatologyData = ClimatologyData;
  RouteMap::ClimatologyWindAtlasData = ClimatologyWindAtlasData;
}

void Free() {
  for (int month = 0; month < 12; month++) {
    g_wind[month].reset();
    g_current[month].reset();
  }
}

}  // namespace e2e_climatology
