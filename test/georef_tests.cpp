// Tests for the geodesic helpers in src/georef.cpp.

#include <cmath>

#include <gtest/gtest.h>

#include "georef.h"

namespace {

// Exactly on the equator, a course of exactly 90 or 270 degrees used to give
// NaN (0/0 in ll_gc_ll), e.g. when propagating from a start point at
// latitude 0. The result must be finite and match the result from a point a
// hair off the equator.
TEST(GeorefTest, LlGcLlDueEastWestOnEquatorIsFinite) {
  const double dist_nm = 6;
  for (double brg : {90.0, -90.0, 270.0}) {
    double lat, lon, ref_lat, ref_lon;
    ll_gc_ll(0, 0, brg, dist_nm, &lat, &lon);
    ll_gc_ll(1e-12, 0, brg, dist_nm, &ref_lat, &ref_lon);
    ASSERT_TRUE(std::isfinite(lat) && std::isfinite(lon)) << "brg " << brg;
    EXPECT_NEAR(lat, 0, 1e-9) << "brg " << brg;
    EXPECT_NEAR(lon, ref_lon, 1e-9) << "brg " << brg;
    // 6 nm along the equator is about 0.1 degrees of longitude.
    EXPECT_NEAR(std::fabs(lon), 0.0998, 1e-3) << "brg " << brg;
    EXPECT_GT(brg > 0 && brg < 180 ? lon : -lon, 0) << "brg " << brg;
  }
}

TEST(GeorefTest, LlGcLlNorthOnEquator) {
  double lat, lon;
  ll_gc_ll(0, 0, 0, 6, &lat, &lon);
  EXPECT_NEAR(lat, 0.1005, 1e-3);  // a degree of latitude is ~59.7 nm here
  EXPECT_NEAR(lon, 0, 1e-12);
}

}  // namespace
