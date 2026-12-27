/** LED-01. The shared setting contract defines seven RGB triples (21 B),
 * indexed FREE, POWER, GROUND, INPUT, OUTPUT, NET, FAULT. The backlog's
 * "16 colours" conflicts with definitions/system.yaml; use the wire contract.
 */
#include <string.h>
#include <math.h>
#include "led_manager.h"
#include "row_manager.h"
#include "hal_led_strip.h"
#include "hal_platform_services.h"
#include "hal_storage.h"
#include "settings.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "error_codes.h"

typedef struct
{
    uint8_t palette[7][3];
    uint8_t brightness;
    uint16_t cap;
} LedConfig;

static struct
{
    HalQueue *queue;
    HalLock *lock;
    LedConfig config;
    BoardMode mode;
    uint8_t percent;
    uint8_t colors[16][3];
    uint8_t pending;
    uint8_t sequence;
    uint16_t operation;
    uint64_t next;
} led;

static uint8_t readU8(uint16_t key, uint8_t fallback, uint8_t low, uint8_t high)
{
    uint8_t v;
    uint16_t n;
    if (settings_read(key, &v, 1, &n) == ERR_OK && n == 1 && v >= low && v <= high)
    {
        return v;
    }

    return fallback;
}

ErrorCode led_manager_reload(void)
{
    if (!led.lock)
    {
        return HAL_INVALID_PARAM;
    }
    LedConfig config = {0};
    uint8_t size;
    const uint8_t *defaults = setting_default_bytes(SETTING_LED_COLORS, &size);
    if (!defaults || size != sizeof config.palette)
    {
        return SYS_INVALID_VALUE;
    }
    memcpy(config.palette, defaults, sizeof config.palette);
    uint8_t stored[21];
    uint16_t n;
    if (settings_read(SETTING_LED_COLORS, stored, sizeof stored, &n) == ERR_OK &&
        n == sizeof stored)
    {
        memcpy(config.palette, stored, sizeof stored);
    }
    config.brightness = readU8(SETTING_LED_BRIGHTNESS_PCT, 10, 1, 100);
    uint16_t cap;
    if (settings_read(SETTING_LED_CURRENT_CAP_MA, (uint8_t *)&cap, 2, &n) == ERR_OK && n == 2 &&
        cap >= 50 && cap <= 960)
    {
        config.cap = cap;
    }
    else
    {
        config.cap = 200;
    }
    hal_lock(led.lock);
    led.config = config;
    hal_unlock(led.lock);
    return ERR_OK;
}

static void settingsChanged(uint8_t local, const Event *event)
{
    (void)local;
    if (event->len != 4)
    {
        return;
    }
    uint16_t key = (uint16_t)(event->data[0] | ((uint16_t)event->data[1] << 8));
    if (key >= SETTING_LED_BRIGHTNESS_PCT && key <= SETTING_LED_COLORS)
    {
        (void)led_manager_reload();
    }
}

ErrorCode led_manager_init(HalQueue *queue)
{
    if (!queue)
    {
        return HAL_INVALID_PARAM;
    }
    memset(&led, 0, sizeof led);
    led.queue = queue;
    led.next = hal_time_us() + 20000;
    led.mode = BOARD_MODE_NORMAL; /* SYS-01 will explicitly select startup mode. */
    ErrorCode err = hal_lock_create(&led.lock);
    uint8_t sub;
    if (err == ERR_OK)
    {
        err = led_manager_reload();
    }
    if (err == ERR_OK)
    {
        err = internal_bus_add_subscriber(
            LOG_SOURCE_LED_MANAGER, SUBSCRIBER_SYSTEM_ACTION, settingsChanged, &sub);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_SETTINGS_CHANGED, sub, NULL);
    }
    return err;
}

ErrorCode led_manager_on_completion(const HalCompletion *completion)
{
    if (!completion)
    {
        return HAL_INVALID_PARAM;
    }
    if (!led.pending || completion->operation_id != led.operation)
    {
        return ERR_OK;
    }
    led.pending = 0;
    return completion->status;
}

/* LED-02. Integer HSV hue: six sectors of 256, full saturation/value. */
static void rainbow(uint16_t hue, uint8_t rgb[3])
{
    uint8_t x = (uint8_t)(hue % 256);
    unsigned sector = (hue / 256) % 6;
    switch (sector)
    {
        case 0:
            rgb[0] = 255;
            rgb[1] = x;
            rgb[2] = 0;
            break;
        case 1:
            rgb[0] = (uint8_t)(255 - x);
            rgb[1] = 255;
            rgb[2] = 0;
            break;
        case 2:
            rgb[0] = 0;
            rgb[1] = 255;
            rgb[2] = x;
            break;
        case 3:
            rgb[0] = 0;
            rgb[1] = (uint8_t)(255 - x);
            rgb[2] = 255;
            break;
        case 4:
            rgb[0] = x;
            rgb[1] = 0;
            rgb[2] = 255;
            break;
        default:
            rgb[0] = 255;
            rgb[1] = 0;
            rgb[2] = (uint8_t)(255 - x);
            break;
    }
}

