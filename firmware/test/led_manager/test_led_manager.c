/** LED-01: render fixture snapshots; no row hardware is linked into this unit. */
#include <string.h>
#include "unity.h"
#include "settings.h"
#include "internal_bus.h"
#include "test_support.h"
#include "led_manager.h"
#include "row_manager.h"
#include "hal_storage.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
static RowStatus states[16];
static HalQueue *queue;

void row_manager_note_voltage(RowId row, float value)
{
    (void)row;
    (void)value;
}

ErrorCode row_manager_row_state(RowId row, RowStatus *out)
{
    if (row >= 16)
    {
        return ROW_UNKNOWN;
    }
    *out = states[row];
    return ERR_OK;
}

void setUp(void)
{
    test_reset_all();
    internal_bus_init();
    memset(states, 0, sizeof states);
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(8, sizeof(HalCompletion), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, led_manager_init(queue));
}

void tearDown(void)
{
}

static void finish(void)
{
    simAdvanceUs(500);
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    TEST_ASSERT_EQUAL(ERR_OK, led_manager_on_completion(&c));
}

static void frame(void)
{
    simAdvanceUs(20000);
    TEST_ASSERT_EQUAL(ERR_OK, led_manager_round());
    finish();
}

static void test_defaults_match_shared_palette_and_brightness(void)
{
    for (unsigned row = 0; row < 6; ++row)
    {
        states[row].mode = (RowMode)row;
        states[row].state = ROW_STATE_CONNECTED;
    }
    states[6].state = ROW_STATE_FAULT;
    states[7].state = ROW_STATE_LOCKED;
    frame();
    uint8_t actual[16][3];
    simGetLeds(actual);
    uint8_t n;
    const uint8_t *palette = setting_default_bytes(SETTING_LED_COLORS, &n);
    TEST_ASSERT_EQUAL(21, n);

    for (unsigned row = 0; row < 8; ++row)
    {
        for (unsigned ch = 0; ch < 3; ++ch)
        {
            unsigned paletteRow = row;
            if (row >= 6)
            {
                paletteRow = 6;
            }
            TEST_ASSERT_EQUAL(palette[paletteRow * 3 + ch] * 10 / 100, actual[row][ch]);
        }
    }
    TEST_ASSERT_EQUAL(3, actual[8][0]);
    TEST_ASSERT_EQUAL(3, actual[8][1]);
    TEST_ASSERT_EQUAL(3, actual[8][2]);
}

static void test_fault_blinks_without_changing_other_rows(void)
{
    states[0].state = ROW_STATE_FAULT;
    frame();
    uint8_t actual[16][3];
    simGetLeds(actual);
    TEST_ASSERT_EQUAL(25, actual[0][0]);
    TEST_ASSERT_EQUAL(12, actual[0][1]);
    TEST_ASSERT_EQUAL(0, actual[0][2]);
    simAdvanceUs(250000 - hal_time_us());
    led_manager_round();
    finish();
    simGetLeds(actual);
    TEST_ASSERT_EQUAL(0, actual[0][0]);
    TEST_ASSERT_EQUAL(0, actual[0][1]);
    TEST_ASSERT_EQUAL(0, actual[0][2]);
    TEST_ASSERT_EQUAL(3, actual[1][0]);
    simAdvanceUs(500000 - hal_time_us());
    led_manager_round();
    finish();
    simGetLeds(actual);
    TEST_ASSERT_EQUAL(25, actual[0][0]);
    TEST_ASSERT_EQUAL(12, actual[0][1]);
    TEST_ASSERT_EQUAL(0, actual[0][2]);
}

