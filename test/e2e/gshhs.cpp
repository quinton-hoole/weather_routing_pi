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

// Ported from OpenCPN's gshhs.cpp; see gshhs.h. Names follow the original.

#include "gshhs.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <vector>

namespace e2e_gshhs {
namespace {

const int GSSH_SUBM = 16;         // each 1 degree cell is divided into 16x16
const double GSHHS_SCL = 1.0e-6;  // micro-degrees to degrees
const long kHeaderSize = static_cast<long>(12 * sizeof(int));  // file header

struct Point {
  double x, y;
};
struct Line {
  Point p1, p2;
};
typedef std::vector<Point> contour;
typedef std::vector<contour> contour_list;

}  // namespace

class GshhsPolyCell {
public:
  // `pasx` and `pasy` are the file's cell size; `fpoly` must outlive the
  // constructor (the cell reads all it needs from it there).
  GshhsPolyCell(FILE* fpoly, int x0, int y0, int pasx, int pasy)
      : fpoly_(fpoly), x0cell_(x0), y0cell_(y0) {
    ReadPolygonFile(pasx, pasy);
  }
  contour_list& getPoly1() { return poly1_; }

  // The cell's coastline segments in sub cell `hash`, remapped to reduce
  // intersection testing; null until computed.
  std::unique_ptr<std::vector<Line>>& HighResMap(int hash) {
    return high_res_map_.at(hash);
  }

private:
  void ReadPoly(contour_list& poly) {
    poly.clear();
    int32_t num_contours = 0;
    if (fread(&num_contours, sizeof num_contours, 1, fpoly_) != 1) return;
    for (int c = 0; c < num_contours; c++) {
      int32_t value = 0;
      if (fread(&value, sizeof value, 1, fpoly_) != 1 ||  // hole flag
          fread(&value, sizeof value, 1, fpoly_) != 1)
        return;
      contour tmp;
      for (int v = 0; v < value; v++) {
        double X = 0, Y = 0;
        if (fread(&X, sizeof X, 1, fpoly_) != 1 ||
            fread(&Y, sizeof Y, 1, fpoly_) != 1)
          return;
        tmp.push_back({X * GSHHS_SCL, Y * GSHHS_SCL});
      }
      poly.push_back(tmp);
    }
  }

  void ReadPolygonFile(int pasx, int pasy) {
    // Only the first level (land) is used for crossing tests; OpenCPN also
    // reads lakes, islands in lakes, etc. (poly2..poly5).
    int tab_data = (x0cell_ / pasx) * (180 / pasy) + (y0cell_ + 90) / pasy;
    fseek(fpoly_, kHeaderSize + static_cast<long>(tab_data * sizeof(int)),
          SEEK_SET);
    int pos_data = 0;
    if (fread(&pos_data, sizeof(int), 1, fpoly_) != 1) return;
    fseek(fpoly_, pos_data, SEEK_SET);
    ReadPoly(poly1_);
  }

