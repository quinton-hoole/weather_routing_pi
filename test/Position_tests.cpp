#include "Position_tests.h"

TEST_F(PositionTest, ConstructorBasic) {
    // Check that the position is initialized correctly
    EXPECT_DOUBLE_EQ(m_position.lat, m_latitude);
    EXPECT_DOUBLE_EQ(m_position.lon, m_longitude);
    EXPECT_DOUBLE_EQ(m_position.parent_heading, m_pheading);
    EXPECT_DOUBLE_EQ(m_position.parent_bearing, m_pbearing);
    EXPECT_EQ(m_position.polar, m_polar_idx);
    EXPECT_EQ(m_position.tacks, m_tack_count);
    EXPECT_EQ(m_position.jibes, m_jibe_count);
    EXPECT_EQ(m_position.sail_plan_changes, m_sail_plan_change_count);
    EXPECT_EQ(m_position.data_mask, m_data_mask);
    EXPECT_EQ(m_position.grib_is_data_deficient, m_data_deficient);
}

TEST_F(PositionTest, toJsonBasic) {
    // Check that the toJson method works correctly
    Json::Value json;
    m_position.toJson(json);
    EXPECT_DOUBLE_EQ(json["parent_heading"].asDouble(), m_pheading);
    EXPECT_DOUBLE_EQ(json["parent_bearing"].asDouble(), m_pbearing);
}

TEST_F(PositionTest, fromJsonBasic) {
    // Check that the toJson method works correctly
    Json::Value json;
    m_position.toJson(json);

    Position position(json);
    EXPECT_DOUBLE_EQ(m_position.lat, position.lat);
    EXPECT_DOUBLE_EQ(m_position.lon, position.lon);
    EXPECT_DOUBLE_EQ(m_position.parent_heading, position.parent_heading);
    EXPECT_DOUBLE_EQ(m_position.parent_bearing, position.parent_bearing);
    EXPECT_EQ(m_position.polar, position.polar);
    EXPECT_EQ(m_position.tacks, position.tacks);
    EXPECT_EQ(m_position.jibes, position.jibes);
    EXPECT_EQ(m_position.sail_plan_changes, position.sail_plan_changes);
    EXPECT_EQ(m_position.data_mask, position.data_mask);
    EXPECT_EQ(m_position.grib_is_data_deficient, position.grib_is_data_deficient);
}

TEST(PositionErrorTextTest, EachErrorHasItsOwnText) {
    // Each PropagationError value maps to its own text (no gaps or shifts).
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_NO_ERROR), "No error");
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_EXCEEDED_APPARENT_WIND),
              "Exceeded maximum apparent wind");
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_LAND_INTERSECTION),
              "Land intersection detected");
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_LAND_SAFETY_MARGIN),
              "Land safety margin exceeded");
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_BOUNDARY_INTERSECTION),
              "Boundary intersection detected");
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_CYCLONE_TRACK_CROSSING),
              "Cyclone track crossing detected");
    // The last value was previously read past the end of the table.
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_ANGLE_ERROR),
              "No valid angles found");
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_EXCEEDED_MAX_COURSE_ANGLE),
              "Exceeded maximum course angle");
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_EXCEEDED_MAX_DIVERTED_COURSE),
              "Exceeded maximum diverted course");
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_EXCEEDED_MAX_CAPE),
              "Exceeded maximum CAPE");
    EXPECT_EQ(Position::GetErrorText(PROPAGATION_ERROR_COUNT), "Unknown error");
    EXPECT_EQ(Position::GetErrorText(static_cast<PropagationError>(99)),
              "Unknown error");
}
