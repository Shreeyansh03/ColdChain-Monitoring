// =============================================================================
// test_config_validator.cpp — Category A native unit tests for RemoteConfig
// =============================================================================
#include <unity.h>
#include <math.h>
#include "common/config_validator.h"

void setUp(void) {}
void tearDown(void) {}

static RemoteConfig makeDefaultConfig(void) {
    RemoteConfig c;
    c.tempThreshold    = 30.0f;
    c.hysteresisHigh   = 0.5f;
    c.hysteresisLow    = 0.5f;
    c.readIntervalMs   = 2000UL;
    c.uploadIntervalMs = 10000UL;
    c.buzzerEnabled    = true;
    return c;
}

void test_valid_remote_config_accepted_unchanged(void) {
    RemoteConfig fallback = makeDefaultConfig();
    RemoteConfig incoming = {25.0f, 1.0f, 1.0f, 5000UL, 15000UL, false};

    bool ok = validateRemoteConfig(incoming, fallback);
    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 25.0f, incoming.tempThreshold);
    TEST_ASSERT_EQUAL_UINT32(5000UL, incoming.readIntervalMs);
    TEST_ASSERT_EQUAL_UINT32(15000UL, incoming.uploadIntervalMs);
    TEST_ASSERT_FALSE(incoming.buzzerEnabled);
}

void test_read_interval_below_dht11_minimum_clamped(void) {
    RemoteConfig fallback = makeDefaultConfig();
    RemoteConfig incoming = makeDefaultConfig();
    incoming.readIntervalMs = 500UL;   // Below 2000 ms DHT11 minimum

    bool ok = validateRemoteConfig(incoming, fallback);
    TEST_ASSERT_FALSE(ok);
    TEST_ASSERT_EQUAL_UINT32(2000UL, incoming.readIntervalMs);
}

void test_upload_interval_below_read_interval_clamped(void) {
    RemoteConfig fallback = makeDefaultConfig();
    RemoteConfig incoming = makeDefaultConfig();
    incoming.readIntervalMs   = 5000UL;
    incoming.uploadIntervalMs = 1000UL;

    bool ok = validateRemoteConfig(incoming, fallback);
    TEST_ASSERT_FALSE(ok);
    TEST_ASSERT_EQUAL_UINT32(5000UL, incoming.uploadIntervalMs);
}

void test_out_of_range_threshold_reverted_to_fallback(void) {
    RemoteConfig fallback = makeDefaultConfig();
    RemoteConfig incoming = makeDefaultConfig();
    incoming.tempThreshold = 75.0f;    // Outside DHT11 0-50°C range

    bool ok = validateRemoteConfig(incoming, fallback);
    TEST_ASSERT_FALSE(ok);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, incoming.tempThreshold);
}

void test_nan_threshold_reverted_to_fallback(void) {
    RemoteConfig fallback = makeDefaultConfig();
    RemoteConfig incoming = makeDefaultConfig();
    incoming.tempThreshold = NAN;

    bool ok = validateRemoteConfig(incoming, fallback);
    TEST_ASSERT_FALSE(ok);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, incoming.tempThreshold);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_valid_remote_config_accepted_unchanged);
    RUN_TEST(test_read_interval_below_dht11_minimum_clamped);
    RUN_TEST(test_upload_interval_below_read_interval_clamped);
    RUN_TEST(test_out_of_range_threshold_reverted_to_fallback);
    RUN_TEST(test_nan_threshold_reverted_to_fallback);
    return UNITY_END();
}
