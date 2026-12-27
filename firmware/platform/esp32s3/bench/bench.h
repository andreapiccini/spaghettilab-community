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
typedef struct
{
    const char *name; /**< first word of the line */
    const char *help; /**< one-line help shown by "help" */
    BenchCommand run; /**< command handler */
} BenchEntry;

/** Command table, defined in bench_table.c. */
extern const BenchEntry benchCommands[];
extern const int benchCommandCount;

/* Commands of each ticket (defined in bench_<family>.c). */
ErrorCode benchTime(int argc, char **argv);          /* HAL-03 */
ErrorCode benchReason(int argc, char **argv);        /* HAL-03 */
ErrorCode benchRestart(int argc, char **argv);       /* HAL-03 */
ErrorCode benchWdtStarve(int argc, char **argv);     /* HAL-03 */
ErrorCode benchTimer(int argc, char **argv);         /* HAL-03 */
ErrorCode benchKvSet(int argc, char **argv);         /* HAL-10 */
ErrorCode benchKvGet(int argc, char **argv);         /* HAL-10 */
ErrorCode benchPartWrite(int argc, char **argv);     /* HAL-10 */
ErrorCode benchPartRead(int argc, char **argv);      /* HAL-10 */
ErrorCode benchBootInfo(int argc, char **argv);      /* HAL-10 */
ErrorCode benchRetainedWrite(int argc, char **argv); /* HAL-10 */
ErrorCode benchRetainedRead(int argc, char **argv);  /* HAL-10 */
ErrorCode benchPinRead(int argc, char **argv);       /* HAL-04 */
ErrorCode benchPinWrite(int argc, char **argv);      /* HAL-04 */
ErrorCode benchMv(int argc, char **argv);            /* HAL-04 */
ErrorCode benchStream(int argc, char **argv);        /* HAL-04 */
ErrorCode bench_i2c(int argc, char **argv);          /* HAL-05 */
ErrorCode benchBusReturnTime(int argc, char **argv); /* HAL-05 */
ErrorCode benchPulseSquare(int argc, char **argv);   /* HAL-06 */
ErrorCode benchOnewireReset(int argc, char **argv);  /* HAL-06 */
ErrorCode bench_pwm(int argc, char **argv);          /* HAL-07 */
ErrorCode benchPwmStop(int argc, char **argv);       /* HAL-07 */
ErrorCode benchCapture(int argc, char **argv);       /* HAL-07 */
ErrorCode benchRef(int argc, char **argv);           /* HAL-07 */
ErrorCode benchCanInit(void);                        /* nonblocking receiver startup, HAL-09 */
ErrorCode benchCanSend(int argc, char **argv);       /* HAL-09 */
ErrorCode benchCanCount(int argc, char **argv);      /* HAL-09 */
ErrorCode benchCanState(int argc, char **argv);      /* HAL-09 */
ErrorCode bench_irq(int argc, char **argv);          /* HAL-12 */
ErrorCode benchIrqStats(int argc, char **argv);      /* HAL-12 */
ErrorCode benchLeds(int argc, char **argv);          /* HAL-13 */
ErrorCode benchLedsRainbow(int argc, char **argv);   /* HAL-13 */

/** Read lines from stdin forever and run them. Backlog: FND-07. */
void bench_main(void);

/* ROW-01 */
ErrorCode benchGates(int argc, char **argv);
ErrorCode benchGatesRead(int argc, char **argv);

ErrorCode benchSample(int argc, char **argv); /* MEAS-03 */