static void test_total_current_never_exceeds_cap(void)
{
    uint8_t white[21];
    memset(white, 255, sizeof white);
    uint8_t brightness = 100;
    uint16_t cap = 50;
    hal_kv_set(0x22, white, sizeof white);
    hal_kv_set(0x20, &brightness, 1);
    hal_kv_set(0x21, (uint8_t *)&cap, 2);
    settings_init();
    led_manager_reload();
    frame();
    uint8_t actual[16][3];
    simGetLeds(actual);
    unsigned sum = 0;

    for (unsigned row = 0; row < 16; ++row)
    {
        for (unsigned ch = 0; ch < 3; ++ch)
        {
            sum += actual[row][ch];
        }
    }
    TEST_ASSERT_TRUE(sum * 20 <= cap * 255);
    TEST_ASSERT_GREATER_THAN(0, sum);
    TEST_ASSERT_EQUAL(13, actual[0][0]);
}

static void test_period_and_missing_completion_do_not_overwrite_pending_frame(void)
{
    simAdvanceUs(19999);
    led_manager_round();
    TEST_ASSERT_EQUAL(0, simLedWriteCount());
    simAdvanceUs(1);
    led_manager_round();
    TEST_ASSERT_EQUAL(1, simLedWriteCount());
    simAdvanceUs(30000);
    led_manager_round();
    TEST_ASSERT_EQUAL(1, simLedWriteCount());
    HalCompletion stale = {1, ERR_OK, 0};
    led_manager_on_completion(&stale);
    led_manager_round();
    TEST_ASSERT_EQUAL(1, simLedWriteCount());
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &c, 0));
    led_manager_on_completion(&c);
    led_manager_round();
    TEST_ASSERT_EQUAL(2, simLedWriteCount());
    finish();
}

static void test_custom_palette_and_invalid_settings_fall_back(void)
{
    uint8_t custom[21];
    memset(custom, 0, sizeof custom);
    custom[0] = 100;
    uint8_t brightness = 50;
    hal_kv_set(0x22, custom, 21);
    hal_kv_set(0x20, &brightness, 1);
    settings_init();
    led_manager_reload();
    frame();
    uint8_t actual[16][3];
    simGetLeds(actual);
    TEST_ASSERT_EQUAL(50, actual[0][0]);
    TEST_ASSERT_EQUAL(0, actual[0][1]);
    uint8_t bad[48];
    memset(bad, 255, sizeof bad);
    brightness = 0;
    uint16_t cap = 0;
    hal_kv_set(0x22, bad, 48);
    hal_kv_set(0x20, &brightness, 1);
    hal_kv_set(0x21, (uint8_t *)&cap, 2);
    settings_init();
    led_manager_reload();
    frame();
    simGetLeds(actual);
    TEST_ASSERT_EQUAL(3, actual[0][0]);
}

/* LED-02: modes share exactly the row renderer's brightness/current limiter. */
static void test_idle_wave_is_spatial_and_repeats_after_four_seconds(void)
{
    led_manager_show_mode(BOARD_MODE_IDLE, 0);
    frame();
    uint8_t first[16][3];
    uint8_t later[16][3];
    simGetLeds(first);
    uint8_t minimum[16][3];
    uint8_t maximum[16][3];
    memcpy(minimum, first, sizeof first);
    memcpy(maximum, first, sizeof first);

    for (unsigned row = 0; row < 16; row++)
    {
        TEST_ASSERT_TRUE(memcmp(first[row], first[(row + 1) % 16], 3) != 0);
    }

    for (unsigned phase = 1; phase < 16; phase++)
    {
        simAdvanceUs(20000 + phase * 250000 - hal_time_us());
        led_manager_round();
        finish();
        simGetLeds(later);

        for (unsigned row = 0; row < 16; row++)
        {
            for (unsigned channel = 0; channel < 3; channel++)
            {
                if (later[row][channel] < minimum[row][channel])
                {
                    minimum[row][channel] = later[row][channel];
                }
                if (later[row][channel] > maximum[row][channel])
                {
                    maximum[row][channel] = later[row][channel];
                }
            }
        }
    }

    for (unsigned row = 0; row < 16; row++)
    {
        for (unsigned channel = 0; channel < 3; channel++)
        {
            TEST_ASSERT_EQUAL(0, minimum[row][channel]);
            TEST_ASSERT_EQUAL(25, maximum[row][channel]);
        }
    }
    simAdvanceUs(4020000 - hal_time_us());
    led_manager_round();
    finish();
    simGetLeds(later);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(first, later, sizeof first);
}

