/**
 * @file hal_comm_sim.c
 * @brief Simulated HAL "comm": USB and CAN as buffers the test reads and
 *        writes. Backlog: HAL-02.
 */
#include <string.h>
#ifdef SBB_SIM_THREADS
#include <pthread.h>
static pthread_mutex_t usb_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t can_mutex = PTHREAD_MUTEX_INITIALIZER;
#define CAN_LOCK() pthread_mutex_lock(&can_mutex)
#define CAN_UNLOCK() pthread_mutex_unlock(&can_mutex)
#define USB_LOCK() pthread_mutex_lock(&usb_mutex)
#define USB_UNLOCK() pthread_mutex_unlock(&usb_mutex)
#else
#define CAN_LOCK() ((void)0)
#define CAN_UNLOCK() ((void)0)
#define USB_LOCK() ((void)0)
#define USB_UNLOCK() ((void)0)
#endif

#include "error_codes.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "sim_private.h"

#define USB_TX_BYTES 8192
#define CAN_TX_FRAMES 64

static uint16_t usb_send_limit;
static HalQueue *usb_queue;
static HalQueue *can_queue;
static uint8_t usb_tx[USB_TX_BYTES];
static uint16_t usb_tx_head, usb_tx_count;
static CanFrame can_tx[CAN_TX_FRAMES];
static struct {uint64_t deadline;uint32_t token;} can_meta[CAN_TX_FRAMES];
#define CAN_TRACKED 16
static struct {uint64_t at;uint32_t token;ErrorCode result;uint8_t done;} tracked[CAN_TRACKED];
static void finish_tx(uint32_t token,ErrorCode result,uint64_t at)
{
    if(!token)return;
    for(unsigned i=0;i<CAN_TRACKED;i++)if(tracked[i].token==token){
        tracked[i].result=result;tracked[i].at=result==ERR_OK?at:0;tracked[i].done=1;return;
    }
}
static uint16_t can_tx_head, can_tx_count;
static CanState can_state;

void sim_comm_reset(void)
{
    usb_send_limit = UINT16_MAX;
    usb_queue = NULL;
    can_queue = NULL;
    usb_tx_head = usb_tx_count = 0;
    can_tx_head = can_tx_count = 0;
    memset(can_meta,0,sizeof can_meta);memset(tracked,0,sizeof tracked);
    can_state = CAN_ACTIVE;
}

/* Backlog: HAL-02. Accepts what fits in the 8 KB transmit buffer. */
ErrorCode hal_usb_send(const uint8_t *data, uint16_t len, uint16_t *accepted)
{
    if (data == NULL && len > 0) {
        return HAL_INVALID_PARAM;
    }
    USB_LOCK();
    uint16_t n = 0;
    while (n < len && n < usb_send_limit && usb_tx_count < USB_TX_BYTES) {
        usb_tx[(usb_tx_head + usb_tx_count) % USB_TX_BYTES] = data[n++];
        usb_tx_count++;
    }
    if (accepted != NULL) {
        *accepted = n;
    }
    USB_UNLOCK();
    return ERR_OK;
}

ErrorCode hal_usb_set_receiver(HalQueue *queue)
{
    usb_queue = queue;
    return ERR_OK;
}

uint16_t sim_usb_take(uint8_t *data, uint16_t max)
{
    USB_LOCK();
    uint16_t n = 0;
    while (n < max && usb_tx_count > 0) {
        data[n++] = usb_tx[usb_tx_head];
        usb_tx_head = (uint16_t)((usb_tx_head + 1) % USB_TX_BYTES);
        usb_tx_count--;
    }
    USB_UNLOCK();
    return n;
}

void sim_usb_connect(uint8_t connected)
{
    if (usb_queue != NULL) {
        UsbEvent ev = {connected ? USB_CONNECTED : USB_DISCONNECTED, 0, {0}};
        (void)hal_queue_send(usb_queue, &ev);
    }
}

/* Backlog: HAL-02. Split into UsbEvent items of at most 64 bytes. */
void sim_usb_inject(const uint8_t *data, uint16_t len)
{
    while (usb_queue != NULL && len > 0) {
        UsbEvent ev = {USB_DATA, 0, {0}};
        ev.len = (uint8_t)(len > sizeof ev.data ? sizeof ev.data : len);
        memcpy(ev.data, data, ev.len);
        (void)hal_queue_send(usb_queue, &ev);
        data += ev.len;
        len = (uint16_t)(len - ev.len);
    }
}

