/**
 * @file hal_bus_sim.c
 * @brief Simulated HAL "bus": fake devices made of registers. Backlog: HAL-02.
 *
 * The first byte written is the register number, the following bytes are
 * written from there; a read reads from there. A transaction takes 100 us.
 * Only I2C has address ACKs. SPI models an idle-high input without a peer;
 * UART ignores address and times out on absent input. Configured peers use
 * the same register abstraction, not a physical wire/protocol simulation.
 */
#include <string.h>
#include <stdatomic.h>

#include "error_codes.h"
#include "hal_bus.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "sim_private.h"

#define BUS_COUNT 4
#define DEVICES_PER_BUS 128 /* external device models, not target MCU handles */
#define BUS_OP_US 100
#define UART_RX_TIMEOUT_US 50000

typedef struct {
    uint8_t used;
    uint16_t address;
    uint8_t *registers;
    uint16_t size;
    uint8_t stride;
} SimDevice;

typedef struct {
    uint8_t used;
    SimDevice *device;
    uint8_t *rx;
    uint16_t rx_len;
    uint16_t start;
    HalBusRegisterPair *pair;
    uint64_t pair_start,pair_end;
    uint8_t pair_valid;
} BusJob;

static SimDevice devices[BUS_COUNT][DEVICES_PER_BUS];
static uint32_t latency[BUS_COUNT];
static ErrorCode i2c_result[2][128];
/* Each accepted operation owns its descriptor until completion. */
static BusJob jobs[64];
static atomic_flag jobs_lock = ATOMIC_FLAG_INIT;
static void lock_jobs(void) { while (atomic_flag_test_and_set_explicit(&jobs_lock, memory_order_acquire)) {} }
static void unlock_jobs(void) { atomic_flag_clear_explicit(&jobs_lock, memory_order_release); }

void sim_bus_reset(void)
{
    memset(devices, 0, sizeof devices);
    memset(latency,0,sizeof latency);
    memset(i2c_result,0,sizeof i2c_result);
    memset(jobs, 0, sizeof jobs);
}

ErrorCode sim_add_i2c_device(BusId bus, uint16_t address, uint8_t *registers,
                             uint16_t size)
{
    if ((unsigned)bus >= BUS_COUNT || registers == NULL || size == 0 ||
        ((bus==BUS_I2C_INTERNAL||bus==BUS_I2C_USER)&&address>0x7f) ||
        (bus==BUS_SPI_EXP && address!=0)) {
        return HAL_INVALID_PARAM;
    }
    if (bus==BUS_UART_EXP) {
        address=0;
        for (unsigned i=0;i<DEVICES_PER_BUS;++i)
            if (devices[bus][i].used) return HAL_BUSY;
    }
    for (unsigned i = 0; i < DEVICES_PER_BUS; i++) {
        if (!devices[bus][i].used) {
            devices[bus][i] = (SimDevice){1, address, registers, size, 1};
            return ERR_OK;
        }
    }
    return HAL_BUSY;
}

/* PWR-01: devices such as INA226 address 16-bit registers, not bytes. */
ErrorCode sim_add_i2c_word_device(BusId bus, uint16_t address, uint8_t *registers,
                                 uint16_t size)
{
    if (bus==BUS_UART_EXP) address=0;
    ErrorCode err = sim_add_i2c_device(bus, address, registers, size);
    if (err == ERR_OK) {
        for (unsigned i = 0; i < DEVICES_PER_BUS; ++i)
            if (devices[bus][i].used && devices[bus][i].address == address)
                devices[bus][i].stride = 2;
    }
    return err;
}

static void bus_finish(void *arg)
{
    lock_jobs();
    BusJob *job = arg;
    if(job->pair) {
        job->pair->started_us=job->pair_start;
        job->pair->completed_us=job->pair_end;
        if(job->pair_valid)for(unsigned j=0;j<2;++j)for(unsigned i=0;i<2;++i) {
            uint32_t reg=(uint32_t)job->pair->registers[j]*job->device->stride+i;
            job->pair->data[j*2+i]=reg<job->device->size?job->device->registers[reg]:0xff;
        }
        job->used=0;unlock_jobs();return;
    }
    for (uint16_t i = 0; i < job->rx_len; i++) {
        uint32_t reg = (uint32_t)job->start + i;
        job->rx[i] = job->device && reg < job->device->size ? job->device->registers[reg] : 0xFF;
    }
    job->used = 0;
    unlock_jobs();
}