static void test_safe_breath_and_recovery_solid_red(void)
{
    led_manager_show_mode(BOARD_MODE_SAFE, 0);
    simAdvanceUs(500000);
    led_manager_round();
    finish();
    uint8_t colors[16][3];
    simGetLeds(colors);
    TEST_ASSERT_EQUAL(12, colors[0][0]);
    TEST_ASSERT_EQUAL(0, colors[0][1]);
    TEST_ASSERT_EQUAL(0, colors[0][2]);
    simAdvanceUs(1000000 - hal_time_us());
    led_manager_round();
    finish();
    simGetLeds(colors);
    TEST_ASSERT_EQUAL(25, colors[0][0]);
    simAdvanceUs(2000000 - hal_time_us());
    led_manager_round();
    finish();
    simGetLeds(colors);
    TEST_ASSERT_EQUAL(0, colors[0][0]);
    led_manager_show_mode(BOARD_MODE_RECOVERY, 0);
    frame();
    simGetLeds(colors);

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(25, colors[row][0]);
        TEST_ASSERT_EQUAL(0, colors[row][1]);
        TEST_ASSERT_EQUAL(0, colors[row][2]);
    }
}

static void test_update_progress_boundaries_and_boot_dark(void)
{
    const uint8_t percent[] = {
        0,
        6,
        7,
        50,
        99,
        100,
    };

    for (unsigned i = 0; i < sizeof percent; ++i)
    {
        led_manager_show_mode(BOARD_MODE_UPDATING, percent[i]);
        frame();
        uint8_t colors[16][3];
        simGetLeds(colors);

        for (unsigned row = 0; row < 16; ++row)
        {
            TEST_ASSERT_EQUAL(0, colors[row][0]);
            TEST_ASSERT_EQUAL(0, colors[row][1]);
#if defined(SBB_EXPERIMENT_LED_OTA_CACHE_SAFE) && SBB_EXPERIMENT_LED_OTA_CACHE_SAFE
            unsigned complete = (unsigned)percent[i] * 16 / 100;
            if (row < complete)
            {
                TEST_ASSERT_EQUAL(25, colors[row][2]);
            }
            else if (row == complete && complete < 16)
            {
                TEST_ASSERT_GREATER_OR_EQUAL(2, colors[row][2]);
                TEST_ASSERT_LESS_OR_EQUAL(25, colors[row][2]);
            }
            else
            {
                TEST_ASSERT_EQUAL(0, colors[row][2]);
            }
#else
            UNITY_INT selectedExpected;
            if (row < percent[i] * 16 / 100)
            {
                selectedExpected = 25;
            }
            else
            {
                selectedExpected = 0;
            }
            TEST_ASSERT_EQUAL(selectedExpected, colors[row][2]);
#endif
        }
    }
    led_manager_show_mode(BOARD_MODE_BOOT, 0);
    frame();
    uint8_t colors[16][3];
    simGetLeds(colors);

    for (unsigned row = 0; row < 16; ++row)
    {
        for (unsigned ch = 0; ch < 3; ++ch)
        {
            TEST_ASSERT_EQUAL(0, colors[row][ch]);
        }
    }
}

static void test_mode_switch_keeps_pending_frame_and_standby_uses_rows(void)
{
    led_manager_show_mode(BOARD_MODE_RECOVERY, 0);
    simAdvanceUs(20000);
    led_manager_round();
    led_manager_show_mode(BOARD_MODE_UPDATING, 100);
    finish();
    uint8_t colors[16][3];
    simGetLeds(colors);
    TEST_ASSERT_EQUAL(25, colors[0][0]);
    TEST_ASSERT_EQUAL(0, colors[0][2]);
    frame();
    simGetLeds(colors);
    TEST_ASSERT_EQUAL(0, colors[0][0]);
    TEST_ASSERT_EQUAL(25, colors[0][2]);
    led_manager_show_mode(BOARD_MODE_STANDBY, 0);
    frame();
    simGetLeds(colors);
    TEST_ASSERT_EQUAL(3, colors[0][0]);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, led_manager_show_mode((BoardMode)255, 0));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, led_manager_show_mode(BOARD_MODE_UPDATING, 101));
}

