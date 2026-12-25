#include "sampler_profile_esp32s3.h"
#include "runtime_event_esp32s3.h"
/** MEAS-03: one worker owns DMA sources and retains the terminal notice.
 * Runtime reads a bounded HAL-owned FIFO; stop never frees borrowed buffers.
 */
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "board.h"
#include "esp_memory_utils.h"
#include "decisions.h"
#include "error_codes.h"
#include "hal_sampler.h"
#include "hal_platform_services.h"
#include "sampler_backend.h"
#define FIFO_SAMPLES 8192u
#define BLOCK_SAMPLES 512u
#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
#define FIFO_PSRAM 1
#else
#define FIFO_PSRAM 0
#endif
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
#include "esp_timer.h"
static struct {
    uint64_t producer_last_us,consumer_last_us;
    uint32_t producer_gap_us,consumer_gap_us,fifo_high_water,full_turns;
    uint32_t produced,consumed,error_count,error_status,fifo_at_error;
    uint32_t source_errors,consumer_empty,producer_work_max_us;
} sampler_pipeline_diag;
_Static_assert(sizeof sampler_pipeline_diag==64,"Bounded sampler bench metadata");
#endif
typedef enum { IDLE,QUEUED,RUNNING,STOPPING,NOTICE } State;
static struct {
    State state;uint8_t cancel,source_open;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    HalSamplerWorkspace workspace;
#endif
    HalSamplerConfig config;
    Completion done;ErrorCode status;uint16_t head,count;
#if FIFO_PSRAM
    uint8_t consumer_busy;
#else
    uint16_t fifo[FIFO_SAMPLES];
#endif
} sampler;
#if FIFO_PSRAM
static void *sampler_fifo_storage;
ErrorCode hal_sampler_storage_init(void)
{return hal_big_static_alloc(FIFO_SAMPLES*sizeof(uint16_t),&sampler_fifo_storage);}
#endif
static TaskHandle_t worker;
static portMUX_TYPE guard=portMUX_INITIALIZER_UNLOCKED;
static RowId analog_row(void)
{
    for(unsigned row=0;row<BOARD_ROW_COUNT;++row)if(sampler.config.rows&(1u<<row))return (RowId)row;
    return 0;
}
static void run(void *argument)
{
    (void)argument;uint16_t samples[BLOCK_SAMPLES];
    for(;;) {
        portENTER_CRITICAL(&guard);State state=sampler.state;portEXIT_CRITICAL(&guard);
        (void)ulTaskNotifyTake(pdTRUE,state==IDLE?portMAX_DELAY:1);
        portENTER_CRITICAL(&guard);state=sampler.state;uint8_t cancel=sampler.cancel;portEXIT_CRITICAL(&guard);
        if(state==QUEUED) {
            ErrorCode err=cancel?ERR_OK:sampler.config.analog?
                sampler_analog_start(analog_row(),sampler.config.rate_hz):

#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
                sampler_digital_start_with_workspace(sampler.config.rows,sampler.config.rate_hz,&sampler.workspace);
#else
                sampler_digital_start(sampler.config.rows,sampler.config.rate_hz);
#endif
            portENTER_CRITICAL(&guard);
            sampler.source_open=!cancel && err==ERR_OK;sampler.status=err;
            sampler.state=err==ERR_OK && !sampler.cancel?RUNNING:STOPPING;state=sampler.state;
            portEXIT_CRITICAL(&guard);
        }
        if(state==RUNNING) {
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
            uint8_t published=0;
#endif
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
            if(!sampler_stage_profile.operation_start_us) {
                TaskStatus_t status;vTaskGetInfo(NULL,&status,pdFALSE,eRunning);
                sampler_stage_profile.runtime_start=(uint32_t)status.ulRunTimeCounter;
                sampler_stage_profile.operation_start_us=(uint32_t)esp_timer_get_time();
            }
#endif
            uint64_t now=(uint64_t)esp_timer_get_time();
            if(sampler_pipeline_diag.producer_last_us) {
                uint64_t gap=now-sampler_pipeline_diag.producer_last_us;
                if(gap>sampler_pipeline_diag.producer_gap_us)
                    sampler_pipeline_diag.producer_gap_us=gap>UINT32_MAX?UINT32_MAX:(uint32_t)gap;
            }
            sampler_pipeline_diag.producer_last_us=now;
#endif
            for(unsigned budget=0;budget<16;++budget) {
                portENTER_CRITICAL(&guard);
                cancel=sampler.cancel;uint16_t available=(uint16_t)(FIFO_SAMPLES-sampler.count);
                portEXIT_CRITICAL(&guard);
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
                if(!cancel && available<BLOCK_SAMPLES)++sampler_pipeline_diag.full_turns;
#endif
                if(cancel || available<BLOCK_SAMPLES)break;
                uint16_t count=0;
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
                uint64_t read_at=(uint64_t)esp_timer_get_time();
#endif
                ErrorCode err=sampler.config.analog?sampler_analog_read(samples,BLOCK_SAMPLES,&count):
                    sampler_digital_read(samples,BLOCK_SAMPLES,&count);
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
                sampler_stage_note(0,read_at);
#endif
                if(err==HAL_BUSY)break;
                portENTER_CRITICAL(&guard);
                if(err!=ERR_OK) {
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
                    ++sampler_pipeline_diag.source_errors;
                    if(!sampler_pipeline_diag.error_count++) {
                        sampler_pipeline_diag.error_status=err;
                        sampler_pipeline_diag.fifo_at_error=sampler.count;
                    }
#endif
                    sampler.status=err;sampler.state=STOPPING;
                }
                else if(count>BLOCK_SAMPLES || !count) {sampler.status=HAL_IO;sampler.state=STOPPING;}
#if FIFO_PSRAM
                /* Publish only after copying to the currently free tail. A
                 * concurrent reader keeps head/count reserved until its copy ends. */
                uint8_t copy=err==ERR_OK&&count&&count<=BLOCK_SAMPLES&&!sampler.cancel;
                uint16_t tail=(uint16_t)((sampler.head+sampler.count)%FIFO_SAMPLES);
                state=sampler.state;portEXIT_CRITICAL(&guard);
                if(copy) {
                    uint16_t first=(uint16_t)(FIFO_SAMPLES-tail);if(first>count)first=count;
                    uint16_t *fifo=sampler_fifo_storage;
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
                    uint64_t copy_at=(uint64_t)esp_timer_get_time();
#endif
                    memcpy(fifo+tail,samples,first*sizeof *fifo);
                    if(first<count)memcpy(fifo,samples+first,(count-first)*sizeof *fifo);
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
                    sampler_stage_note(3,copy_at);
#endif
                    portENTER_CRITICAL(&guard);
                    if(!sampler.cancel&&sampler.state==RUNNING) {
                        sampler.count+=count;
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
                        published=1;
#endif
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
                        sampler_pipeline_diag.produced+=count;
                        if(sampler.count>sampler_pipeline_diag.fifo_high_water)
                            sampler_pipeline_diag.fifo_high_water=sampler.count;
#endif
                    }
                    state=sampler.state;portEXIT_CRITICAL(&guard);
                }
#else
                else if(!sampler.cancel)for(unsigned i=0;i<count;++i) {
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
                    published=1;
#endif
                    sampler.fifo[(sampler.head+sampler.count)%FIFO_SAMPLES]=samples[i];++sampler.count;
                }
                state=sampler.state;portEXIT_CRITICAL(&guard);
#endif
                if(state!=RUNNING)break;
            }
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
            uint64_t work=(uint64_t)esp_timer_get_time()-now;
            if(work>sampler_pipeline_diag.producer_work_max_us)
                sampler_pipeline_diag.producer_work_max_us=work>UINT32_MAX?UINT32_MAX:(uint32_t)work;
#endif
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
            if(published)platform_runtime_data_ready(sampler.done.queue);
#endif
            portENTER_CRITICAL(&guard);if(sampler.cancel)sampler.state=STOPPING;state=sampler.state;portEXIT_CRITICAL(&guard);
        }
        if(state==STOPPING) {
#if FIFO_PSRAM
            portENTER_CRITICAL(&guard);uint8_t borrowed=sampler.consumer_busy;portEXIT_CRITICAL(&guard);
            /* Reader completion notifies this worker; no reset/reuse/notice
             * while a read reservation still protects old samples. */
            if(borrowed)continue;
#endif
            ErrorCode err=!sampler.source_open?ERR_OK:sampler.config.analog?sampler_analog_stop():sampler_digital_stop();
            if(err==ERR_OK) {
                portENTER_CRITICAL(&guard);sampler.source_open=0;sampler.count=0;sampler.state=NOTICE;state=NOTICE;portEXIT_CRITICAL(&guard);
            } else {
                if(err!=HAL_BUSY){portENTER_CRITICAL(&guard);sampler.status=err;portEXIT_CRITICAL(&guard);}
                vTaskDelay(1);
            }
        }
        if(state==NOTICE) {
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
            if(!sampler_stage_profile.operation_end_us && sampler_stage_profile.operation_start_us) {
                TaskStatus_t status;vTaskGetInfo(NULL,&status,pdFALSE,eRunning);
                sampler_stage_profile.runtime_us=(uint32_t)status.ulRunTimeCounter-sampler_stage_profile.runtime_start;
                sampler_stage_profile.operation_end_us=(uint32_t)esp_timer_get_time();
            }
#endif
            HalCompletion notice={sampler.done.operation_id,sampler.status,0};
            if(!sampler.done.queue || hal_queue_send(sampler.done.queue,&notice)==ERR_OK) {
                portENTER_CRITICAL(&guard);sampler.state=IDLE;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
                sampler.workspace=(HalSamplerWorkspace){0};
#endif
                portEXIT_CRITICAL(&guard);
            }
        }
    }
}
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
ErrorCode hal_sampler_workspace_requirements(uint32_t *bytes,uint32_t *alignment)
{
    if(!bytes||!alignment)return HAL_INVALID_PARAM;
    *bytes=HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES;*alignment=HAL_SAMPLER_DIGITAL_WORKSPACE_ALIGN;return ERR_OK;
}
ErrorCode hal_sampler_start(const HalSamplerConfig *config,Completion done)
{return hal_sampler_start_with_workspace(config,done,NULL);}
ErrorCode hal_sampler_start_with_workspace(const HalSamplerConfig *config,Completion done,
    const HalSamplerWorkspace *workspace)
