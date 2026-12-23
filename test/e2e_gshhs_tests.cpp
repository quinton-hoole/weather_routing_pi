// Tests of the e2e runner's GSHHG land detection (test/e2e/gshhs.cpp) on a
// small synthetic coastline file in OpenCPN's poly-?-1.dat format.

#include <cstdint>
#include <cstdio>
#include <vector>

#include <gtest/gtest.h>
#include <wx/filename.h>
#include <wx/wx.h>

#include "e2e/gshhs.h"

namespace {

// Appends raw bytes of `v` (the format is the machine's native layout, which
// for OpenCPN's files is little endian).
template <typename T>
void Put(std::vector<unsigned char>& b, T v) {
  const unsigned char* p = reinterpret_cast<const unsigned char*>(&v);
  b.insert(b.end(), p, p + sizeof v);
}

// A file with 1 degree cells, all empty except two square islands
// 0.6 degrees across: one in the cell at 20N 10E, one at 20N 10W.
wxString WriteIslands(const wxString& dir) {
  std::vector<unsigned char> b;
  int header[12] = {1, 1, 1, 0, -90, 360, 90, 0, 0, 0, 0, 0};
  for (int h : header) Put<int32_t>(b, h);
  const size_t table = b.size();
  b.resize(table + 360 * 180 * sizeof(int32_t));

  auto set_entry = [&](int lon_cell, int lat, int32_t pos) {
    size_t index = lon_cell * 180 + (lat + 90);
    memcpy(&b[table + index * sizeof pos], &pos, sizeof pos);
  };
  // Empty cell record: five polygon levels with no contours.
  const int32_t empty = b.size();
  for (int level = 0; level < 5; level++) Put<int32_t>(b, 0);
  for (int x = 0; x < 360; x++)
    for (int y = -90; y < 90; y++) set_entry(x, y, empty);

  auto island = [&](int lon_cell, double lon0) {
    set_entry(lon_cell, 20, b.size());
    Put<int32_t>(b, 1);  // contours
    Put<int32_t>(b, 0);  // hole flag
    Put<int32_t>(b, 4);  // vertices
    const double corners[4][2] = {{lon0 + 0.2, 20.2},
                                  {lon0 + 0.8, 20.2},
                                  {lon0 + 0.8, 20.8},
                                  {lon0 + 0.2, 20.8}};
    for (const auto& c : corners) {
      Put<double>(b, c[0] * 1e6);
      Put<double>(b, c[1] * 1e6);
    }
    for (int level = 1; level < 5; level++) Put<int32_t>(b, 0);
  };
  island(10, 10.0);    // 10.2E .. 10.8E
  island(350, 350.0);  // 9.8W .. 9.2W, stored as 350.2 .. 350.8

  wxString path = wxFileName(dir, "poly-t-1.dat").GetFullPath();
  FILE* f = fopen(path.mb_str(), "wb");
  if (!f) return wxString();
  fwrite(b.data(), 1, b.size(), f);
  fclose(f);
  return path;
}

class E2EGshhsTest : public ::testing::Test {
protected:
  void SetUp() override {
    dir_ = wxFileName::CreateTempFileName("e2e_gshhs");
    wxRemoveFile(dir_);
    ASSERT_TRUE(wxFileName::Mkdir(dir_));
  }
  void TearDown() override {
    e2e_gshhs::Close();
    wxFileName::Rmdir(dir_, wxPATH_RMDIR_RECURSIVE);
  }
  wxString dir_;
};

TEST_F(E2EGshhsTest, MissingFileIsReported) {
  wxString error;
  EXPECT_FALSE(e2e_gshhs::Open(dir_ + "/poly-x-1.dat", error));
  EXPECT_TRUE(error.StartsWith("cannot open")) << error;
}

TEST_F(E2EGshhsTest, DetectsCoastlineCrossings) {
  wxString path = WriteIslands(dir_);
  ASSERT_FALSE(path.IsEmpty());
  wxString error;
  ASSERT_TRUE(e2e_gshhs::Open(path, error)) << error;

  // Across the eastern island, and into it. (Coordinates avoid multiples of
  // 1/16 degree; see GridAlignedSegmentsAreNotTested.)
  EXPECT_TRUE(e2e_gshhs::CrossesLand(20.51, 10.01, 20.53, 11.01));
  EXPECT_TRUE(e2e_gshhs::CrossesLand(20.01, 10.51, 20.51, 10.53));
  // Past it, in open water.
  EXPECT_FALSE(e2e_gshhs::CrossesLand(20.11, 10.01, 20.11, 11.01));
  EXPECT_FALSE(e2e_gshhs::CrossesLand(19.01, 10.51, 19.91, 10.51));
  // Western longitudes are given as negative degrees.
  EXPECT_TRUE(e2e_gshhs::CrossesLand(20.51, -10.01, 20.53, -9.01));
  EXPECT_FALSE(e2e_gshhs::CrossesLand(21.01, -10.01, 21.01, -9.01));
  // Across 0 degrees, where there is no land.
  EXPECT_FALSE(e2e_gshhs::CrossesLand(20.51, -0.51, 20.51, 0.51));
  // As in OpenCPN, only coastlines are tested: a segment wholly inside an
  // island crosses none.
  EXPECT_FALSE(e2e_gshhs::CrossesLand(20.41, 10.41, 20.61, 10.61));
}

// OpenCPN's crossing test visits the 1/16 degree sub cells in
// [floor(16 * min), ceil(16 * max)) of each coordinate, which is empty for a
// segment lying exactly on a sub cell boundary, so such a segment is never
// found to cross land. This port keeps that behaviour, so that routes match
// OpenCPN's.
TEST_F(E2EGshhsTest, GridAlignedSegmentsAreNotTested) {
  wxString path = WriteIslands(dir_);
  ASSERT_FALSE(path.IsEmpty());
  wxString error;
  ASSERT_TRUE(e2e_gshhs::Open(path, error)) << error;
  EXPECT_FALSE(e2e_gshhs::CrossesLand(20.5, 10.0, 20.5, 11.0));   // 20.5 N
  EXPECT_FALSE(e2e_gshhs::CrossesLand(20.0, 10.5, 21.0, 10.5));   // 10.5 E
  EXPECT_TRUE(e2e_gshhs::CrossesLand(20.51, 10.0, 20.51, 11.0));  // off grid
}

}  // namespace
