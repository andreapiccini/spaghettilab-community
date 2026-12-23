#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include "bus_sdk.h"
#include "unity.h"
#include "hal_bus.h"
#include "hal_platform_services.h"
#include "error_codes.h"
typedef struct {unsigned size,count,head,live;uint8_t data[4][128];} Queue;
static Queue queues[8];
static struct {TaskFunction_t fn;void *arg;const char *name;} tasks[8];
static unsigned created,deleted,task_calls,task_count,transfers,completed,delays,backpressure;
static uint8_t queue_fail,task_fail,preempt,reenter,dma_fail;
static unsigned dma_live,uart_reads;
static esp_err_t spi_result,uart_install_result;
static esp_err_t i2c_result,uart_config_result,uart_pin_result,i2c_add_error,i2c_remove_error;
typedef struct {uint8_t live,bus;uint16_t address;} Device;
static Device devices[2][16];
static unsigned device_live[2],device_peak[2],device_adds[2],device_removes[2],add_attempts;
static uint16_t last_address,last_remove_address;
static uint8_t in_i2c,pending_notice;
static int uart_write_result,uart_read_result;
static unsigned uart_installs,uart_deletes;
static HalCompletion notices[8];static int notice_queue;
static jmp_buf escaped;
static uint8_t tx[4]={0x12,2,3,4},rx[8];
static HalBusRegisterPair *expected_pair;
static uint64_t fake_us;
static uint32_t pair_step_us;
static unsigned pair_reads;
static esp_err_t pair_result[2];
uint64_t hal_time_us(void){return fake_us;}

static ErrorCode request(BusId bus,uint16_t op)
{return hal_bus_transfer(bus,bus==BUS_SPI_EXP?0:0x40,tx,2,rx,2,(Completion){(HalQueue *)&notice_queue,op});}
void setUp(void)
{transfers=completed=delays=backpressure=0;expected_pair=NULL;fake_us=0;pair_step_us=100;pair_reads=0;pair_result[0]=pair_result[1]=ESP_OK;queue_fail=task_fail=preempt=reenter=dma_fail=0;dma_live=uart_reads=0;spi_result=uart_install_result=ESP_OK;i2c_result=uart_config_result=uart_pin_result=i2c_add_error=i2c_remove_error=ESP_OK;in_i2c=pending_notice=0;uart_write_result=2;uart_read_result=2;}
void tearDown(void){TEST_ASSERT_EQUAL(0,dma_live);}
QueueHandle_t xQueueCreate(unsigned slots,unsigned size)
{TEST_ASSERT_EQUAL(4,slots);TEST_ASSERT_LESS_OR_EQUAL(128,size);if(queue_fail)return NULL;for(unsigned n=0;n<8;++n)if(!queues[n].live){memset(&queues[n],0,sizeof queues[n]);queues[n].live=1;queues[n].size=size;++created;return &queues[n];}TEST_FAIL_MESSAGE("unexpected queue leak");return NULL;}
void vQueueDelete(QueueHandle_t handle)
{Queue *q=handle;TEST_ASSERT_NOT_NULL(q);TEST_ASSERT_TRUE(q->live);q->live=0;++deleted;}
BaseType_t xQueueSend(QueueHandle_t handle,const void *data,TickType_t wait)
{Queue *q=handle;TEST_ASSERT_NOT_NULL(q);TEST_ASSERT_TRUE(q->live);TEST_ASSERT_EQUAL(0,wait);if(q->count==4)return 0;memcpy(q->data[(q->head+q->count)%4],data,q->size);++q->count;return pdTRUE;}
BaseType_t xQueueReceive(QueueHandle_t handle,void *data,TickType_t wait)
{Queue *q=handle;TEST_ASSERT_NOT_NULL(q);TEST_ASSERT_TRUE(q->live);TEST_ASSERT_EQUAL(portMAX_DELAY,wait);if(!q->count)longjmp(escaped,1);memcpy(data,q->data[q->head],q->size);q->head=(q->head+1)%4;--q->count;return pdTRUE;}
static void run_worker(unsigned n)
{TEST_ASSERT_LESS_THAN(task_count,n);if(!setjmp(escaped))tasks[n].fn(tasks[n].arg);}
BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn,const char *name,uint32_t stack,void *arg,UBaseType_t priority,TaskHandle_t *out,BaseType_t core)
{(void)name;(void)out;TEST_ASSERT_EQUAL(4096,stack);TEST_ASSERT_EQUAL(4,priority);TEST_ASSERT_EQUAL(0,core);++task_calls;if(task_fail)return 0;
 if(reenter){reenter=0;TEST_ASSERT_EQUAL(HAL_BUSY,request(BUS_I2C_USER,99));}
 unsigned n=task_count++;tasks[n].fn=fn;tasks[n].arg=arg;tasks[n].name=name;if(preempt)run_worker(n);return pdPASS;}
