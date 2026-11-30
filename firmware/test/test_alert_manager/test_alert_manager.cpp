// =============================================================================
// test_alert_manager.cpp — Category A native unit tests for AlertManager
// =============================================================================
#include <unity.h>
#include <math.h>
#include "alerts/alert_manager.h"

static SensorReading makeReading(float temp, float hum, bool valid = true) {
    SensorReading r;
    r.temperature = temp;
    r.humidity    = hum;
    r.valid       = valid;
    return r;
}

void setUp(void) {}
void tearDown(void) {}

void test_initial_state_is_normal(void) {
    AlertManager am(30.0f, 0.5f, 0.5f, 3, 1);
    TEST_ASSERT_EQUAL(AlertState::NORMAL, am.getState());
}

void test_threshold_activates_above_hysteresis_high(void) {
    AlertManager am(30.0f, 0.5f, 0.5f, 3, 1);

    // At 30.0°C and 30.5°C, must remain NORMAL
    AlertResult r1 = am.evaluate(makeReading(30.0f, 50.0f));
    TEST_ASSERT_EQUAL(AlertState::NORMAL, r1.state);
    TEST_ASSERT_FALSE(r1.hasEvent);

    AlertResult r2 = am.evaluate(makeReading(30.5f, 50.0f));
    TEST_ASSERT_EQUAL(AlertState::NORMAL, r2.state);
    TEST_ASSERT_FALSE(r2.hasEvent);

    // Above 30.5°C -> ALERT
    AlertResult r3 = am.evaluate(makeReading(30.6f, 50.0f));
    TEST_ASSERT_EQUAL(AlertState::ALERT, r3.state);
    TEST_ASSERT_TRUE(r3.hasEvent);
    TEST_ASSERT_EQUAL(AlertEventType::TEMP_EXCEEDED, r3.event.type);
}

void test_threshold_hysteresis_prevents_flicker(void) {
    AlertManager am(30.0f, 0.5f, 0.5f, 3, 1);

    // Trigger ALERT
    am.evaluate(makeReading(31.0f, 50.0f));
    TEST_ASSERT_EQUAL(AlertState::ALERT, am.getState());

    // Drop into dead band (29.5 .. 30.5) -> must stay ALERT
    AlertResult r1 = am.evaluate(makeReading(30.0f, 50.0f));
    TEST_ASSERT_EQUAL(AlertState::ALERT, r1.state);
    TEST_ASSERT_FALSE(r1.hasEvent);

    AlertResult r2 = am.evaluate(makeReading(29.5f, 50.0f));
    TEST_ASSERT_EQUAL(AlertState::ALERT, r2.state);
    TEST_ASSERT_FALSE(r2.hasEvent);

    // Oscillate inside dead band -> no state change
    AlertResult r3 = am.evaluate(makeReading(30.4f, 50.0f));
    TEST_ASSERT_EQUAL(AlertState::ALERT, r3.state);
    TEST_ASSERT_FALSE(r3.hasEvent);

    // Drop below 29.5°C -> clears to NORMAL
    AlertResult r4 = am.evaluate(makeReading(29.4f, 50.0f));
    TEST_ASSERT_EQUAL(AlertState::NORMAL, r4.state);
    TEST_ASSERT_TRUE(r4.hasEvent);
    TEST_ASSERT_EQUAL(AlertEventType::TEMP_RESOLVED, r4.event.type);
}

void test_sensor_error_entered_after_consecutive_failures(void) {
    AlertManager am(30.0f, 0.5f, 0.5f, 3, 1);

    // 1st & 2nd invalid reads do not trigger SENSOR_ERROR yet
    AlertResult r1 = am.evaluate(makeReading(NAN, NAN, false));
    TEST_ASSERT_EQUAL(AlertState::NORMAL, r1.state);
    TEST_ASSERT_FALSE(r1.hasEvent);

    AlertResult r2 = am.evaluate(makeReading(NAN, NAN, false));
    TEST_ASSERT_EQUAL(AlertState::NORMAL, r2.state);
    TEST_ASSERT_FALSE(r2.hasEvent);

    // 3rd consecutive failure -> SENSOR_ERROR
    AlertResult r3 = am.evaluate(makeReading(NAN, NAN, false));
    TEST_ASSERT_EQUAL(AlertState::SENSOR_ERROR, r3.state);
    TEST_ASSERT_TRUE(r3.hasEvent);
    TEST_ASSERT_EQUAL(AlertEventType::SENSOR_ERROR_ENTERED, r3.event.type);
}

void test_failure_counter_resets_on_valid_read(void) {
    AlertManager am(30.0f, 0.5f, 0.5f, 3, 1);

    am.evaluate(makeReading(NAN, NAN, false));
    am.evaluate(makeReading(NAN, NAN, false));
    // Valid read resets failure count
    am.evaluate(makeReading(25.0f, 50.0f, true));
    TEST_ASSERT_EQUAL(AlertState::NORMAL, am.getState());

    // Two more failures should still not enter SENSOR_ERROR
    am.evaluate(makeReading(NAN, NAN, false));
    am.evaluate(makeReading(NAN, NAN, false));
    TEST_ASSERT_EQUAL(AlertState::NORMAL, am.getState());
}

void test_recovery_to_normal_when_temp_safe(void) {
    AlertManager am(30.0f, 0.5f, 0.5f, 3, 1);

    am.evaluate(makeReading(NAN, NAN, false));
    am.evaluate(makeReading(NAN, NAN, false));
    am.evaluate(makeReading(NAN, NAN, false));
    TEST_ASSERT_EQUAL(AlertState::SENSOR_ERROR, am.getState());

    AlertResult rec = am.evaluate(makeReading(26.0f, 55.0f, true));
    TEST_ASSERT_EQUAL(AlertState::NORMAL, rec.state);
    TEST_ASSERT_TRUE(rec.hasEvent);
    TEST_ASSERT_EQUAL(AlertEventType::SENSOR_RECOVERED, rec.event.type);
}

void test_recovery_to_alert_when_temp_exceeds_threshold(void) {
    // Correction #3: On SENSOR_ERROR recovery, evaluate first valid reading
    // against threshold and hysteresis; never blindly return to NORMAL if hot.
    AlertManager am(30.0f, 0.5f, 0.5f, 3, 1);

    am.evaluate(makeReading(NAN, NAN, false));
    am.evaluate(makeReading(NAN, NAN, false));
    am.evaluate(makeReading(NAN, NAN, false));
    TEST_ASSERT_EQUAL(AlertState::SENSOR_ERROR, am.getState());

    AlertResult rec = am.evaluate(makeReading(32.0f, 60.0f, true));
    TEST_ASSERT_EQUAL(AlertState::ALERT, rec.state);
    TEST_ASSERT_TRUE(rec.hasEvent);
    TEST_ASSERT_EQUAL(AlertEventType::SENSOR_RECOVERED, rec.event.type);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_initial_state_is_normal);
    RUN_TEST(test_threshold_activates_above_hysteresis_high);
    RUN_TEST(test_threshold_hysteresis_prevents_flicker);
    RUN_TEST(test_sensor_error_entered_after_consecutive_failures);
    RUN_TEST(test_failure_counter_resets_on_valid_read);
    RUN_TEST(test_recovery_to_normal_when_temp_safe);
    RUN_TEST(test_recovery_to_alert_when_temp_exceeds_threshold);
    return UNITY_END();
}