ErrorCode hal_can_send(uint32_t id, const uint8_t *data, uint8_t len)
{return hal_can_send_until(id,data,len,UINT64_MAX,0);}
ErrorCode hal_can_send_until(uint32_t id,const uint8_t *data,uint8_t len,uint64_t deadline,uint32_t token)
{
    if (len > 8 || (data == NULL && len > 0) || id>0x1fffffffu) {
        return HAL_INVALID_PARAM;
    }
    uint64_t now=hal_time_us();if(deadline<=now)return IO_TIMEOUT;
    CAN_LOCK();
    int result_slot=-1;
    if(token)for(unsigned i=0;i<CAN_TRACKED;i++){
        if(tracked[i].token==token){CAN_UNLOCK();return HAL_BUSY;}
        if(!tracked[i].token&&result_slot<0)result_slot=(int)i;
    }
    if(token&&result_slot<0){CAN_UNLOCK();return HAL_QUEUE_FULL;}
    if (can_state == CAN_BUS_OFF) {
        CAN_UNLOCK();return HAL_IO;
    }
    if (can_tx_count >= CAN_TX_FRAMES) {
        CAN_UNLOCK();return HAL_QUEUE_FULL;
    }
    unsigned position=(can_tx_head+can_tx_count)%CAN_TX_FRAMES;
    can_meta[position].deadline=deadline;can_meta[position].token=token;
    if(token){memset(&tracked[result_slot],0,sizeof tracked[result_slot]);tracked[result_slot].token=token;}
    CanFrame *f = &can_tx[position];
    memset(f, 0, sizeof *f);
    f->id = id;
    f->len = len;
    if (len > 0) {
        memcpy(f->data, data, len);
    }
    f->timestamp_us = hal_time_us();
    can_tx_count++;
    CAN_UNLOCK();return ERR_OK;
}

ErrorCode hal_can_set_receiver(HalQueue *queue)
{
    CAN_LOCK();can_queue = queue;CAN_UNLOCK();
    return ERR_OK;
}

ErrorCode hal_can_state(CanState *state)
{
    if (state == NULL) {
        return HAL_INVALID_PARAM;
    }
    CAN_LOCK();*state = can_state;CAN_UNLOCK();
    return ERR_OK;
}

void sim_can_inject(const CanFrame *frame)
{
    CAN_LOCK();HalQueue *target=can_queue;CAN_UNLOCK();
    if (target != NULL && frame != NULL) (void)hal_queue_send(target, frame);
}

int sim_can_take(CanFrame *frame)
{
    if(!frame)return 0;
    CAN_LOCK();
    while(can_tx_count){
        unsigned position=can_tx_head;uint64_t now=hal_time_us();
        can_tx_head=(uint16_t)((can_tx_head+1)%CAN_TX_FRAMES);can_tx_count--;
        if(can_state==CAN_BUS_OFF||now>=can_meta[position].deadline){
            finish_tx(can_meta[position].token,can_state==CAN_BUS_OFF?HAL_IO:IO_TIMEOUT,0);continue;
        }
        *frame=can_tx[position];
        /* Legacy take is the model's completed-TX boundary, not admission.
         * Bus arbitration/ACK timing remain the test harness's responsibility. */
        frame->timestamp_us=now;finish_tx(can_meta[position].token,ERR_OK,now);
        CAN_UNLOCK();return 1;
    }
    CAN_UNLOCK();return 0;
}
ErrorCode hal_can_tx_result(uint32_t token,uint64_t *at,ErrorCode *result)
{
    if(!token||!at||!result)return HAL_INVALID_PARAM;
    CAN_LOCK();
    for(unsigned i=0;i<CAN_TRACKED;i++)if(tracked[i].token==token){
        if(!tracked[i].done){CAN_UNLOCK();return HAL_BUSY;}
        *at=tracked[i].at;*result=tracked[i].result;memset(&tracked[i],0,sizeof tracked[i]);
        CAN_UNLOCK();return ERR_OK;
    }
    CAN_UNLOCK();return HAL_UNKNOWN_ID;
}
void sim_can_set_state(CanState state)
{
    CAN_LOCK();can_state=state;
    if(state==CAN_BUS_OFF){
        /* No model frame is in flight between calls to sim_can_take. */
        while(can_tx_count){finish_tx(can_meta[can_tx_head].token,HAL_IO,0);
            can_tx_head=(uint16_t)((can_tx_head+1)%CAN_TX_FRAMES);can_tx_count--;}
    }
    CAN_UNLOCK();
}

/* COM-03: emulate a blocked/short-writing USB endpoint deterministically. */
void sim_usb_set_send_limit(uint16_t bytes_per_call)
{
    USB_LOCK(); usb_send_limit = bytes_per_call; USB_UNLOCK();
}

ErrorCode hal_can_diagnostic_read(HalCanDiagnostic *snapshot)
{return snapshot?HAL_NOT_SUPPORTED:HAL_INVALID_PARAM;}