void vTaskDelay(TickType_t ticks){TEST_ASSERT_EQUAL(1,ticks);++delays;}
void *heap_caps_calloc(size_t n,size_t size,unsigned caps){TEST_ASSERT_EQUAL(MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL,caps);if(dma_fail)return NULL;void *p=calloc(n,size);if(p)++dma_live;return p;}
void heap_caps_free(void *p){TEST_ASSERT_GREATER_THAN(0,dma_live);--dma_live;free(p);}
ErrorCode hal_queue_send(HalQueue *q,const void *notice)
{TEST_ASSERT_EQUAL_PTR(&notice_queue,q);if(backpressure){--backpressure;return HAL_QUEUE_FULL;}TEST_ASSERT_LESS_THAN(8,completed);notices[completed++]=*(const HalCompletion *)notice;pending_notice=0;return ERR_OK;}
esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *cfg,i2c_master_bus_handle_t *out)
{*out=(void *)(uintptr_t)(cfg->i2c_port+100);return ESP_OK;}
esp_err_t i2c_master_probe(i2c_master_bus_handle_t bus,uint16_t address,int timeout)
{TEST_ASSERT_TRUE((uintptr_t)bus==100 || (uintptr_t)bus==101);TEST_ASSERT_EQUAL(50,timeout);last_address=address;return i2c_result;}
esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus,const i2c_device_config_t *cfg,i2c_master_dev_handle_t *out)
{unsigned n=(unsigned)((uintptr_t)bus-100);TEST_ASSERT_LESS_THAN(2,n);++add_attempts;if(i2c_add_error)return i2c_add_error;
 for(unsigned slot=0;slot<16;++slot)if(!devices[n][slot].live){Device *d=&devices[n][slot];*d=(Device){1,(uint8_t)n,cfg->device_address};*out=d;++device_adds[n];++device_live[n];if(device_live[n]>device_peak[n])device_peak[n]=device_live[n];TEST_ASSERT_LESS_OR_EQUAL(16,device_live[n]);return ESP_OK;}
 TEST_FAIL_MESSAGE("SDK cache exceeded sixteen live handles");return ESP_FAIL;}
