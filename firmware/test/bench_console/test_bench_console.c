/** Actual loop/table with transient stdio gaps and physical line boundaries. */
#define _POSIX_C_SOURCE 200809L
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "unity.h"
#include "bench.h"
#include "error_codes.h"
#include "freertos/task.h"
static int input[4096];
static unsigned length;
static unsigned cursor;
static unsigned eofLatched;
static unsigned drained;
static unsigned lastTerminated;
static unsigned callbacks;
static unsigned earlyCalls;
static unsigned startups;
static unsigned idleTicks;
static unsigned wrongStream;
static int seenArgc;
static char seenName[64];
static char seenArgs[8][128];
static char output[16384];
static ErrorCode commandError;
static ErrorCode startError;
static jmp_buf finished;

void setUp(void)
{
    length = cursor = eofLatched = drained = lastTerminated = callbacks = earlyCalls = startups =
        idleTicks = wrongStream = 0;
    seenArgc = 0;
    memset(output, 0, sizeof output);
    commandError = startError = ERR_OK;
}

void tearDown(void)
{
}

static void add(const char *text)
{
    while (*text)
    {
        input[length++] = (unsigned char)*text++;
    }
}

static int pull(void)
{
    if (eofLatched)
    {
        return EOF;
    }
    if (cursor == length)
    {
        drained = 1;
        eofLatched = 1;
        return EOF;
    }
    int c = input[cursor++];
    if (c == EOF)
    {
        eofLatched = 1;
        return EOF;
    }
    lastTerminated = c == '\r' || c == '\n';
    return c;
}

int fixture_fgetc(FILE *stream)
{
    if (stream != stdin)
    {
        wrongStream = 1;
    }
    return pull();
}

char *fixture_fgets(char *line, int size, FILE *stream)
{
    if (stream != stdin)
    {
        wrongStream = 1;
    }
    int n = 0;
    int c;

    while (n < size - 1 && (c = pull()) != EOF)
    {
        line[n++] = (char)c;
        if (c == '\n')
        {
            break;
        }
    }
    if (!n)
    {
        return NULL;
    }
    line[n] = 0;
    return line;
}

void fixture_clearerr(FILE *stream)
{
    if (stream != stdin)
    {
        wrongStream = 1;
    }
    if (drained)
    {
        longjmp(finished, 1);
    }
    eofLatched = 0;
}

void vTaskDelay(TickType_t ticks)
{
    idleTicks += ticks;
}

ErrorCode benchCanInit(void)
{
    ++startups;
    return startError;
}

ErrorCode fixture_command(const char *name, int argc, char **argv)
{
    ++callbacks;
    if (!lastTerminated)
    {
        ++earlyCalls;
    }
    seenArgc = argc;
    snprintf(seenName, sizeof seenName, "%s", name);

    for (int i = 0; i < argc && i < 8; ++i)
    {
        snprintf(seenArgs[i], sizeof seenArgs[i], "%s", argv[i]);
    }
    return commandError;
}

static void run(void)
{
    FILE *capture = tmpfile();
    TEST_ASSERT_NOT_NULL(capture);
    int saved = dup(STDOUT_FILENO);
    TEST_ASSERT_GREATER_OR_EQUAL(0, saved);
    fflush(stdout);
    dup2(fileno(capture), STDOUT_FILENO);
    if (!setjmp(finished))
    {
        bench_main();
    }
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    rewind(capture);
    fread(output, 1, sizeof output - 1, capture);
    fclose(capture);
    TEST_ASSERT_EQUAL(1, startups);
    TEST_ASSERT_FALSE(wrongStream);
}

static void test_required_hello_unknown_and_empty_lines(void)
{
    add("\r\n\t \nhello\r\npippo\n");
    run();
    TEST_ASSERT_EQUAL_STRING("bench ready\nOK\nERR unknown\n", output);
    TEST_ASSERT_EQUAL(0, callbacks);
}

static void test_actual_table_routes_arguments_and_reports_error(void)
{
    commandError = HAL_IO;
    add("i2c\t1 0x40 0xff 2\nhello\n");
    run();
    TEST_ASSERT_EQUAL(1, callbacks);
    TEST_ASSERT_EQUAL_STRING("bench_i2c", seenName);
    TEST_ASSERT_EQUAL(5, seenArgc);
    TEST_ASSERT_EQUAL_STRING("0x40", seenArgs[2]);
    TEST_ASSERT_EQUAL_STRING("2", seenArgs[4]);
    TEST_ASSERT_EQUAL_STRING("bench ready\nERR 0x0F08\nOK\n", output);
    TEST_ASSERT_EQUAL(0, earlyCalls);
}

