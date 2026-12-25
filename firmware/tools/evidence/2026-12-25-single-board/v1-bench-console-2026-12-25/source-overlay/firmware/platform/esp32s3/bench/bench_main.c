/* strtok_r is POSIX, not ISO C11. Request its declaration on strict hosts. */
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
/**
 * @file bench_main.c
 * @brief Bench command loop. Backlog: FND-07.
 *
 * Prints "bench ready", then for each line read from stdin: split into at
 * most 8 words, look up the first one in bench_commands[], run it and print
 * "OK" or "ERR 0x<code>"; unknown word -> "ERR unknown"; "help" lists the
 * commands.
 */
#include "bench.h"
#include "error_codes.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdio.h>
#include <string.h>

#define BENCH_MAX_WORDS 8
#define BENCH_LINE_LEN 128

/* Split the line in place into words separated by spaces/tabs. */
static int bench_split(char *line, char **argv)
{
    int argc = 0;
    char *save = NULL;
    for (char *word = strtok_r(line, " \t\r\n", &save);
         word != NULL;
         word = strtok_r(NULL, " \t\r\n", &save)) {
        if(argc==BENCH_MAX_WORDS)return -1;
        argv[argc++] = word;
    }
    return argc;
}

static void bench_help(void)
{
    printf("help - list the commands\n");
    for (int i = 0; i < bench_command_count; i++) {
        printf("%s - %s\n", bench_commands[i].name, bench_commands[i].help);
    }
}

/* A complete, bounded physical line is the dispatch unit. */
static void bench_dispatch(char *line)
{
    char *argv[BENCH_MAX_WORDS];
    int argc=bench_split(line,argv);
    if(!argc)return;
    if(argc<0) {printf("ERR 0x%04X\n",(unsigned)HAL_INVALID_PARAM);return;}
    if(strcmp(argv[0],"help")==0) {
        if(argc!=1) {printf("ERR 0x%04X\n",(unsigned)HAL_INVALID_PARAM);return;}
        bench_help();printf("OK\n");return;
    }
    const BenchEntry *entry=NULL;
    for(int i=0;i<bench_command_count;++i)
        if(strcmp(argv[0],bench_commands[i].name)==0) {entry=&bench_commands[i];break;}
    if(!entry) {printf("ERR unknown\n");return;}
    ErrorCode err=entry->run(argc,argv);
    if(err==ERR_OK)printf("OK\n");
    else printf("ERR 0x%04X\n",(unsigned)err);
}
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
#include "hal_pulse.h"
#endif
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
#include "hal_sampler.h"
#endif
void bench_main(void)
{
    /* The USB console may not be recognized as an interactive tty after an
     * OTA switch. Do not retain readiness/errors or command input in libc
     * buffers: the unconfirmed bench has a bounded boot-trial lifetime. */
    (void)setvbuf(stdout,NULL,_IONBF,0);
    (void)setvbuf(stdin,NULL,_IONBF,0);
    char line[BENCH_LINE_LEN];unsigned used=0;int invalid=0;
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    ErrorCode storage=hal_pulse_storage_init();
    if(storage!=ERR_OK){printf("pulse storage init failed 0x%04X\n",(unsigned)storage);return;}
#endif
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
    ErrorCode sampler_storage=hal_sampler_storage_init();
    if(sampler_storage!=ERR_OK){printf("sampler storage init failed 0x%04X\n",(unsigned)sampler_storage);return;}
#endif
    (void)bench_can_init();
    printf("bench ready\n");
    for(;;) {
        int c=fgetc(stdin);
        if(c==EOF) {
            /* USB VFS may report temporarily unavailable data mid-line. Keep
             * the prefix, but never execute it before CR/LF; yield while idle. */
            clearerr(stdin);vTaskDelay(1);continue;
        }
        if(c=='\r' || c=='\n') {
            if(invalid)printf("ERR 0x%04X\n",(unsigned)HAL_INVALID_PARAM);
            else {line[used]=0;bench_dispatch(line);}
            used=0;invalid=0;continue;
        }
        if(!c)invalid=1; /* A C-string command cannot contain a NUL byte. */
        if(invalid)continue;
        if(used==sizeof line-1) {invalid=1;continue;}
        line[used++]=(char)c;
    }
}