static void test_mode_override_obeys_current_cap(void)
{
    uint8_t brightness = 100;
    uint16_t cap = 50;
    hal_kv_set(0x20, &brightness, 1);
    hal_kv_set(0x21, (uint8_t *)&cap, 2);
    settings_init();
    led_manager_reload();
    led_manager_show_mode(BOARD_MODE_RECOVERY, 0);
    frame();
    uint8_t colors[16][3];
    simGetLeds(colors);
    unsigned sum = 0;

    for (unsigned row = 0; row < 16; ++row)
    {
        for (unsigned ch = 0; ch < 3; ++ch)
        {
            sum += colors[row][ch];
        }
    }
    TEST_ASSERT_TRUE(sum * 20 <= cap * 255);
    TEST_ASSERT_GREATER_THAN(0, sum);
}
#if defined(SBB_EXPERIMENT_LED_OTA_CACHE_SAFE) && SBB_EXPERIMENT_LED_OTA_CACHE_SAFE
static void test_only_next_pixel_pulses_and_current_cap_does_not_modulate_completed_pixels(void)
{
    uint8_t brightness = 100;
    uint16_t cap = 50;
    hal_kv_set(0x20, &brightness, 1);
    hal_kv_set(0x21, (uint8_t *)&cap, 2);
    settings_init();
    led_manager_reload();
    led_manager_show_mode(BOARD_MODE_UPDATING, 75);
    uint8_t high[16][3];
    uint8_t low[16][3];
    simAdvanceUs(600000 - hal_time_us());
    led_manager_round();
    finish();
    simGetLeds(high);
    simAdvanceUs(1200000 - hal_time_us());
    led_manager_round();
    finish();
    simGetLeds(low);
    TEST_ASSERT_TRUE(high[12][2] > low[12][2]);

    for (unsigned row = 0; row < 12; ++row)
    {
        TEST_ASSERT_GREATER_THAN(0, high[row][2]);
        TEST_ASSERT_EQUAL(high[row][2], low[row][2]);
    }
    unsigned hsum = 0;
    unsigned lsum = 0;

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(0, high[row][0]);
        TEST_ASSERT_EQUAL(0, high[row][1]);
        TEST_ASSERT_EQUAL(0, low[row][0]);
        TEST_ASSERT_EQUAL(0, low[row][1]);
        hsum += high[row][2];
        lsum += low[row][2];
        if (row > 12)
        {
            TEST_ASSERT_EQUAL(0, high[row][2]);
            TEST_ASSERT_EQUAL(0, low[row][2]);
        }
    }
    TEST_ASSERT_TRUE(hsum * 20 <= cap * 255);
    TEST_ASSERT_TRUE(lsum * 20 <= cap * 255);
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_LED_OTA_CACHE_SAFE) && SBB_EXPERIMENT_LED_OTA_CACHE_SAFE
    RUN_TEST(test_only_next_pixel_pulses_and_current_cap_does_not_modulate_completed_pixels);
#endif
    RUN_TEST(test_defaults_match_shared_palette_and_brightness);
    RUN_TEST(test_fault_blinks_without_changing_other_rows);
    RUN_TEST(test_total_current_never_exceeds_cap);
    RUN_TEST(test_period_and_missing_completion_do_not_overwrite_pending_frame);
    RUN_TEST(test_custom_palette_and_invalid_settings_fall_back);
    RUN_TEST(test_idle_wave_is_spatial_and_repeats_after_four_seconds);
    RUN_TEST(test_safe_breath_and_recovery_solid_red);
    RUN_TEST(test_update_progress_boundaries_and_boot_dark);
    RUN_TEST(test_mode_switch_keeps_pending_frame_and_standby_uses_rows);
    RUN_TEST(test_mode_override_obeys_current_cap);
    return UNITY_END();
}