/* Backlog: HAL-02. */
static ErrorCode transfer_locked(BusId bus, uint16_t address, const uint8_t *tx,
                           uint16_t tx_len, uint8_t *rx, uint16_t rx_len,
                           Completion done)
{
    if ((unsigned)bus >= BUS_COUNT) {
        return HAL_UNKNOWN_ID;
    }
    if ((tx_len > 0 && tx == NULL) || (rx_len > 0 && rx == NULL) ||
        (!tx_len&&!rx_len) || ((bus==BUS_I2C_INTERNAL||bus==BUS_I2C_USER)&&address>0x7f)) {
        return HAL_INVALID_PARAM;
    }
    if (bus==BUS_SPI_EXP && address!=0)
        return sim_op_schedule(done,latency[bus]?latency[bus]:BUS_OP_US,HAL_INVALID_PARAM,0,NULL,NULL);
    if (bus==BUS_UART_EXP) address=0;
    if((bus==BUS_I2C_INTERNAL || bus==BUS_I2C_USER) && i2c_result[bus==BUS_I2C_USER][address])
        return sim_op_schedule(done,latency[bus]?latency[bus]:BUS_OP_US,
            i2c_result[bus==BUS_I2C_USER][address],0,NULL,NULL);
    SimDevice *device = NULL;
    for (unsigned i = 0; i < DEVICES_PER_BUS; i++) {
        if (devices[bus][i].used && devices[bus][i].address == address) {
            device = &devices[bus][i];
        }
    }
    if (device == NULL && bus!=BUS_SPI_EXP) {
        ErrorCode status=bus==BUS_UART_EXP ? (rx_len?HAL_TIMEOUT:ERR_OK) : HAL_NO_ACK;
        uint32_t duration=bus==BUS_UART_EXP && rx_len ? UART_RX_TIMEOUT_US : BUS_OP_US;
        return sim_op_schedule(done,latency[bus]?latency[bus]:duration,status,0,NULL,NULL);
    }
    BusJob *job = NULL;
    for (unsigned i = 0; i < 64; ++i) if (!jobs[i].used) { job = &jobs[i]; break; }
    if (!job) return HAL_BUSY;
    uint16_t reg = tx_len > 0 && device ? tx[0] * device->stride : 0;
    *job = (BusJob){.used=1,.device=device,.rx=rx,.rx_len=rx_len,.start=reg};
    ErrorCode err = sim_op_schedule(done, latency[bus]?latency[bus]:BUS_OP_US, ERR_OK, rx_len, bus_finish, job);
    if (err != ERR_OK) { job->used = 0; return err; }
    for (uint16_t i = 1; device && i < tx_len; i++) {
        uint32_t r = (uint32_t)reg + i - 1;
        if (r < device->size) {
            device->registers[r] = tx[i];
        }
    }
    return ERR_OK;
}

/* HAL-02/PWR-01: protect descriptors shared with the POSIX completion thread. */
ErrorCode hal_bus_transfer(BusId bus, uint16_t address, const uint8_t *tx,
                           uint16_t tx_len, uint8_t *rx, uint16_t rx_len,
                           Completion done)
{
    lock_jobs();
    ErrorCode err = transfer_locked(bus,address,tx,tx_len,rx,rx_len,done);
    unlock_jobs();
    return err;
}

ErrorCode hal_bus_probe(BusId bus,uint16_t address,Completion done)
{
    if((unsigned)bus>=BUS_COUNT)return HAL_UNKNOWN_ID;
    if((bus!=BUS_I2C_INTERNAL && bus!=BUS_I2C_USER) || address>0x7f)
        return HAL_INVALID_PARAM;
    lock_jobs();
    ErrorCode result=i2c_result[bus==BUS_I2C_USER][address];
    if(!result) {
        result=HAL_NO_ACK;
        for(unsigned i=0;i<DEVICES_PER_BUS;++i)
            if(devices[bus][i].used && devices[bus][i].address==address) {result=ERR_OK;break;}
    }
    ErrorCode err=sim_op_schedule(done,latency[bus]?latency[bus]:BUS_OP_US,result,0,NULL,NULL);
    unlock_jobs();return err;
}