static void test_transient_gap_preserves_prefix_without_dispatching_it(void)
{
    add("i2c 1 2");
    input[length++] = EOF;
    add(" 3 4\n");
    run();
    TEST_ASSERT_EQUAL(1, callbacks);
    TEST_ASSERT_EQUAL(5, seenArgc);
    TEST_ASSERT_EQUAL(0, earlyCalls);
    TEST_ASSERT_EQUAL(1, idleTicks);
    TEST_ASSERT_EQUAL_STRING("bench ready\nOK\n", output);
}

static void test_unterminated_input_is_not_a_command(void)
{
    add("i2c 1 2 3 4");
    run();
    TEST_ASSERT_EQUAL(0, callbacks);
    TEST_ASSERT_EQUAL_STRING("bench ready\n", output);
}

static void test_overlong_line_discards_its_command_suffix_then_recovers(void)
{
    add("i2c");

    for (unsigned i = 3; i < 127; ++i)
    {
        input[length++] = ' ';
    }
    add("hello\nhello\n");
    run();
    TEST_ASSERT_EQUAL(0, callbacks);
    TEST_ASSERT_EQUAL_STRING("bench ready\nERR 0x0F05\nOK\n", output);
}

static void test_maximum_complete_line_and_eight_words_are_preserved(void)
{
    add("i2c");

    for (unsigned i = 3; i < 127; ++i)
    {
        input[length++] = ' ';
    }
    add("\ni2c 1 2 3 4 5 6 7\n");
    run();
    TEST_ASSERT_EQUAL(2, callbacks);
    TEST_ASSERT_EQUAL(8, seenArgc);
    TEST_ASSERT_EQUAL_STRING("7", seenArgs[7]);
    TEST_ASSERT_EQUAL(0, earlyCalls);
    TEST_ASSERT_EQUAL_STRING("bench ready\nOK\nOK\n", output);
}

static void test_excess_words_are_rejected_without_truncating_arguments(void)
{
    add("i2c 1 2 3 4 5 6 7 8\nhello\n");
    run();
    TEST_ASSERT_EQUAL(0, callbacks);
    TEST_ASSERT_EQUAL_STRING("bench ready\nERR 0x0F05\nOK\n", output);
}

static void test_nul_invalidates_whole_physical_line(void)
{
    add("i2c");
    input[length++] = 0;
    add(" 1 2 3 4\nhello\n");
    run();
    TEST_ASSERT_EQUAL(0, callbacks);
    TEST_ASSERT_EQUAL_STRING("bench ready\nERR 0x0F05\nOK\n", output);
}

static void test_help_lists_actual_table_without_calling_commands(void)
{
    add("help\n");
    run();
    TEST_ASSERT_NOT_NULL(strstr(output, "help - list the commands\n"));

    for (int i = 0; i < benchCommandCount; ++i)
    {
        char row[256];
        snprintf(row, sizeof row, "%s - %s\n", benchCommands[i].name, benchCommands[i].help);
        TEST_ASSERT_NOT_NULL(strstr(output, row));
    }
    TEST_ASSERT_EQUAL(0, callbacks);
    TEST_ASSERT_EQUAL_STRING("OK\n", output + strlen(output) - 3);
}

static void test_help_arguments_and_can_start_failure_leave_console_usable(void)
{
    startError = SYS_OUT_OF_MEMORY;
    add("help extra\nhello\n");
    run();
    TEST_ASSERT_EQUAL_STRING("bench ready\nERR 0x0F05\nOK\n", output);
    TEST_ASSERT_EQUAL(0, callbacks);
}

int main(int argc, char **argv)
{
    (void)argv;
    UNITY_BEGIN();
    if (argc > 1)
    {
        RUN_TEST(test_transient_gap_preserves_prefix_without_dispatching_it);
        RUN_TEST(test_overlong_line_discards_its_command_suffix_then_recovers);
        RUN_TEST(test_excess_words_are_rejected_without_truncating_arguments);
        return UNITY_END();
    }
    RUN_TEST(test_required_hello_unknown_and_empty_lines);
    RUN_TEST(test_actual_table_routes_arguments_and_reports_error);
    RUN_TEST(test_transient_gap_preserves_prefix_without_dispatching_it);
    RUN_TEST(test_unterminated_input_is_not_a_command);
    RUN_TEST(test_overlong_line_discards_its_command_suffix_then_recovers);
    RUN_TEST(test_maximum_complete_line_and_eight_words_are_preserved);
    RUN_TEST(test_excess_words_are_rejected_without_truncating_arguments);
    RUN_TEST(test_nul_invalidates_whole_physical_line);
    RUN_TEST(test_help_lists_actual_table_without_calling_commands);
    RUN_TEST(test_help_arguments_and_can_start_failure_leave_console_usable);
    return UNITY_END();
}
