/** DRV-01: actual bytecode through Flow upload/trial and simulated registers. */
#include <string.h>
#include <math.h>
#include "unity.h"
#include "test_support.h"
#include "program_manager.h"
#include "entry.h"
#include "sim_control.h"
#include "interpreter.h"
#include "internal_bus.h"
#include "message_codec.h"
#include "sha256.h"
#include "crc32.h"
#include "error_codes.h"
#include "system_tables.h"
#include "device_registry.h"
#include "tmp102_app_sbp.h"
extern const DeviceDescription sbb_demo_topology[];
static sbb_Frame tx;
static sbb_Frame rx;
static unsigned valueCount;
static float flowValue;
static uint8_t input[8192];
static unsigned input_len;
static uint32_t request_id;
static uint32_t lastResultId;
static ErrorCode lastResult;

/* PRG-01: no direct loader calls; use the real comm queue and codec. */
static void pump(void)
{
    for (unsigned i = 0; i < 12; i++)
    {
        simStep(CONTEXT_COMM);
    }
    input_len += simUsbTake(input + input_len, sizeof input - input_len);
    unsigned at = 0;

    while (at < input_len)
    {
        unsigned end = at;

        while (end < input_len && input[end])
        {
            end++;
        }
        if (end == input_len)
        {
            break;
        }
        if (end > at)
        {
            uint8_t raw[600];
            uint16_t len;
            TEST_ASSERT_EQUAL(ERR_OK,
                              message_codec_unframe(input + at, end - at, raw, sizeof raw, &len));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &rx));
            if (rx.which_body == sbb_Frame_values_tag)
            {
                for (unsigned i = 0; i < rx.body.values.items_count; ++i)
                {
                    sbb_Value *v = &rx.body.values.items[i];
                    if (v->network == 0x200 && v->which_data == sbb_Value_real_value_tag)
                    {
                        ++valueCount;
                        flowValue = v->data.real_value;
                    }
                }
            }
            if (rx.which_body == sbb_Frame_result_tag)
            {
                lastResultId = rx.request_id;
                lastResult = (ErrorCode)rx.body.result.error;
            }
        }
        at = end + 1;
    }
    memmove(input, input + at, input_len - at);
    input_len -= at;
}

static void send(void)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t len;
    uint16_t framed;
    tx.request_id = ++request_id;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, len, wire, sizeof wire, &framed));
    simUsbInject(wire, framed);
    pump();
}

static void hello(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
}

/* Healthy-board fixture: actual word registers used by power and alert setup. */
static uint8_t powerRegs[16];

static void boardSensor(void)
{
    memset(powerRegs, 0, sizeof powerRegs);
    powerRegs[4] = 0x0a;
    powerRegs[5] = 0x50;
    powerRegs[8] = 6;
    powerRegs[9] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK,
                      simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs));
}

static void startFirmware(void)
{
    boardSensor();
    simAddBackboneExpanders();
    firmware_start();

    /* Run actual acquisition before permitting the first loader write. */
    for (unsigned step = 0; step < 20; ++step)
    {
        simAdvanceUs(1000);
        simStep(CONTEXT_SAFETY);
        simStep(CONTEXT_COMM);
    }
}

void setUp(void)
{
    test_reset_all();
    input_len = request_id = lastResultId = 0;
    lastResult = 0xffff;
    startFirmware();
    hello();
}

void tearDown(void)
{
}

static void begin(const uint8_t *bytes, unsigned size, int badSha)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = size;
    tx.body.load_begin.isa_major = 1;
    tx.body.load_begin.api_level = 1;
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, bytes, size);
    sha256_final(&sha, tx.body.load_begin.sha256);
    if (badSha)
    {
        tx.body.load_begin.sha256[0] ^= 1;
    }
    strcpy(tx.body.load_begin.name, "acceptance");
    send();
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
}

static void load(const uint8_t *bytes, unsigned size, int badSha)
{
    begin(bytes, size, badSha);

    for (unsigned off = 0; off < size; off += 512)
    {
        unsigned len = size - off;
        if (len > 512)
        {
            len = 512;
        }
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_load_chunk_tag;
        tx.body.load_chunk.index = off / 512;
        tx.body.load_chunk.data.size = len;
        memcpy(tx.body.load_chunk.data.bytes, bytes + off, len);
        tx.body.load_chunk.crc32 = crc32_update(0, bytes + off, len);
        send();
        TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_load_end_tag;
    send();
}

static uint32_t start(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_start_tag;
    send();
    return request_id;
}

static void drive(unsigned us)
{
    for (unsigned elapsed = 0; elapsed < us; elapsed += 1000)
    {
        simAdvanceUs(1000);

        for (unsigned n = 0; n < 8; ++n)
        {
            simStep(CONTEXT_SAFETY);
            simStep(CONTEXT_RUNTIME);
        }
        pump();
        if ((elapsed + 1000) % 1000000 == 0)
        {
            memset(&tx, 0, sizeof tx);
            tx.which_body = sbb_Frame_ping_tag;
            send();
        }
    }
}

static uint8_t sensor[8];

static void temperature(uint16_t raw)
{
    sensor[0] = (uint8_t)(raw >> 8);
    sensor[1] = (uint8_t)raw;
}

static void assertValue(uint16_t network, float expected)
{
    uint8_t bytes[8];
    uint8_t len;
    uint64_t when;
    Quality quality;
    float value;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(network, bytes, &len, &when, &quality));
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    TEST_ASSERT_EQUAL(4, len);
    memcpy(&value, bytes, 4);
    TEST_ASSERT_FLOAT_WITHIN(0.00001f, expected, value);
}