esp_err_t i2c_master_bus_rm_device(i2c_master_dev_handle_t h)
{Device *d=h;TEST_ASSERT_NOT_NULL(d);TEST_ASSERT_TRUE(d->live);TEST_ASSERT_FALSE(in_i2c);TEST_ASSERT_FALSE(pending_notice);last_remove_address=d->address;if(i2c_remove_error)return i2c_remove_error;d->live=0;--device_live[d->bus];++device_removes[d->bus];return ESP_OK;}
esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t h,const uint8_t *in,size_t ni,uint8_t *out,size_t no,int timeout)
{Device *d=h;TEST_ASSERT_TRUE(d->live);last_address=d->address;in_i2c=1;
 if(expected_pair){unsigned i=pair_reads++;TEST_ASSERT_LESS_THAN(2,i);TEST_ASSERT_EQUAL_PTR(&expected_pair->registers[i],in);TEST_ASSERT_EQUAL(1,ni);TEST_ASSERT_EQUAL_PTR(&expected_pair->data[i*2],out);TEST_ASSERT_EQUAL(2,no);TEST_ASSERT_EQUAL(50,timeout);++transfers;fake_us+=pair_step_us;esp_err_t result=pair_result[i];if(result==ESP_OK){out[0]=(uint8_t)(0x20+i);out[1]=(uint8_t)(0x60+i);}if(i==1||result!=ESP_OK)expected_pair=NULL;in_i2c=0;pending_notice=1;return result;}
 TEST_ASSERT_EQUAL_PTR(tx,in);TEST_ASSERT_EQUAL(2,ni);TEST_ASSERT_EQUAL(2,no);TEST_ASSERT_EQUAL(50,timeout);++transfers;if(i2c_result==ESP_OK){out[0]=0x22;out[1]=0x60;}in_i2c=0;pending_notice=1;return i2c_result;}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t h,const uint8_t *in,size_t n,int timeout)
{(void)h;(void)in;(void)n;(void)timeout;return i2c_result;}
esp_err_t i2c_master_receive(i2c_master_dev_handle_t h,uint8_t *out,size_t n,int timeout)
{(void)h;(void)out;(void)n;(void)timeout;return i2c_result;}
esp_err_t spi_bus_initialize(int host,const spi_bus_config_t *cfg,int dma){(void)host;(void)cfg;(void)dma;return ESP_OK;}
esp_err_t spi_bus_add_device(int host,const spi_device_interface_config_t *cfg,spi_device_handle_t *out)
{(void)host;(void)cfg;*out=(void *)300;return ESP_OK;}
esp_err_t spi_device_transmit(spi_device_handle_t h,spi_transaction_t *t)
{(void)h;TEST_ASSERT_EQUAL(t->length,t->rxlength);size_t n=t->rxlength/8;const uint8_t *bytes=t->tx_buffer;TEST_ASSERT_EQUAL(tx[0],bytes[0]);if(n==4)for(unsigned i=1;i<4;++i)TEST_ASSERT_EQUAL(0,bytes[i]);if(spi_result==ESP_OK)memcpy(t->rx_buffer,t->tx_buffer,n);return spi_result;}
esp_err_t uart_driver_install(int p,int rxbytes,int txbytes,int n,void *q,int flags)
{(void)p;(void)rxbytes;(void)txbytes;(void)n;(void)q;(void)flags;++uart_installs;return uart_install_result;}
esp_err_t uart_driver_delete(int p){(void)p;++uart_deletes;return ESP_OK;}
esp_err_t uart_param_config(int p,const uart_config_t *cfg){(void)p;(void)cfg;return uart_config_result;}
esp_err_t uart_set_pin(int p,int txpin,int rxpin,int rts,int cts)
{(void)p;(void)txpin;(void)rxpin;(void)rts;(void)cts;return uart_pin_result;}
int uart_write_bytes(int p,const void *in,size_t n){(void)p;(void)in;(void)n;return uart_write_result;}
int uart_read_bytes(int p,void *out,uint32_t n,TickType_t wait)
{(void)p;(void)n;++uart_reads;TEST_ASSERT_EQUAL(50,wait);if(uart_read_result>0)memset(out,0x55,(unsigned)uart_read_result);return uart_read_result;}
static void test_failed_task_creation_does_not_publish_dead_queue(void)
{queue_fail=1;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,request(BUS_I2C_INTERNAL,1));queue_fail=0;task_fail=1;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,request(BUS_I2C_INTERNAL,2));task_fail=0;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_I2C_INTERNAL,3));TEST_ASSERT_EQUAL(2,task_calls);TEST_ASSERT_EQUAL(1,deleted);TEST_ASSERT_EQUAL(1,task_count);run_worker(0);TEST_ASSERT_EQUAL(1,completed);TEST_ASSERT_EQUAL(3,notices[0].operation_id);TEST_ASSERT_EQUAL_MEMORY("\x22\x60",rx,2);}
static void test_reentrant_first_admission_is_busy_and_preempted_worker_has_private_queue(void)
{reenter=preempt=1;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_I2C_USER,41));TEST_ASSERT_EQUAL(2,task_count);run_worker(1);TEST_ASSERT_EQUAL(1,completed);TEST_ASSERT_EQUAL(41,notices[0].operation_id);}
static void test_four_slots_and_completion_backpressure_keep_order(void)
{for(unsigned n=0;n<4;++n)TEST_ASSERT_EQUAL(ERR_OK,request(BUS_I2C_INTERNAL,(uint16_t)(50+n)));TEST_ASSERT_EQUAL(HAL_BUSY,request(BUS_I2C_INTERNAL,60));backpressure=2;run_worker(0);TEST_ASSERT_EQUAL(4,completed);TEST_ASSERT_EQUAL(4,transfers);TEST_ASSERT_EQUAL(2,delays);for(unsigned n=0;n<4;++n)TEST_ASSERT_EQUAL(50+n,notices[n].operation_id);}
static void test_i2c_errors_are_terminal_with_zero_rx_count(void)
{i2c_result=ESP_ERR_TIMEOUT;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_I2C_INTERNAL,70));run_worker(0);TEST_ASSERT_EQUAL(HAL_TIMEOUT,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);completed=0;i2c_result=ESP_FAIL;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_I2C_INTERNAL,71));run_worker(0);TEST_ASSERT_EQUAL(HAL_NO_ACK,notices[0].status);}
static void test_spi_worker_is_independent(void)
{preempt=1;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_SPI_EXP,80));run_worker(2);TEST_ASSERT_EQUAL(ERR_OK,notices[0].status);TEST_ASSERT_EQUAL_MEMORY(tx,rx,2);
 completed=0;TEST_ASSERT_EQUAL(ERR_OK,hal_bus_transfer(BUS_SPI_EXP,0,tx,1,rx,4,(Completion){(HalQueue *)&notice_queue,81}));run_worker(2);TEST_ASSERT_EQUAL(ERR_OK,notices[0].status);TEST_ASSERT_EQUAL(4,notices[0].length);
 completed=0;dma_fail=1;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_SPI_EXP,82));run_worker(2);TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);dma_fail=0;
 completed=0;spi_result=ESP_FAIL;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_SPI_EXP,83));run_worker(2);TEST_ASSERT_EQUAL(HAL_IO,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);TEST_ASSERT_EQUAL(0,dma_live); }