  FILE* fpoly_;  // not owned
  int x0cell_, y0cell_;
  contour_list poly1_;
  std::array<std::unique_ptr<std::vector<Line>>, GSSH_SUBM * GSSH_SUBM>
      high_res_map_;
};

namespace {

inline bool my_intersects(const Line& line1, const Line& line2) {
  double x1 = line1.p1.x, y1 = line1.p1.y, x2 = line1.p2.x, y2 = line1.p2.y;
  double x3 = line2.p1.x, y3 = line2.p1.y, x4 = line2.p2.x, y4 = line2.p2.y;

  // Graphics Gems III's "Faster Line Segment Intersection".
  double ax = x2 - x1, ay = y2 - y1;
  double bx = x3 - x4, by = y3 - y4;
  double cx = x1 - x3, cy = y1 - y3;

  const double INTER_LIMIT = 1e-7;
  double denominator = ay * bx - ax * by;
  if (fabs(denominator) < 1e-10) {
    if (fabs((y1 * ax - ay * x1) * bx - (y3 * bx - by * x3) * ax) > INTER_LIMIT)
      return false;
    if (fabs((x1 * ay - ax * y1) * by - (x3 * by - bx * y3) * ay) > INTER_LIMIT)
      return false;
    if (wxMax(x1, x2) < wxMin(x3, x4) - INTER_LIMIT ||
        wxMax(x3, x4) < wxMin(x1, x2) - INTER_LIMIT)
      return false;
    if (wxMax(y1, y2) < wxMin(y3, y4) - INTER_LIMIT ||
        wxMax(y3, y4) < wxMin(y1, y2) - INTER_LIMIT)
      return false;
    return true;
  }

  const double reciprocal = 1 / denominator;
  const double na = (by * cx - bx * cy) * reciprocal;
  if (na < -INTER_LIMIT || na > 1 + INTER_LIMIT) return false;
  const double nb = (ax * cy - ay * cx) * reciprocal;
  if (nb < -INTER_LIMIT || nb > 1 + INTER_LIMIT) return false;
  return true;
}

}  // namespace

bool GshhsPolyReader::crossing1(double x1, double y1, double x2, double y2) {
  int clonmin = static_cast<int>(floor(GSSH_SUBM * wxMin(x1, x2)));
  int clonmax = static_cast<int>(ceil(GSSH_SUBM * wxMax(x1, x2)));

  if (clonmin < 0) {
    clonmin += GSSH_SUBM * 360;
    clonmax += GSSH_SUBM * 360;
  }
  if (clonmax - clonmin > GSSH_SUBM * 180) {  // don't go the long way round
    clonmin =
        static_cast<int>(floor(GSSH_SUBM * wxMax(x1, x2))) - GSSH_SUBM * 360;
    clonmax = static_cast<int>(ceil(GSSH_SUBM * wxMin(x1, x2)));
  }
  const int clatmin = static_cast<int>(floor(GSSH_SUBM * wxMin(y1, y2)));
  const int clatmax = static_cast<int>(ceil(GSSH_SUBM * wxMax(y1, y2)));

  for (int clon = clonmin; clon < clonmax; clon++) {
    int clonx = clon;
    while (clonx < 0) clonx += GSSH_SUBM * 360;
    while (clonx >= GSSH_SUBM * 360) clonx -= GSSH_SUBM * 360;

    if (clonx < GSSH_SUBM * 180) {
      if (x1 > 180) x1 -= 360;
      if (x2 > 180) x2 -= 360;
    } else {
      if (x1 < 180) x1 += 360;
      if (x2 < 180) x2 += 360;
    }
    Line rtrajectWorld{{x1, y1}, {x2, y2}};

    for (int clat = clatmin; clat < clatmax; clat++) {
      int cloni = clonx / GSSH_SUBM,
          clati = (GSSH_SUBM * 90 + clat) / GSSH_SUBM;
      if (cloni < 0 || cloni >= 360 || clati < 0 || clati >= 180) continue;
      std::unique_ptr<GshhsPolyCell>& cel = cells_.at(cloni * 180 + clati);
      if (!cel)
        cel = std::make_unique<GshhsPolyCell>(fpoly_.get(), cloni, clati - 90,
                                              header_.pasx, header_.pasy);

      int hash = GSSH_SUBM * (GSSH_SUBM * (90 - clati) + clat - cloni) + clonx;
      std::unique_ptr<std::vector<Line>>& high_res_map = cel->HighResMap(hash);
      if (!high_res_map) {
        contour_list& poly1 = cel->getPoly1();
        double minlat = static_cast<double>(clat) / GSSH_SUBM,
               maxlat = static_cast<double>(clat + 1) / GSSH_SUBM;
        double minlon = static_cast<double>(clonx) / GSSH_SUBM,
               maxlon = static_cast<double>(clonx + 1) / GSSH_SUBM;
        high_res_map = std::make_unique<std::vector<Line>>();
        for (contour& c : poly1) {
          if (c.empty()) continue;
          double lx = c[c.size() - 1].x, ly = c[c.size() - 1].y;
          // Segments that start and end outside the sub cell may still
          // pass through it.
          int lstatex = lx < minlon ? -1 : lx > maxlon ? 1 : 0;
          int lstatey = ly < minlat ? -1 : ly > maxlat ? 1 : 0;
          for (const Point& p : c) {
            double plon = p.x, plat = p.y;
            if (lx == plon && ly == plat) continue;  // zero length segment
            int statex = plon < minlon ? -1 : plon > maxlon ? 1 : 0;
            int statey = plat < minlat ? -1 : plat > maxlat ? 1 : 0;
            if ((!statex || lstatex != statex) &&
                (!statey || lstatey != statey))
              high_res_map->push_back({{lx, ly}, {plon, plat}});
            lx = plon, ly = plat;
            lstatex = statex, lstatey = statey;
          }
        }
      }
      for (const Line& l : *high_res_map)
        if (my_intersects(rtrajectWorld, l)) return true;
    }
  }
  return false;
}

// fpoly_ (a std::unique_ptr) owns the FILE; clang-tidy doesn't see that
// through the custom deleter, hence the two NOLINTs (R.1 is followed).
void GshhsPolyReader::FileCloser::operator()(FILE* f) const {
  fclose(f);  // NOLINT(cppcoreguidelines-owning-memory)
}

GshhsPolyReader::GshhsPolyReader() : cells_(360 * 180) {}
GshhsPolyReader::~GshhsPolyReader() = default;

bool GshhsPolyReader::Open(const wxString& path, wxString& error) {
  static_assert(sizeof(Header) == kHeaderSize, "Header is the file's layout");
  for (auto& cell : cells_) cell.reset();
  fpoly_.reset(fopen(path.mb_str(), "rb"));  // NOLINT(*-owning-memory)
  if (!fpoly_) {
    error = "cannot open " + path;
    return false;
  }
  if (fread(&header_, sizeof header_, 1, fpoly_.get()) != 1 ||
      header_.pasx <= 0 || header_.pasy <= 0) {
    error = "bad GSHHG polygon file " + path;
    fpoly_.reset();
    return false;
  }
  return true;
}

bool GshhsPolyReader::CrossesLand(double lat1, double lon1, double lat2,
                                  double lon2) {
  if (!fpoly_) return false;
  // gshhsCrossesLand()
  if (lon1 < 0) lon1 += 360;
  if (lon2 < 0) lon2 += 360;
  return crossing1(lon1, lat1, lon2, lat2);
}

}  // namespace e2e_gshhs