#else
ErrorCode hal_sampler_start(const HalSamplerConfig *config,Completion done)
#endif
{
    if(!config || !config->rows || config->analog>1 || !config->rate_hz ||
       config->rate_hz>(config->analog?D9_ANALOG_RATE_HZ:D9_DIGITAL_RATE_HZ) ||
       (config->analog && (config->rows&(config->rows-1u))))return HAL_INVALID_PARAM;
    if(config->analog)for(unsigned row=0;row<BOARD_ROW_COUNT;++row)
        if((config->rows&(1u<<row)) && board_rows[row].adc_unit!=1)return HAL_NOT_SUPPORTED;
#if FIFO_PSRAM
    if(!sampler_fifo_storage)return SYS_OUT_OF_MEMORY;
#endif
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    HalSamplerWorkspace loan=workspace?*workspace:(HalSamplerWorkspace){0};
    if(loan.data||loan.bytes) {
        uintptr_t begin=(uintptr_t)loan.data;
        if(config->analog||!begin||loan.bytes<HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES||
           loan.bytes>UINTPTR_MAX-begin||!esp_ptr_external_ram(loan.data)||
           !esp_ptr_external_ram((const void *)(begin+loan.bytes-1)))return HAL_INVALID_PARAM;
    }
#endif
    HalSamplerConfig options=*config;
    if(!esp_ptr_internal(&options))return HAL_INVALID_PARAM;
    portENTER_CRITICAL(&guard);
    if(sampler.state!=IDLE) {portEXIT_CRITICAL(&guard);return HAL_BUSY;}
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
    memset(&sampler_pipeline_diag,0,sizeof sampler_pipeline_diag);
#endif
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
    memset(&sampler_stage_profile,0,sizeof sampler_stage_profile);
#endif
    sampler.config=options;sampler.done=done;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    sampler.workspace=loan;
#endif
    sampler.head=sampler.count=0;
    sampler.cancel=sampler.source_open=0;sampler.status=ERR_OK;sampler.state=QUEUED;
    portEXIT_CRITICAL(&guard);
    if(!worker && xTaskCreatePinnedToCore(run,"sampler",4096,NULL,4,&worker,0)!=pdPASS) {
        portENTER_CRITICAL(&guard);sampler.state=IDLE;portEXIT_CRITICAL(&guard);return SYS_OUT_OF_MEMORY;
    }
    xTaskNotifyGive(worker);return ERR_OK;
}
ErrorCode hal_sampler_read(uint16_t *samples,uint16_t max,uint16_t *count)
{
    if(!samples || !max || !count)return HAL_INVALID_PARAM;
    /* Only internal task-stack scratch is touched while holding the cross-core
     * critical section. Caller buffers may be in PSRAM/cache-backed memory. */
    uint16_t n=0;*count=0;
#if FIFO_PSRAM && defined(SBB_EXPERIMENT_SAMPLER_DIRECT_COPY) && SBB_EXPERIMENT_SAMPLER_DIRECT_COPY
    unsigned marker;
    if(!esp_ptr_internal(&marker))return HAL_INVALID_PARAM;
    uint16_t *destination=samples;
#else
    uint16_t temporary[BLOCK_SAMPLES];
    if(!esp_ptr_internal(temporary))return HAL_INVALID_PARAM;
#if FIFO_PSRAM
    uint16_t *destination=temporary;
#endif
#endif
    portENTER_CRITICAL(&guard);ErrorCode err=sampler.status;
    if(err==ERR_OK && (sampler.cancel || sampler.state==IDLE || sampler.state==STOPPING || sampler.state==NOTICE))err=HAL_TIMEOUT;
    if(err==ERR_OK && !sampler.count) {
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
        ++sampler_pipeline_diag.consumer_empty;
#endif
        err=HAL_BUSY;
    }
#if FIFO_PSRAM
    if(err==ERR_OK&&sampler.consumer_busy)err=HAL_BUSY;
    uint16_t head=sampler.head;
    if(err==ERR_OK) {
        n=sampler.count<max?sampler.count:max;if(n>BLOCK_SAMPLES)n=BLOCK_SAMPLES;
        sampler.consumer_busy=1;
    }
    portEXIT_CRITICAL(&guard);
    if(err==ERR_OK) {
        uint16_t first=(uint16_t)(FIFO_SAMPLES-head);if(first>n)first=n;
        const uint16_t *fifo=sampler_fifo_storage;
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
        uint64_t copy_at=(uint64_t)esp_timer_get_time();
#endif
        memcpy(destination,fifo+head,first*sizeof *fifo);
        if(first<n)memcpy(destination+first,fifo,(n-first)*sizeof *fifo);
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
        sampler_stage_note(4,copy_at);
#endif
        portENTER_CRITICAL(&guard);
        sampler.head=(uint16_t)((sampler.head+n)%FIFO_SAMPLES);sampler.count-=n;
#if defined(SBB_DIAG_SAMPLER_PIPELINE) && SBB_DIAG_SAMPLER_PIPELINE
        uint64_t now=(uint64_t)esp_timer_get_time();
        if(sampler_pipeline_diag.consumer_last_us) {
            uint64_t gap=now-sampler_pipeline_diag.consumer_last_us;
            if(gap>sampler_pipeline_diag.consumer_gap_us)
                sampler_pipeline_diag.consumer_gap_us=gap>UINT32_MAX?UINT32_MAX:(uint32_t)gap;
        }
        sampler_pipeline_diag.consumer_last_us=now;sampler_pipeline_diag.consumed+=n;
#endif
        sampler.consumer_busy=0;uint8_t stopping=sampler.cancel||sampler.state==STOPPING;
        portEXIT_CRITICAL(&guard);
        if(stopping&&worker)xTaskNotifyGive(worker);
#if !defined(SBB_EXPERIMENT_SAMPLER_DIRECT_COPY) || !SBB_EXPERIMENT_SAMPLER_DIRECT_COPY
        memcpy(samples,temporary,n*sizeof *temporary);
#endif
        *count=n;
    }
#else
    if(err==ERR_OK) {
        n=sampler.count<max?sampler.count:max;if(n>BLOCK_SAMPLES)n=BLOCK_SAMPLES;
        for(unsigned i=0;i<n;++i)temporary[i]=sampler.fifo[(sampler.head+i)%FIFO_SAMPLES];
        sampler.head=(uint16_t)((sampler.head+n)%FIFO_SAMPLES);sampler.count-=n;
    }
    portEXIT_CRITICAL(&guard);
    if(err==ERR_OK) {memcpy(samples,temporary,n*2u);*count=n;}
#endif
    return err;
}

ErrorCode hal_sampler_stop(void)
{
    unsigned marker;if(!esp_ptr_internal(&marker))return HAL_INVALID_PARAM;
    portENTER_CRITICAL(&guard);if(sampler.state!=IDLE)sampler.cancel=1;portEXIT_CRITICAL(&guard);
    if(worker)xTaskNotifyGive(worker);
    return ERR_OK;
}
ErrorCode hal_sampler_quiescent(void)
{
    unsigned marker;if(!esp_ptr_internal(&marker))return HAL_INVALID_PARAM;
    portENTER_CRITICAL(&guard);ErrorCode err=sampler.state==IDLE?ERR_OK:HAL_BUSY;portEXIT_CRITICAL(&guard);return err;
}
