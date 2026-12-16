/**
 * @file bench.h
 * @brief Bench test firmware: text commands over the USB console.
 *
 * Backlog: FND-07. Built only with the "bench" preset (SBB_BENCH), never in
 * the "board" firmware. Every HAL ticket adds its own commands to
 * bench_table.c.
 */
#pragma once

#include "error_code.h"

/** A bench command: returns ERR_OK or an error code printed as ERR 0x.... */
typedef ErrorCode (*BenchCommand)(int argc, char **argv);

/** One row of the command table. Backlog: FND-07. */
typedef struct {
    const char *name;   /**< first word of the line */
    const char *help;   /**< one-line help shown by "help" */
    BenchCommand run;   /**< command handler */
} BenchEntry;

/** Command table, defined in bench_table.c. */
extern const BenchEntry bench_commands[];
extern const int bench_command_count;

/* Commands of each ticket (defined in bench_<family>.c). */
ErrorCode bench_time(int argc, char **argv);       /* HAL-03 */
ErrorCode bench_reason(int argc, char **argv);     /* HAL-03 */
ErrorCode bench_restart(int argc, char **argv);    /* HAL-03 */
ErrorCode bench_wdt_starve(int argc, char **argv); /* HAL-03 */
ErrorCode bench_timer(int argc, char **argv);      /* HAL-03 */
ErrorCode bench_kv_set(int argc, char **argv);         /* HAL-10 */
ErrorCode bench_kv_get(int argc, char **argv);         /* HAL-10 */
ErrorCode bench_part_write(int argc, char **argv);     /* HAL-10 */
ErrorCode bench_part_read(int argc, char **argv);      /* HAL-10 */
ErrorCode bench_boot_info(int argc, char **argv);      /* HAL-10 */
ErrorCode bench_retained_write(int argc, char **argv); /* HAL-10 */
ErrorCode bench_retained_read(int argc, char **argv);  /* HAL-10 */
ErrorCode bench_pin_read(int argc, char **argv);  /* HAL-04 */
ErrorCode bench_pin_write(int argc, char **argv); /* HAL-04 */
ErrorCode bench_mv(int argc, char **argv);        /* HAL-04 */
ErrorCode bench_stream(int argc, char **argv);    /* HAL-04 */
ErrorCode bench_i2c(int argc, char **argv);             /* HAL-05 */
ErrorCode bench_bus_return_time(int argc, char **argv); /* HAL-05 */
ErrorCode bench_pulse_square(int argc, char **argv);  /* HAL-06 */
ErrorCode bench_onewire_reset(int argc, char **argv); /* HAL-06 */
ErrorCode bench_pwm(int argc, char **argv);      /* HAL-07 */
ErrorCode bench_pwm_stop(int argc, char **argv); /* HAL-07 */
ErrorCode bench_capture(int argc, char **argv);  /* HAL-07 */
ErrorCode bench_ref(int argc, char **argv);      /* HAL-07 */
ErrorCode bench_can_init(void); /* nonblocking receiver startup, HAL-09 */
ErrorCode bench_can_send(int argc, char **argv);  /* HAL-09 */
ErrorCode bench_can_count(int argc, char **argv); /* HAL-09 */
ErrorCode bench_can_state(int argc, char **argv); /* HAL-09 */
ErrorCode bench_irq(int argc, char **argv);       /* HAL-12 */
ErrorCode bench_irq_stats(int argc, char **argv); /* HAL-12 */
ErrorCode bench_leds(int argc, char **argv);      /* HAL-13 */
ErrorCode bench_leds_rainbow(int argc, char **argv); /* HAL-13 */

/** Read lines from stdin forever and run them. Backlog: FND-07. */
void bench_main(void);

/* ROW-01 */
ErrorCode bench_gates(int argc, char **argv);
ErrorCode bench_gates_read(int argc, char **argv);

ErrorCode bench_sample(int argc,char **argv); /* MEAS-03 */