static void test_uart_setup_short_write_and_read_errors_are_not_success(void)
{uart_install_result=ESP_FAIL;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_UART_EXP,89));run_worker(3);TEST_ASSERT_EQUAL(HAL_IO,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);TEST_ASSERT_EQUAL(0,uart_deletes);uart_install_result=ESP_OK;completed=0;uart_config_result=ESP_FAIL;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_UART_EXP,90));run_worker(3);TEST_ASSERT_EQUAL(HAL_IO,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);TEST_ASSERT_EQUAL(1,uart_deletes);
 uart_config_result=ESP_OK;uart_pin_result=ESP_FAIL;completed=0;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_UART_EXP,95));run_worker(3);TEST_ASSERT_EQUAL(HAL_IO,notices[0].status);TEST_ASSERT_EQUAL(2,uart_deletes);uart_pin_result=ESP_OK;uart_write_result=1;completed=0;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_UART_EXP,91));run_worker(3);TEST_ASSERT_EQUAL(HAL_IO,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);
 TEST_ASSERT_EQUAL(0,uart_reads);uart_write_result=-1;completed=0;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_UART_EXP,96));run_worker(3);TEST_ASSERT_EQUAL(HAL_IO,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);
 uart_write_result=2;uart_read_result=-1;completed=0;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_UART_EXP,92));run_worker(3);TEST_ASSERT_EQUAL(HAL_IO,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);
 uart_read_result=1;completed=0;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_UART_EXP,93));run_worker(3);TEST_ASSERT_EQUAL(HAL_TIMEOUT,notices[0].status);TEST_ASSERT_EQUAL(1,notices[0].length);
 uart_read_result=2;completed=0;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_UART_EXP,94));run_worker(3);TEST_ASSERT_EQUAL(ERR_OK,notices[0].status);TEST_ASSERT_EQUAL(2,notices[0].length);TEST_ASSERT_EQUAL(4,uart_installs);TEST_ASSERT_EQUAL(4,task_count);TEST_ASSERT_EQUAL(4,created-deleted);
 uart_read_result=3;completed=0;TEST_ASSERT_EQUAL(ERR_OK,request(BUS_UART_EXP,97));run_worker(3);TEST_ASSERT_EQUAL(HAL_IO,notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);}
static void test_parameters_are_rejected_without_allocating_or_enqueuing(void)
{unsigned before=created;TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,request((BusId)4,98));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_bus_transfer(BUS_I2C_INTERNAL,128,tx,2,rx,2,(Completion){0}));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_bus_transfer(BUS_I2C_INTERNAL,0x40,NULL,2,rx,2,(Completion){0}));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_bus_transfer(BUS_I2C_INTERNAL,0x40,tx,0,rx,0,(Completion){0}));TEST_ASSERT_EQUAL(before,created);}
static void run_bus(BusId bus)
{const char *name=bus==BUS_I2C_INTERNAL?"bus_i2c0":"bus_i2c1";unsigned task=0;
 for(;task<task_count;++task)if(!strcmp(tasks[task].name,name))break;
 TEST_ASSERT_LESS_THAN(task_count,task);run_worker(task);}
