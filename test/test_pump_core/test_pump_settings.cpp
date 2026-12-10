#include <unity.h>
#include <cmath>
#include "pump_settings.h"

void setUp(void) {}
void tearDown(void) {}

// ---- REQ-001: rate 0.1 to 10.0 mL/h ----
void test_REQ_001_rate_lower_limit_accepted(void) {
    TEST_ASSERT_TRUE(pump::isRateValid(0.1f));
}
void test_REQ_001_rate_upper_limit_accepted(void) {
    TEST_ASSERT_TRUE(pump::isRateValid(10.0f));
}
void test_REQ_001_rate_typical_accepted(void) {
    TEST_ASSERT_TRUE(pump::isRateValid(5.0f));
}
void test_REQ_001_rate_below_range_rejected(void) {
    TEST_ASSERT_FALSE(pump::isRateValid(0.09f));
    TEST_ASSERT_FALSE(pump::isRateValid(0.0f));
    TEST_ASSERT_FALSE(pump::isRateValid(-5.0f));
}
void test_REQ_001_rate_above_range_rejected(void) {
    TEST_ASSERT_FALSE(pump::isRateValid(10.01f));
    TEST_ASSERT_FALSE(pump::isRateValid(100.0f));
}
void test_REQ_001_rate_not_a_number_rejected(void) {
    TEST_ASSERT_FALSE(pump::isRateValid(NAN));
}

// ---- REQ-002: volume 0.1 to 100 mL ----
void test_REQ_002_volume_lower_limit_accepted(void) {
    TEST_ASSERT_TRUE(pump::isVolumeValid(0.1f));
}
void test_REQ_002_volume_upper_limit_accepted(void) {
    TEST_ASSERT_TRUE(pump::isVolumeValid(100.0f));
}
void test_REQ_002_volume_below_range_rejected(void) {
    TEST_ASSERT_FALSE(pump::isVolumeValid(0.09f));
    TEST_ASSERT_FALSE(pump::isVolumeValid(-1.0f));
}
void test_REQ_002_volume_above_range_rejected(void) {
    TEST_ASSERT_FALSE(pump::isVolumeValid(100.01f));
}

// ---- REQ-005 support: both values must be valid ----
void test_REQ_005_both_valid_accepted(void) {
    TEST_ASSERT_TRUE(pump::areSettingsValid(5.0f, 50.0f));
}
void test_REQ_005_invalid_rate_rejected(void) {
    TEST_ASSERT_FALSE(pump::areSettingsValid(10.01f, 50.0f));
}
void test_REQ_005_invalid_volume_rejected(void) {
    TEST_ASSERT_FALSE(pump::areSettingsValid(5.0f, 0.0f));
}
void test_REQ_005_both_invalid_rejected(void) {
    TEST_ASSERT_FALSE(pump::areSettingsValid(0.0f, 0.0f));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_REQ_001_rate_lower_limit_accepted);
    RUN_TEST(test_REQ_001_rate_upper_limit_accepted);
    RUN_TEST(test_REQ_001_rate_typical_accepted);
    RUN_TEST(test_REQ_001_rate_below_range_rejected);
    RUN_TEST(test_REQ_001_rate_above_range_rejected);
    RUN_TEST(test_REQ_001_rate_not_a_number_rejected);
    RUN_TEST(test_REQ_002_volume_lower_limit_accepted);
    RUN_TEST(test_REQ_002_volume_upper_limit_accepted);
    RUN_TEST(test_REQ_002_volume_below_range_rejected);
    RUN_TEST(test_REQ_002_volume_above_range_rejected);
    RUN_TEST(test_REQ_005_both_valid_accepted);
    RUN_TEST(test_REQ_005_invalid_rate_rejected);
    RUN_TEST(test_REQ_005_invalid_volume_rejected);
    RUN_TEST(test_REQ_005_both_invalid_rejected);
    return UNITY_END();
}
