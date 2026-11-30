// =============================================================================
// test_ring_buffer.cpp — Category A native unit tests for RingBuffer
// =============================================================================
#include <unity.h>
#include "utils/ring_buffer.h"
#include "common/types.h"

void setUp(void) {}
void tearDown(void) {}

static SensorData makeData(float temp, uint64_t ts) {
    SensorData d;
    d.temperature = temp;
    d.humidity    = 50.0f;
    d.alert       = false;
    d.fault       = false;
    d.valid       = true;
    d.timestamp   = ts;
    d.tsType      = TimestampType::UPTIME_MS;
    return d;
}

void test_push_and_pop_fifo_order(void) {
    RingBuffer<SensorData, 4> buf;
    TEST_ASSERT_TRUE(buf.isEmpty());

    buf.push(makeData(20.0f, 100));
    buf.push(makeData(21.0f, 200));
    TEST_ASSERT_EQUAL(2, buf.size());

    SensorData out;
    TEST_ASSERT_TRUE(buf.pop(out));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 20.0f, out.temperature);
    TEST_ASSERT_EQUAL(100, out.timestamp);

    TEST_ASSERT_TRUE(buf.pop(out));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 21.0f, out.temperature);
    TEST_ASSERT_TRUE(buf.isEmpty());
    TEST_ASSERT_FALSE(buf.pop(out));
}

void test_overflow_drops_oldest_and_retains_newest(void) {
    RingBuffer<SensorData, 3> buf;
    buf.push(makeData(10.0f, 1));
    buf.push(makeData(20.0f, 2));
    buf.push(makeData(30.0f, 3));
    TEST_ASSERT_TRUE(buf.isFull());
    TEST_ASSERT_EQUAL(0, buf.droppedCount());

    // Push 4th -> 10.0f (ts=1) dropped
    buf.push(makeData(40.0f, 4));
    TEST_ASSERT_EQUAL(3, buf.size());
    TEST_ASSERT_EQUAL(1, buf.droppedCount());

    SensorData out;
    TEST_ASSERT_TRUE(buf.pop(out));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 20.0f, out.temperature);
    TEST_ASSERT_TRUE(buf.pop(out));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 30.0f, out.temperature);
    TEST_ASSERT_TRUE(buf.pop(out));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 40.0f, out.temperature);
    TEST_ASSERT_TRUE(buf.isEmpty());
}

void test_timestamp_type_flag_preserved(void) {
    RingBuffer<SensorData, 2> buf;
    SensorData d = makeData(25.0f, 12345);
    d.tsType = TimestampType::UTC_MS;
    buf.push(d);

    SensorData out;
    TEST_ASSERT_TRUE(buf.pop(out));
    TEST_ASSERT_EQUAL(TimestampType::UTC_MS, out.tsType);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_push_and_pop_fifo_order);
    RUN_TEST(test_overflow_drops_oldest_and_retains_newest);
    RUN_TEST(test_timestamp_type_flag_preserved);
    return UNITY_END();
}
