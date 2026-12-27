/**
 * @file bench_table.c
 * @brief Bench command table. Backlog: FND-07; each HAL ticket adds rows.
 */
#include "bench.h"

/* Backlog: FND-07. Answers OK. */
static ErrorCode cmdHello(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return ERR_OK;
}

const BenchEntry benchCommands[] = {
    {"gates", "gates R vcc/gnd/hiz (ROW-01)", benchGates},
    {"gates_read", "gates_read R (ROW-01)", benchGatesRead},
    {"hello", "answer OK (FND-07)", cmdHello},
    {"time", "time over 1 s (HAL-03)", benchTime},
    {"reason", "last reset reason (HAL-03)", benchReason},
    {"restart", "restart the board (HAL-03)", benchRestart},
    {"wdt_starve", "start the watchdog and never feed it (HAL-03)", benchWdtStarve},
    {"timer", "timer N: 1 ms ticks for N seconds (HAL-03)", benchTimer},
    {"kv_set", "kv_set KEY VAL (HAL-10)", benchKvSet},
    {"kv_get", "kv_get KEY (HAL-10)", benchKvGet},
    {"part_write", "part_write P OFF TEXT (HAL-10)", benchPartWrite},
    {"part_read", "part_read P OFF N (HAL-10)", benchPartRead},
    {"boot_info", "running slot and trial state (HAL-10)", benchBootInfo},
    {"retained_write", "retained_write TEXT (HAL-10)", benchRetainedWrite},
    {"retained_read", "print the retained text (HAL-10)", benchRetainedRead},
    {"pin_read", "pin_read R (HAL-04)", benchPinRead},
    {"pin_write", "pin_write R L (HAL-04)", benchPinWrite},
    {"mv", "mv R: row voltage (HAL-04)", benchMv},
    {"sample", "sample MASK ANALOG HZ N: uniform acquisition (MEAS-03)", benchSample},
    {"stream", "stream R HZ N: samples and mean (HAL-04)", benchStream},
    {"i2c", "i2c B ADDR REG N (HAL-05)", bench_i2c},
    {"bus_return_time", "time to return during a transaction (HAL-05)", benchBusReturnTime},
    {"pulse_square", "pulse_square R N US (HAL-06)", benchPulseSquare},
    {"onewire_reset", "onewire_reset R: reset and presence (HAL-06)", benchOnewireReset},
    {"pwm", "pwm R HZ PERMILLE (HAL-07)", bench_pwm},
    {"pwm_stop", "pwm_stop R (HAL-07)", benchPwmStop},
    {"capture", "capture R MS: number of edges (HAL-07)", benchCapture},
    {"ref", "ref MV: generator reference voltage (HAL-07)", benchRef},
    {"can_send", "can_send N (HAL-09)", benchCanSend},
    {"can_count", "frames received (HAL-09)", benchCanCount},
    {"can_state", "CAN controller state (HAL-09)", benchCanState},
    {"irq", "irq R: print row R interrupts for 10 s (HAL-12)", bench_irq},
    {"irq_stats", "lost events and longest immediate part (HAL-12)", benchIrqStats},
    {"leds", "leds R G B: all LEDs one color (HAL-13)", benchLeds},
    {"leds_rainbow", "leds_rainbow S: moving rainbow, CPU load (HAL-13)", benchLedsRainbow},
    {"starve", "trigger the watchdog (HAL-10, same as wdt_starve)", benchWdtStarve},
};

const int benchCommandCount = (int)(sizeof benchCommands / sizeof benchCommands[0]);