ErrorCode hal_bus_read_register_pair(BusId bus,uint16_t address,
                                    HalBusRegisterPair *pair,Completion done)
{
    if((bus!=BUS_I2C_INTERNAL && bus!=BUS_I2C_USER) || address>0x7f ||
       !pair || !pair->max_span_us || !done.queue)return HAL_INVALID_PARAM;
    lock_jobs();BusJob *job=NULL;SimDevice *device=NULL;
    for(unsigned i=0;i<64;++i)if(!jobs[i].used){job=&jobs[i];break;}
    if(!job){unlock_jobs();return HAL_BUSY;}
    for(unsigned i=0;i<DEVICES_PER_BUS;++i)
        if(devices[bus][i].used && devices[bus][i].address==address)device=&devices[bus][i];
    ErrorCode status=i2c_result[bus==BUS_I2C_USER][address];
    if(status==ERR_OK && !device)status=HAL_NO_ACK;
    uint32_t one=latency[bus]?latency[bus]:BUS_OP_US;
    if(one>UINT32_MAX/2u){unlock_jobs();return HAL_INVALID_PARAM;}
    uint32_t duration=status==ERR_OK?one*2u:one;
    if(status==ERR_OK && duration>pair->max_span_us)status=HAL_TIMEOUT;
    uint64_t started=hal_time_us();
    *job=(BusJob){.used=1,.device=device,.pair=pair,.pair_start=started,
        .pair_end=started+duration,.pair_valid=status==ERR_OK};
    ErrorCode err=sim_op_schedule(done,duration,status,status==ERR_OK?4:0,bus_finish,job);
    if(err!=ERR_OK)job->used=0;
    unlock_jobs();return err;
}

/* PWR-01: unplug a fake sensor between transactions. */
ErrorCode sim_remove_i2c_device(BusId bus, uint16_t address)
{
    if ((unsigned)bus >= BUS_COUNT || (bus==BUS_SPI_EXP && address!=0)) return HAL_INVALID_PARAM;
    if (bus==BUS_UART_EXP) address=0;
    lock_jobs();
    for (unsigned i = 0; i < DEVICES_PER_BUS; ++i) {
        if (devices[bus][i].used && devices[bus][i].address == address) {
            devices[bus][i].used = 0;
            unlock_jobs();
            return ERR_OK;
        }
    }
    unlock_jobs();
    return HAL_NO_ACK;
}

ErrorCode sim_add_backbone_expanders(void)
{
    static uint8_t registers[3][8];
    const uint8_t addresses[]={0x20,0x21,0x22};
    for(unsigned chip=0;chip<3;++chip) {
        uint8_t exists=0;
        for(unsigned i=0;i<DEVICES_PER_BUS;++i)if(devices[BUS_I2C_INTERNAL][i].used && devices[BUS_I2C_INTERNAL][i].address==addresses[chip])exists=1;
        if(exists)continue;
        memset(registers[chip],0xff,sizeof registers[chip]);
        ErrorCode err=sim_add_i2c_device(BUS_I2C_INTERNAL,addresses[chip],registers[chip],sizeof registers[chip]);if(err!=ERR_OK)return err;
    }
    return ERR_OK;
}

ErrorCode sim_set_bus_latency(BusId bus,uint32_t microseconds)
{
    if((unsigned)bus>=BUS_COUNT)return HAL_INVALID_PARAM;
    lock_jobs();latency[bus]=microseconds;unlock_jobs();return ERR_OK;
}

ErrorCode sim_i2c_result(BusId bus,uint16_t address,ErrorCode result)
{
    if((bus!=BUS_I2C_INTERNAL && bus!=BUS_I2C_USER) || address>0x7f)
        return HAL_INVALID_PARAM;
    lock_jobs();i2c_result[bus==BUS_I2C_USER][address]=result;unlock_jobs();
    return ERR_OK;
}
