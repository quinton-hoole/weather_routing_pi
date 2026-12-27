// Tests of the e2e runner's climatology reader (test/e2e/climatology.cpp)
// on small synthetic data files with known contents.

#include <cmath>
#include <vector>

#include <gtest/gtest.h>
#include <wx/ffile.h>
#include <wx/filename.h>
#include <wx/wx.h>

#include "RouteMap.h"
#include "e2e/climatology.h"

namespace {

const int kLats = 18, kLons = 36;  // 10 degree cells
const int kDirResolution = 50;     // direction byte 50 = probability 1.0

void Put16(std::vector<unsigned char>& b, int v) {
  b.push_back(v & 0xff);
  b.push_back((v >> 8) & 0xff);
}

void WriteFile(const wxString& path, const std::vector<unsigned char>& b) {
  wxFFile f(path, "wb");
  ASSERT_TRUE(f.IsOpened());
  ASSERT_EQ(f.Write(b.data(), b.size()), b.size());
}

// Every cell: calm `calm`%, no gales, wind always from sector `sector`
// (0 = N, 2 = E, ...) at `speed` knots.
std::vector<unsigned char> WindFile(int calm, int sector, int speed) {
  std::vector<unsigned char> b;
  for (int h : {0xfefe, kLats, kLons, 8, kDirResolution, 1, 1}) Put16(b, h);
  const int cells = kLats * kLons;
  b.insert(b.end(), cells, calm);
  for (int i = 0; i < 8; i++)
    b.insert(b.end(), cells, i == sector ? kDirResolution : 0);
  // Speeds are stored only for directions with a nonzero probability.
  b.insert(b.end(), cells, speed);
  return b;
}

// Every cell: current u, v in knots (multiplier 20).
std::vector<unsigned char> CurrentFile(double u, double v) {
  std::vector<unsigned char> b;
  for (int h : {kLats / 2, kLons, 20}) Put16(b, h);
  const int cells = kLats / 2 * kLons;
  b.insert(b.end(), cells, (unsigned char)(signed char)lround(u * 20));
  b.insert(b.end(), cells, (unsigned char)(signed char)lround(v * 20));
  return b;
}

class E2EClimatologyTest : public ::testing::Test {
protected:
  void SetUp() override {
    dir_ = wxFileName::CreateTempFileName("e2e_climatology");
    wxRemoveFile(dir_);
    ASSERT_TRUE(wxFileName::Mkdir(dir_));
  }
  void TearDown() override {
    e2e_climatology::Free();
    RouteMap::ClimatologyData = nullptr;
    RouteMap::ClimatologyWindAtlasData = nullptr;
    wxFileName::Rmdir(dir_, wxPATH_RMDIR_RECURSIVE);
  }
  wxString Path(const char* name, int month) {
    return wxFileName(dir_, wxString::Format("%s%02d", name, month + 1))
        .GetFullPath();
  }
  // September: east wind at 15 kn, 10% calm. All other months: north wind
  // at 5 kn, 30% calm. Current 0.5 kn setting east everywhere.
  void WriteAll() {
    for (int m = 0; m < 12; m++) {
      WriteFile(Path("wind", m),
                m == 8 ? WindFile(10, 2, 15) : WindFile(30, 0, 5));
      WriteFile(Path("current", m), CurrentFile(0.5, 0));
    }
  }
  const wxString& Dir() const { return dir_; }

private:
  wxString dir_;
};

TEST_F(E2EClimatologyTest, MissingDataIsReported) {
  wxString error;
  EXPECT_FALSE(e2e_climatology::Load(Dir(), error));
  EXPECT_EQ(error, "missing wind01");
}

TEST_F(E2EClimatologyTest, CorruptDataIsReported) {
  WriteAll();
  std::vector<unsigned char> truncated = WindFile(10, 2, 15);
  truncated.resize(truncated.size() / 2);
  WriteFile(Path("wind", 3), truncated);
  wxString error;
  EXPECT_FALSE(e2e_climatology::Load(Dir(), error));
  EXPECT_EQ(error, "corrupt wind04");
}

TEST_F(E2EClimatologyTest, AnswersRouteMapQueries) {
  WriteAll();
  wxString error;
  ASSERT_TRUE(e2e_climatology::Load(Dir(), error)) << error;
  e2e_climatology::Install();
  ASSERT_NE(RouteMap::ClimatologyWindAtlasData, nullptr);
  ASSERT_NE(RouteMap::ClimatologyData, nullptr);

  // Mid-September: the September data alone.
  wxDateTime mid_sep(15, wxDateTime::Sep, 2026, 12);
  int count = 8;
  double directions[8] = {}, speeds[8] = {}, storm = 0, calm = 0;
  ASSERT_TRUE(RouteMap::ClimatologyWindAtlasData(
      mid_sep, 21.3, -157.8, count, directions, speeds, storm, calm));
  for (int i = 0; i < 8; i++) {
    EXPECT_NEAR(directions[i], i == 2 ? 1.0 : 0.0, 0.02) << i;
    // As in climatology_pi, a sector with no wind this month takes its speed
    // from the neighbouring month (here August's north wind).
    EXPECT_NEAR(speeds[i], i == 2 ? 15.0 : i == 0 ? 5.0 : 0.0, 0.3) << i;
  }
  EXPECT_NEAR(calm, 0.10, 0.005);
  EXPECT_DOUBLE_EQ(storm, 0);

  double dir = 0, speed = 0;
  ASSERT_TRUE(RouteMap::ClimatologyData(0 /* WIND */, mid_sep, 21.3, -157.8,
                                        dir, speed));
  EXPECT_NEAR(speed, 15, 0.3);
  EXPECT_NEAR(dir, 90, 2);

  ASSERT_TRUE(RouteMap::ClimatologyData(1 /* CURRENT */, mid_sep, 21.3, -157.8,
                                        dir, speed));
  EXPECT_NEAR(speed, 0.5, 1e-6);
  EXPECT_NEAR(dir, 90, 1e-6);

  // At the end of September the data is interpolated half way to October.
  wxDateTime end_sep(30, wxDateTime::Sep, 2026, 23, 59, 59);
  ASSERT_TRUE(RouteMap::ClimatologyWindAtlasData(
      end_sep, -18.6, -173.9, count, directions, speeds, storm, calm));
  EXPECT_NEAR(directions[2], 0.5, 0.02);
  EXPECT_NEAR(directions[0], 0.5, 0.02);
  EXPECT_NEAR(speeds[2], 15, 0.3);  // only September has an east wind
  EXPECT_NEAR(speeds[0], 5, 0.3);   // only October has a north wind
  EXPECT_NEAR(calm, 0.20, 0.005);
}

TEST_F(E2EClimatologyTest, WindExtrasReplaceCalmAndGale) {
  WriteAll();
  std::vector<unsigned char> extras = {'W', 'E', 'X', '1'};
  Put16(extras, kLats);
  Put16(extras, kLons);
  extras.insert(extras.end(), kLats * kLons, 4);  // calm %
  extras.insert(extras.end(), kLats * kLons, 7);  // gale %
  WriteFile(Path("wind-extras", 8), extras);
  wxString error;
  ASSERT_TRUE(e2e_climatology::Load(Dir(), error)) << error;
  e2e_climatology::Install();

  int count = 8;
  double directions[8] = {}, speeds[8] = {}, storm = 0, calm = 0;
  ASSERT_TRUE(RouteMap::ClimatologyWindAtlasData(
      wxDateTime(15, wxDateTime::Sep, 2026, 12), 0, 0, count, directions,
      speeds, storm, calm));
  EXPECT_NEAR(calm, 0.04, 0.005);
  EXPECT_NEAR(storm, 0.07, 0.005);
}

}  // namespace