static void exchange(BusId bus,uint16_t address,uint16_t op,ErrorCode expected)
{completed=0;TEST_ASSERT_EQUAL(ERR_OK,hal_bus_transfer(bus,address,tx,2,rx,2,(Completion){(HalQueue *)&notice_queue,op}));run_bus(bus);TEST_ASSERT_EQUAL(1,completed);TEST_ASSERT_EQUAL(op,notices[0].operation_id);TEST_ASSERT_EQUAL(expected,notices[0].status);if(expected==ERR_OK||expected==HAL_NO_ACK)TEST_ASSERT_EQUAL(address,last_address);TEST_ASSERT_EQUAL(expected==ERR_OK?2:0,notices[0].length);}
static void test_i2c_cache_services_32_addresses_and_reopens_evicted_entries(void)
{exchange(BUS_I2C_INTERNAL,0x40,100,ERR_OK);unsigned internal_adds=device_adds[0],internal_removes=device_removes[0];
 for(unsigned pass=0;pass<2;++pass)for(unsigned address=8;address<40;++address)exchange(BUS_I2C_USER,(uint16_t)address,(uint16_t)(200+pass*32+address),ERR_OK);
 TEST_ASSERT_EQUAL(16,device_live[1]);TEST_ASSERT_EQUAL(16,device_peak[1]);TEST_ASSERT_GREATER_THAN(0,device_removes[1]);
 exchange(BUS_I2C_INTERNAL,0x40,300,ERR_OK);TEST_ASSERT_EQUAL(internal_adds,device_adds[0]);TEST_ASSERT_EQUAL(internal_removes,device_removes[0]);}
static void test_failed_eviction_preserves_old_handle_and_failed_add_leaves_reusable_slot(void)
{unsigned adds=add_attempts;i2c_remove_error=ESP_FAIL;exchange(BUS_I2C_USER,0x60,310,HAL_IO);uint16_t victim=last_remove_address;TEST_ASSERT_EQUAL(adds,add_attempts);TEST_ASSERT_EQUAL(16,device_live[1]);
 i2c_remove_error=ESP_OK;exchange(BUS_I2C_USER,victim,311,ERR_OK);TEST_ASSERT_EQUAL(adds,add_attempts);
 i2c_add_error=ESP_FAIL;exchange(BUS_I2C_USER,0x60,312,HAL_IO);TEST_ASSERT_EQUAL(15,device_live[1]);unsigned removed=device_removes[1];i2c_add_error=ESP_OK;exchange(BUS_I2C_USER,0x60,313,ERR_OK);TEST_ASSERT_EQUAL(16,device_live[1]);TEST_ASSERT_EQUAL(removed,device_removes[1]);}