void test_temperature_conversion_application_and_unplug(void)
{
    memset(sensor, 0, sizeof sensor);
    temperature(0x1900);
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cWordDevice(BUS_I2C_USER, 0x48, sensor, sizeof sensor));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(sbb_demo_topology, 1, 42));
    uint32_t position = 0;
    ErrorCode verified = program_manager_verify(tmp102_app_sbp, sizeof tmp102_app_sbp, &position);
    if (verified)
    {
        printf("verify error %u at %u\n", verified, position);
    }
    TEST_ASSERT_EQUAL(ERR_OK, verified);
    load(tmp102_app_sbp, sizeof tmp102_app_sbp, 0);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    uint32_t id = start();
    drive(5200000);
    TEST_ASSERT_EQUAL(id, lastResultId);
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_subscribe_tag;
    tx.body.subscribe.network = 0x200;
    tx.body.subscribe.max_rate_hz = 10;
    tx.body.subscribe.threshold = NAN;
    send();
    TEST_ASSERT_EQUAL(ERR_OK, lastResult);
    valueCount = 0;
    drive(600000);
    TEST_ASSERT_GREATER_THAN(0, valueCount);
    TEST_ASSERT_FLOAT_WITHIN(0.00001f, 25, flowValue);
    TEST_ASSERT_EQUAL_HEX8(0x60, sensor[2]);
    TEST_ASSERT_EQUAL_HEX8(0xc0, sensor[3]);
    assertValue(0x200, 25);
    assertValue(0x201, 25);
    const uint16_t raw[] = {
        0xf5e0,
        0x0010,
        0xfff0,
        0x7ff0,
        0x8000,
    };
    const float expected[] = {
        -10.125f,
        0.0625f,
        -0.0625f,
        127.9375f,
        -128,
    };

    for (unsigned i = 0; i < 5; ++i)
    {
        temperature(raw[i]);
        drive(400000);
        assertValue(0x200, expected[i]);
        assertValue(0x201, expected[i]);
    }
    uint8_t bytes[8];
    uint8_t len;
    uint64_t before;
    uint64_t after;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &before, &quality);
    TEST_ASSERT_EQUAL(ERR_OK, simRemoveI2cDevice(BUS_I2C_USER, 0x48));
    drive(2000000);
    DeviceEntry e;
    device_registry_entry(0, &e);
    TEST_ASSERT_EQUAL(DEVICE_ERROR, e.state);
    TEST_ASSERT_EQUAL(3, e.retries);
    internal_bus_read(0x200, bytes, &len, &after, &quality);
    TEST_ASSERT_EQUAL(before, after);
    TEST_ASSERT_NOT_EQUAL(QUALITY_GOOD, quality);
    temperature(0x1900);
    simAddI2cWordDevice(BUS_I2C_USER, 0x48, sensor, sizeof sensor);
    drive(1000000);
    device_registry_entry(0, &e);
    TEST_ASSERT_EQUAL(DEVICE_READY, e.state);
    TEST_ASSERT_EQUAL(0, e.retries);
    assertValue(0x200, 25);
    assertValue(0x201, 25);
}

void test_embedded_fixture_uses_driver_binding_path(void)
{
    test_reset_all();
    input_len = request_id = lastResultId = 0;
    boardSensor();
    memset(sensor, 0, sizeof sensor);
    temperature(0x1900);
    simAddI2cWordDevice(BUS_I2C_USER, 0x48, sensor, sizeof sensor);
    simAddBackboneExpanders();
    firmware_start_fixture(tmp102_app_sbp, sizeof tmp102_app_sbp, sbb_demo_topology, 1, 42);
    hello();
    drive(1000000);
    assertValue(0x200, 25);
    assertValue(0x201, 25);
    DeviceEntry e;
    device_registry_entry(0, &e);
    TEST_ASSERT_EQUAL(DEVICE_READY, e.state);
    TEST_ASSERT_EQUAL(1, e.instance);
}
