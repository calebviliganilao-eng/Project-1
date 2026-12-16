#include "unity.h"
#include "../../components/monitoring/monitoring.c"
#include "../../components/sensors/include/soil_logic.h"

void setUp(void) { monitor_init(); }
void tearDown(void) {}

void test_initial_report_only_once(void)
{
    sensor_reading_t reading = { .moisture_pct = 50, .valid = true };
    plant_event_t event = {0};
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_TRUE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_EQUAL(EVENT_INITIAL_REPORT, event.type);
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
}

void test_dry_alert_then_recovery(void)
{
    sensor_reading_t reading = { .moisture_pct = 50, .valid = true };
    plant_event_t event = {0};
    monitor_evaluate(&reading, &event);
    monitor_evaluate(&reading, &event);
    monitor_evaluate(&reading, &event);
    reading.moisture_pct = 10;
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_TRUE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_EQUAL(EVENT_ALERT_DRY, event.type);
    reading.moisture_pct = 50;
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_TRUE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_EQUAL(EVENT_RECOVERY, event.type);
    reading.moisture_pct = 10;
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
}

void test_fast_turn_does_not_report_false_recovery(void)
{
    sensor_reading_t reading = { .moisture_pct = 0, .valid = true };
    plant_event_t event = {0};
    monitor_evaluate(&reading, &event);
    monitor_evaluate(&reading, &event);
    monitor_evaluate(&reading, &event);
    reading.moisture_pct = 100;
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_TRUE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_EQUAL(EVENT_ALERT_WET, event.type);
    reading.moisture_pct = 0;
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_TRUE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_EQUAL(EVENT_ALERT_DRY, event.type);
}

void test_potentiometer_rejects_spikes(void)
{
    int samples[POT_SAMPLES] = {0, 2010, 2000, 1990, 4095};
    for (int i = 5; i < POT_SAMPLES; ++i) samples[i] = 2000;
    TEST_ASSERT_EQUAL_INT(2000, soil_filtered_raw(samples));
}

void test_unstable_signal_is_a_fault(void)
{
    int samples[POT_SAMPLES];
    for (int i = 0; i < POT_SAMPLES; ++i) samples[i] = (i % 2) ? 0 : 4095;
    int raw = soil_filtered_raw(samples);
    TEST_ASSERT_EQUAL_INT(-1, raw);
    sensor_reading_t reading = { .valid = raw >= 0 };
    plant_event_t event = {0};
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_FALSE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_TRUE(monitor_evaluate(&reading, &event));
    TEST_ASSERT_EQUAL(EVENT_ALERT_FAULT, event.type);
}

void test_potentiometer_has_no_ramp(void)
{
    int samples[POT_SAMPLES];
    for (int i = 0; i < POT_SAMPLES; ++i) samples[i] = POT_LEFT_ADC;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, soil_percent(soil_filtered_raw(samples)));
    for (int i = 0; i < POT_SAMPLES; ++i) samples[i] = POT_RIGHT_ADC;
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 100.0f, soil_percent(soil_filtered_raw(samples)));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 50.0f, soil_percent(POT_MIDDLE_ADC));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, soil_percent(POT_LEFT_ADC > POT_RIGHT_ADC ? 4095 : 0));
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 100.0f, soil_percent(POT_LEFT_ADC > POT_RIGHT_ADC ? 0 : 4095));
}

void test_calibration_is_continuous_and_monotonic(void)
{
    TEST_ASSERT_FLOAT_WITHIN(0.04f, 25.0f, soil_percent((POT_LEFT_ADC + POT_MIDDLE_ADC) / 2));
    TEST_ASSERT_FLOAT_WITHIN(0.04f, 75.0f, soil_percent((POT_MIDDLE_ADC + POT_RIGHT_ADC) / 2));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 50.0f, soil_percent(POT_MIDDLE_ADC - 1));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 50.0f, soil_percent(POT_MIDDLE_ADC + 1));
    for (int raw = 1; raw <= 4095; ++raw) {
        TEST_ASSERT_TRUE(soil_percent(raw) <= soil_percent(raw - 1));
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_initial_report_only_once);
    RUN_TEST(test_dry_alert_then_recovery);
    RUN_TEST(test_fast_turn_does_not_report_false_recovery);
    RUN_TEST(test_potentiometer_rejects_spikes);
    RUN_TEST(test_unstable_signal_is_a_fault);
    RUN_TEST(test_potentiometer_has_no_ramp);
    RUN_TEST(test_calibration_is_continuous_and_monotonic);
    return UNITY_END();
}
