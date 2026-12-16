/**
 * @file bench_table.c
 * @brief Bench command table. Backlog: FND-07; each HAL ticket adds rows.
 */
#include "bench.h"

/* Backlog: FND-07. Answers OK. */
static ErrorCode cmd_hello(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    return ERR_OK;
}

const BenchEntry bench_commands[] = {
    {"gates", "gates R vcc/gnd/hiz (ROW-01)", bench_gates},
    {"gates_read", "gates_read R (ROW-01)", bench_gates_read},
    {"hello", "answer OK (FND-07)", cmd_hello},
    {"time", "time over 1 s (HAL-03)", bench_time},
    {"reason", "last reset reason (HAL-03)", bench_reason},
    {"restart", "restart the board (HAL-03)", bench_restart},
    {"wdt_starve", "start the watchdog and never feed it (HAL-03)", bench_wdt_starve},
    {"timer", "timer N: 1 ms ticks for N seconds (HAL-03)", bench_timer},
    {"kv_set", "kv_set KEY VAL (HAL-10)", bench_kv_set},
    {"kv_get", "kv_get KEY (HAL-10)", bench_kv_get},
    {"part_write", "part_write P OFF TEXT (HAL-10)", bench_part_write},
    {"part_read", "part_read P OFF N (HAL-10)", bench_part_read},
    {"boot_info", "running slot and trial state (HAL-10)", bench_boot_info},
    {"retained_write", "retained_write TEXT (HAL-10)", bench_retained_write},
    {"retained_read", "print the retained text (HAL-10)", bench_retained_read},
    {"pin_read", "pin_read R (HAL-04)", bench_pin_read},
    {"pin_write", "pin_write R L (HAL-04)", bench_pin_write},
    {"mv", "mv R: row voltage (HAL-04)", bench_mv},
    {"sample", "sample MASK ANALOG HZ N: uniform acquisition (MEAS-03)", bench_sample},
    {"stream", "stream R HZ N: samples and mean (HAL-04)", bench_stream},
    {"i2c", "i2c B ADDR REG N (HAL-05)", bench_i2c},
    {"bus_return_time", "time to return during a transaction (HAL-05)", bench_bus_return_time},
    {"pulse_square", "pulse_square R N US (HAL-06)", bench_pulse_square},
    {"onewire_reset", "onewire_reset R: reset and presence (HAL-06)", bench_onewire_reset},
    {"pwm", "pwm R HZ PERMILLE (HAL-07)", bench_pwm},
    {"pwm_stop", "pwm_stop R (HAL-07)", bench_pwm_stop},
    {"capture", "capture R MS: number of edges (HAL-07)", bench_capture},
    {"ref", "ref MV: generator reference voltage (HAL-07)", bench_ref},
    {"can_send", "can_send N (HAL-09)", bench_can_send},
    {"can_count", "frames received (HAL-09)", bench_can_count},
    {"can_state", "CAN controller state (HAL-09)", bench_can_state},
    {"irq", "irq R: print row R interrupts for 10 s (HAL-12)", bench_irq},
    {"irq_stats", "lost events and longest immediate part (HAL-12)", bench_irq_stats},
    {"leds", "leds R G B: all LEDs one color (HAL-13)", bench_leds},
    {"leds_rainbow", "leds_rainbow S: moving rainbow, CPU load (HAL-13)", bench_leds_rainbow},
    {"starve", "trigger the watchdog (HAL-10, same as wdt_starve)", bench_wdt_starve},
};

const int bench_command_count = (int)(sizeof bench_commands / sizeof bench_commands[0]);