static void test_nack_scan_does_not_exhaust_address_domain(void)
{i2c_result=ESP_FAIL;for(unsigned address=0x30;address<0x50;++address)exchange(BUS_I2C_USER,(uint16_t)address,(uint16_t)(400+address),HAL_NO_ACK);exchange(BUS_I2C_USER,0x7f,490,HAL_NO_ACK);exchange(BUS_I2C_USER,0,491,HAL_NO_ACK);i2c_result=ESP_OK;exchange(BUS_I2C_USER,8,500,ERR_OK);TEST_ASSERT_EQUAL(16,device_peak[1]);TEST_ASSERT_EQUAL(16,device_live[1]);}
static void test_address_probe_uses_strict_nack_and_no_device_cache_slot(void)
{
    unsigned adds=add_attempts;
    const esp_err_t sdk[]={ESP_OK,ESP_ERR_NOT_FOUND,ESP_ERR_TIMEOUT,ESP_ERR_INVALID_STATE,ESP_FAIL};
    const ErrorCode expected[]={ERR_OK,HAL_NO_ACK,HAL_TIMEOUT,HAL_IO,HAL_IO};
    for(unsigned i=0;i<5;++i) {
        completed=0;i2c_result=sdk[i];
        TEST_ASSERT_EQUAL(ERR_OK,hal_bus_probe(BUS_I2C_INTERNAL,0x21,(Completion){(HalQueue *)&notice_queue,(uint16_t)(600+i)}));
        run_bus(BUS_I2C_INTERNAL);TEST_ASSERT_EQUAL(1,completed);
        TEST_ASSERT_EQUAL(600+i,notices[0].operation_id);
        TEST_ASSERT_EQUAL(expected[i],notices[0].status);TEST_ASSERT_EQUAL(0,notices[0].length);
    }
    TEST_ASSERT_EQUAL(adds,add_attempts);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_bus_probe(BUS_SPI_EXP,0,(Completion){0}));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_bus_probe(BUS_I2C_INTERNAL,128,(Completion){0}));
    i2c_result=ESP_OK;
}
static void test_pair_is_one_job_and_retains_completion_under_backpressure(void)
{
 HalBusRegisterPair pair={.registers={2,4},.max_span_us=3000};expected_pair=&pair;fake_us=1000;
 TEST_ASSERT_EQUAL(ERR_OK,hal_bus_read_register_pair(BUS_I2C_INTERNAL,0x40,&pair,(Completion){(HalQueue*)&notice_queue,200}));
 TEST_ASSERT_EQUAL(ERR_OK,request(BUS_I2C_INTERNAL,201));backpressure=2;run_worker(0);
 TEST_ASSERT_EQUAL(2,pair_reads);TEST_ASSERT_EQUAL(3,transfers);TEST_ASSERT_EQUAL(2,completed);TEST_ASSERT_EQUAL(200,notices[0].operation_id);TEST_ASSERT_EQUAL(ERR_OK,notices[0].status);TEST_ASSERT_EQUAL(4,notices[0].length);TEST_ASSERT_EQUAL(201,notices[1].operation_id);TEST_ASSERT_EQUAL(2,delays);
 const uint8_t wanted[]={0x20,0x60,0x21,0x61};TEST_ASSERT_EQUAL_MEMORY(wanted,pair.data,4);TEST_ASSERT_EQUAL_UINT64(1000,pair.started_us);TEST_ASSERT_EQUAL_UINT64(1200,pair.completed_us);
}
static void test_pair_failure_never_reports_partial_success_and_span_is_bounded(void)
{
 for(unsigned failed=0;failed<3;++failed){
  HalBusRegisterPair pair={.registers={2,4},.max_span_us=3000};expected_pair=&pair;pair_reads=completed=transfers=0;pair_step_us=failed==2?1600:100;pair_result[0]=failed==0?ESP_FAIL:ESP_OK;pair_result[1]=failed==1?ESP_ERR_TIMEOUT:ESP_OK;
  TEST_ASSERT_EQUAL(ERR_OK,hal_bus_read_register_pair(BUS_I2C_INTERNAL,0x40,&pair,(Completion){(HalQueue*)&notice_queue,202}));run_worker(0);
  TEST_ASSERT_EQUAL(failed==0?1:2,pair_reads);TEST_ASSERT_EQUAL(1,completed);TEST_ASSERT_EQUAL(0,notices[0].length);TEST_ASSERT_EQUAL(failed==0?HAL_NO_ACK:HAL_TIMEOUT,notices[0].status);
 }
 HalBusRegisterPair pair={.max_span_us=3000};TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_bus_read_register_pair(BUS_SPI_EXP,0,&pair,(Completion){(HalQueue*)&notice_queue,203}));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_bus_read_register_pair(BUS_I2C_INTERNAL,0x40,&pair,(Completion){0}));
}
int main(int argc,char **argv)
{UNITY_BEGIN();if(argc==2&&!strcmp(argv[1],"--cache-regression")){RUN_TEST(test_i2c_cache_services_32_addresses_and_reopens_evicted_entries);return UNITY_END();}RUN_TEST(test_failed_task_creation_does_not_publish_dead_queue);if(argc!=2||strcmp(argv[1],"--start-regression")){RUN_TEST(test_reentrant_first_admission_is_busy_and_preempted_worker_has_private_queue);RUN_TEST(test_four_slots_and_completion_backpressure_keep_order);RUN_TEST(test_i2c_errors_are_terminal_with_zero_rx_count);RUN_TEST(test_pair_is_one_job_and_retains_completion_under_backpressure);RUN_TEST(test_pair_failure_never_reports_partial_success_and_span_is_bounded);RUN_TEST(test_spi_worker_is_independent);RUN_TEST(test_uart_setup_short_write_and_read_errors_are_not_success);RUN_TEST(test_parameters_are_rejected_without_allocating_or_enqueuing);RUN_TEST(test_i2c_cache_services_32_addresses_and_reopens_evicted_entries);RUN_TEST(test_failed_eviction_preserves_old_handle_and_failed_add_leaves_reusable_slot);RUN_TEST(test_nack_scan_does_not_exhaust_address_domain);RUN_TEST(test_address_probe_uses_strict_nack_and_no_device_cache_slot);}return UNITY_END();}
