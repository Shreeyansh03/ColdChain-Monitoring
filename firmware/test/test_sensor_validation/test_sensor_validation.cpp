// =============================================================================
// test_sensor_validation.cpp — Category A native unit tests for DHT11 validation
// =============================================================================
#include <unity.h>
#include <math.h>
#include "sensor/sensor_validation.h"

void setUp(void) {}
void tearDown(void) {}

void test_valid_dht11_readings(void) {
    TEST_ASSERT_TRUE(isValidReading(0.0f, 20.0f));
    TEST_ASSERT_TRUE(isValidReading(25.0f, 55.0f));
    TEST_ASSERT_TRUE(isValidReading(50.0f, 90.0f));
}

void test_nan_readings_rejected(void) {
    TEST_ASSERT_FALSE(isValidReading(NAN, 50.0f));
    TEST_ASSERT_FALSE(isValidReading(25.0f, NAN));
    TEST_ASSERT_FALSE(isValidReading(NAN, NAN));
}

void test_temperature_out_of_dht11_range_rejected(void) {
    // DHT11 datasheet range is 0°C to 50°C
    TEST_ASSERT_FALSE(validateTemperature(-0.1f));
    TEST_ASSERT_FALSE(validateTemperature(-10.0f));
    TEST_ASSERT_FALSE(validateTemperature(50.1f));
    TEST_ASSERT_FALSE(validateTemperature(999.0f));
}

void test_humidity_out_of_dht11_range_rejected(void) {
    // DHT11 datasheet range is 20% to 90% RH
    TEST_ASSERT_FALSE(validateHumidity(19.9f));
    TEST_ASSERT_FALSE(validateHumidity(0.0f));
    TEST_ASSERT_FALSE(validateHumidity(90.1f));
    TEST_ASSERT_FALSE(validateHumidity(100.0f));
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_valid_dht11_readings);
    RUN_TEST(test_nan_readings_rejected);
    RUN_TEST(test_temperature_out_of_dht11_range_rejected);
    RUN_TEST(test_humidity_out_of_dht11_range_rejected);
    return UNITY_END();
}