static uint8_t modeColors(BoardMode mode, uint8_t percent, uint64_t now)
{
    if (mode == BOARD_MODE_NORMAL || mode == BOARD_MODE_STANDBY)
    {
        return 0;
    }
    memset(led.colors, 0, sizeof led.colors);
    if (mode == BOARD_MODE_IDLE)
    {
        uint16_t hue = (uint16_t)((now % 4000000u) * 1536u / 4000000u);

        for (unsigned row = 0; row < 16; ++row)
        {
            rainbow((uint16_t)((hue + row * 96) % 1536), led.colors[row]);
        }
    }
    else if (mode == BOARD_MODE_SAFE || mode == BOARD_MODE_RECOVERY)
    {
        uint8_t red = 255;
        if (mode == BOARD_MODE_SAFE)
        {
            float phase = (float)(now % 2000000u) / 2000000.0f;
            red = (uint8_t)lroundf(255.0f * (1.0f - cosf(6.28318530718f * phase)) * .5f);
        }

        for (unsigned row = 0; row < 16; ++row)
        {
            led.colors[row][0] = red;
        }
    }
    else if (mode == BOARD_MODE_UPDATING)
    {
        for (unsigned row = 0; row < (unsigned)percent * 16 / 100; ++row)
        {
            led.colors[row][2] = 255;
        }
#if defined(SBB_EXPERIMENT_LED_OTA_CACHE_SAFE) && SBB_EXPERIMENT_LED_OTA_CACHE_SAFE
        unsigned next = (unsigned)percent * 16 / 100;
        if (next < 16)
        {
            uint32_t phase = (uint32_t)(now % 1200000u);
            if (phase > 600000u)
            {
                phase = 1200000u - phase;
            }
            led.colors[next][2] = (uint8_t)(24u + phase * 231u / 600000u);
        }
#endif
    }
    /* BOOT stays dark until the mode controller selects its outcome. */
    return 1;
}

ErrorCode led_manager_show_mode(BoardMode mode, uint8_t percent)
{
    if ((unsigned)mode > BOARD_MODE_UPDATING || percent > 100 || !led.lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(led.lock);
    led.mode = mode;
    led.percent = percent;
    hal_unlock(led.lock);
    return ERR_OK;
}

ErrorCode led_manager_round(void)
{
    if (!led.queue)
    {
        return HAL_INVALID_PARAM;
    }
    if (led.pending || hal_time_us() < led.next)
    {
        return ERR_OK;
    }
    led.next = hal_time_us() + 20000;
    LedConfig config;
    BoardMode mode;
    uint8_t percent;
    hal_lock(led.lock);
    config = led.config;
    mode = led.mode;
    percent = led.percent;
    hal_unlock(led.lock);
    uint32_t sum = 0;
    if (!modeColors(mode, percent, hal_time_us()))
    {
        for (unsigned row = 0; row < 16; ++row)
        {
            RowStatus status;
            ErrorCode err = row_manager_row_state(row, &status);
            if (err != ERR_OK)
            {
                return err;
            }
            uint8_t fault = status.state == ROW_STATE_FAULT || status.state == ROW_STATE_LOCKED;
            unsigned color;
            if (fault)
            {
                color = 6;
            }
            else
            {
                if ((unsigned)status.mode <= ROW_MODE_NET)
                {
                    color = status.mode;
                }
                else
                {
                    color = ROW_MODE_FREE;
                }
            }
            uint8_t dark = fault && ((hal_time_us() / 250000) & 1u);

            for (unsigned channel = 0; channel < 3; ++channel)
            {
                if (dark)
                {
                    led.colors[row][channel] = 0;
                }
                else
                {
                    led.colors[row][channel] = config.palette[color][channel];
                }
            }
        }
    }

    for (unsigned row = 0; row < 16; ++row)
    {
        for (unsigned channel = 0; channel < 3; ++channel)
        {
            led.colors[row][channel] =
                (uint8_t)((uint16_t)led.colors[row][channel] * config.brightness / 100);
            sum += led.colors[row][channel];
        }
    }
    uint32_t budget = (uint32_t)config.cap * 255;
#if defined(SBB_EXPERIMENT_LED_OTA_CACHE_SAFE) && SBB_EXPERIMENT_LED_OTA_CACHE_SAFE
    /* A fixed worst-frame scale keeps completed pixels steady while the next
     * one breathes, even when the shared current limiter is active. */
    if (mode == BOARD_MODE_UPDATING)
    {
        unsigned pixels = (unsigned)percent * 16 / 100;
        if (pixels < 16)
        {
            ++pixels;
        }
        sum = pixels * (255u * config.brightness / 100u);
    }
#endif
    if (sum * 20 > budget)
    {
        for (unsigned row = 0; row < 16; ++row)
        {
            for (unsigned channel = 0; channel < 3; ++channel)
            {
                led.colors[row][channel] =
                    (uint8_t)((uint32_t)led.colors[row][channel] * budget / (sum * 20));
            }
        }
    }
    led.operation = (uint16_t)(0x8000u | (LOG_SOURCE_LED_MANAGER << 8) | ++led.sequence);
    ErrorCode err = hal_led_strip_write((const uint8_t(*)[3])led.colors,
                                        (Completion){led.queue, led.operation});
    if (err == ERR_OK)
    {
        led.pending = 1;
    }
    return err;
}
