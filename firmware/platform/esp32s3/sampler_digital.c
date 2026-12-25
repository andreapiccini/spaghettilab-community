#include "sampler_profile_esp32s3.h"
/** MEAS-03: cyclic LCD_CAM/GDMA, without per-block stop/reset gaps.
 * RX descriptors remain CPU-owned until completely consumed. Falling behind
 * stops acquisition with a descriptor error instead of overwriting history.
 * Native 1 MHz is phase-decimated. Electrical timing/byte order await bench.
 */
#include <stdatomic.h>
#include <string.h>
#include "esp_attr.h"
#include "esp_heap_caps.h"
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
#include "esp_cache.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "soc/gpio_struct.h"
#include "soc/io_mux_reg.h"
#include "soc/gdma_struct.h"
#include "esp_memory_utils.h"
#endif
#include "esp_idf_version.h"
#include "esp_rom_gpio.h"
#include "esp_private/gdma.h"
#include "esp_private/periph_ctrl.h"
#include "esp_private/esp_clk_tree_common.h"
#include "esp_pm.h"
#include "driver/gpio.h"
#include "row_gpio_esp32s3.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/cam_ll.h"
#include "hal/dma_types.h"
#include "soc/gpio_sig_map.h"
#include "board.h"
#include "decisions.h"
#include "sampler_backend.h"
#include "error_codes.h"
#define BLOCKS 8u
#define BLOCK_BYTES 4032u
#define BLOCK_SAMPLES (BLOCK_BYTES/2u)
#define NATIVE_HZ 1000000u
static gdma_channel_handle_t dma;
static dma_descriptor_t *descriptors;
static uint16_t *buffers[BLOCKS];
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
static uint8_t borrowed_ring;
#if defined(SBB_DIAG_RADIO_START_REASON) && SBB_DIAG_RADIO_START_REASON
/* Private bench metadata only; no ISR work or sample payload. */
static struct {volatile uint32_t loan_starts,owned_starts,last_begin,last_bytes,snapshot[15];} digital_workspace_diag;
static uint64_t digital_snapshot_at;
static void observe_waiting_source(uint32_t descriptor_word)
{
    if(!digital_snapshot_at||(uint64_t)esp_timer_get_time()<digital_snapshot_at)return;
    digital_snapshot_at=0;int channel=0;
    if(gdma_get_group_channel_id(dma,NULL,&channel)!=ESP_OK||channel<0||channel>=5)return;
    volatile uint32_t *p=digital_workspace_diag.snapshot;
    p[0]=LCD_CAM.cam_ctrl.val;p[1]=LCD_CAM.cam_ctrl1.val;
    p[2]=GPIO.func_in_sel_cfg[149].val;p[3]=GPIO.func_in_sel_cfg[150].val;p[4]=GPIO.func_in_sel_cfg[152].val;
    p[5]=GPIO.func_out_sel_cfg[41].val;p[6]=REG_READ(IO_MUX_GPIO41_REG);
    p[7]=GPIO.in1.val;p[8]=GPIO.in1.val;
    p[9]=GDMA.channel[channel].in.conf0.val;p[10]=GDMA.channel[channel].in.conf1.val;
    p[11]=GDMA.channel[channel].in.link.val;p[12]=GDMA.channel[channel].in.infifo_status.val;
    p[13]=GDMA.channel[channel].in.state.val;p[14]=descriptor_word;
}
#endif
_Static_assert(BLOCK_BYTES%HAL_SAMPLER_DIGITAL_WORKSPACE_ALIGN==0,"Whole aligned DMA/cache blocks");
_Static_assert(BLOCKS*BLOCK_BYTES+HAL_SAMPLER_DIGITAL_WORKSPACE_ALIGN-1<=HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES,"Loan covers alignment padding");
static ErrorCode allocate_borrowed(const HalSamplerWorkspace *workspace)
{
    uintptr_t begin=(uintptr_t)workspace->data;
    if(!begin||workspace->bytes<HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES||workspace->bytes>UINTPTR_MAX-begin)return HAL_INVALID_PARAM;
    uintptr_t aligned=(begin+HAL_SAMPLER_DIGITAL_WORKSPACE_ALIGN-1)&~(uintptr_t)(HAL_SAMPLER_DIGITAL_WORKSPACE_ALIGN-1);
    if(aligned<begin||aligned-begin>workspace->bytes||BLOCKS*BLOCK_BYTES>workspace->bytes-(aligned-begin)||
       !esp_ptr_external_ram((const void *)aligned)||!esp_ptr_external_ram((const void *)(aligned+BLOCKS*BLOCK_BYTES-1)))return HAL_INVALID_PARAM;
    dma_descriptor_t *next=heap_caps_aligned_alloc(64,BLOCKS*sizeof *next,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA);
    if(!next)return SYS_OUT_OF_MEMORY;
    if(esp_cache_msync((void *)aligned,BLOCKS*BLOCK_BYTES,ESP_CACHE_MSYNC_FLAG_DIR_C2M|ESP_CACHE_MSYNC_FLAG_INVALIDATE)!=ESP_OK) {
        heap_caps_free(next);return HAL_IO;
    }
    for(unsigned i=0;i<BLOCKS;i++)buffers[i]=(uint16_t *)(aligned+i*BLOCK_BYTES);
    descriptors=next;borrowed_ring=1;return ERR_OK;
}
static void release_ring(void)
{
    if(!borrowed_ring)for(unsigned i=0;i<BLOCKS;i++)if(buffers[i])heap_caps_free(buffers[i]);
    heap_caps_free(descriptors);descriptors=NULL;
    memset(buffers,0,sizeof buffers);borrowed_ring=0;
}
#endif
static uint8_t peripheral_on,connected,running,source_on;
#if CONFIG_PM_ENABLE
static esp_pm_lock_handle_t sleep_lock;
static uint8_t sleep_locked;
#endif
static uint16_t rows,offset,leased_rows;
static unsigned reading;
static uint32_t rate,phase;
static DRAM_ATTR _Atomic unsigned sampler_dma_failure;
static bool IRAM_ATTR sampler_descriptor_error(gdma_channel_handle_t channel,gdma_event_data_t *event,void *arg)
{
    (void)channel;(void)event;(void)arg;atomic_store_explicit(&sampler_dma_failure,HAL_IO,memory_order_release);return false;
}
#if defined(SBB_EXPERIMENT_SAMPLER_ALLOC_TRANSACTION) && SBB_EXPERIMENT_SAMPLER_ALLOC_TRANSACTION
/* No hardware owns this group yet. Publish only a complete ring so failed
 * admission cannot progressively consume DMA memory across later attempts. */
static ErrorCode allocate_ring(void)
{
    if(descriptors)return ERR_OK; /* Only complete groups are published. */
    dma_descriptor_t *next_descriptors=heap_caps_aligned_alloc(
        64,BLOCKS*sizeof *next_descriptors,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA);
    if(!next_descriptors)return SYS_OUT_OF_MEMORY;
    uint16_t *next_buffers[BLOCKS]={0};
    for(unsigned i=0;i<BLOCKS;++i) {
        next_buffers[i]=heap_caps_aligned_alloc(
            64,BLOCK_BYTES,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA);
        if(!next_buffers[i]) {
            for(unsigned j=0;j<i;++j)heap_caps_free(next_buffers[j]);
            heap_caps_free(next_descriptors);
            return SYS_OUT_OF_MEMORY;
        }
    }
    for(unsigned i=0;i<BLOCKS;++i)buffers[i]=next_buffers[i];
    descriptors=next_descriptors;
    return ERR_OK;
}
#endif
static ErrorCode start_digital(uint16_t requested_rows,uint32_t requested_rate
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    ,const HalSamplerWorkspace *workspace
#endif
)
{
    if(!requested_rows || !requested_rate || requested_rate>D9_DIGITAL_RATE_HZ)return HAL_INVALID_PARAM;
    if(dma || peripheral_on)return HAL_BUSY;
#if defined(SBB_EXPERIMENT_SAMPLER_ALLOC_TRANSACTION) && SBB_EXPERIMENT_SAMPLER_ALLOC_TRANSACTION
    ErrorCode allocation_status=
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
        workspace&&workspace->data?allocate_borrowed(workspace):
#endif
        allocate_ring();
    if(allocation_status!=ERR_OK)return allocation_status;
#else
    if(!descriptors)descriptors=heap_caps_aligned_alloc(64,BLOCKS*sizeof *descriptors,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA);
    if(!descriptors)return SYS_OUT_OF_MEMORY;
    for(unsigned i=0;i<BLOCKS;++i) {
        if(!buffers[i])buffers[i]=heap_caps_aligned_alloc(64,BLOCK_BYTES,MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA);
        if(!buffers[i])return SYS_OUT_OF_MEMORY;
    }
#endif
    memset(descriptors,0,BLOCKS*sizeof *descriptors);
    for(unsigned i=0;i<BLOCKS;++i) {
        descriptors[i].dw0.size=BLOCK_BYTES;descriptors[i].buffer=buffers[i];
        descriptors[i].next=&descriptors[(i+1)%BLOCKS];descriptors[i].dw0.owner=1;
    }
    rows=requested_rows;rate=requested_rate;phase=offset=reading=0;atomic_store(&sampler_dma_failure,ERR_OK);
    gdma_channel_alloc_config_t allocation={.direction=GDMA_CHANNEL_DIRECTION_RX};
    allocation.flags.isr_cache_safe=true;
    esp_err_t err=gdma_new_ahb_channel(&allocation,&dma);
    if(err!=ESP_OK)return SYS_OUT_OF_MEMORY;
    if(gdma_connect(dma,GDMA_MAKE_TRIGGER(GDMA_TRIG_PERIPH_CAM,0))!=ESP_OK)return HAL_IO;
    connected=1;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    if(borrowed_ring) {
        gdma_transfer_config_t transfer={.max_data_burst_size=64,.access_ext_mem=true};
        size_t internal_alignment,external_alignment;
        if(gdma_config_transfer(dma,&transfer)!=ESP_OK||
           gdma_get_alignment_constraints(dma,&internal_alignment,&external_alignment)!=ESP_OK)return HAL_IO;
        if(!external_alignment||external_alignment>HAL_SAMPLER_DIGITAL_WORKSPACE_ALIGN||
           (uintptr_t)buffers[0]%external_alignment||BLOCK_BYTES%external_alignment)return HAL_INVALID_PARAM;
    }
#endif
    gdma_strategy_config_t strategy={.owner_check=true,.auto_update_desc=true};
    gdma_rx_event_callbacks_t callbacks={.on_descr_err=sampler_descriptor_error};
    if(gdma_apply_strategy(dma,&strategy)!=ESP_OK ||
       gdma_register_rx_event_callbacks(dma,&callbacks,NULL)!=ESP_OK)return HAL_IO;
#if CONFIG_PM_ENABLE
    if(!sleep_lock && esp_pm_lock_create(ESP_PM_NO_LIGHT_SLEEP,0,"sampler",&sleep_lock)!=ESP_OK)return SYS_OUT_OF_MEMORY;
    if(esp_pm_lock_acquire(sleep_lock)!=ESP_OK)return HAL_IO;
    sleep_locked=1;
#endif
    if(esp_clk_tree_enable_src((soc_module_clk_t)CAM_CLK_SRC_PLL160M,true)!=ESP_OK)return HAL_IO;
    source_on=1;
    periph_module_enable(PERIPH_LCD_CAM_MODULE);peripheral_on=1;
    periph_module_reset(PERIPH_LCD_CAM_MODULE);
    cam_ll_select_clk_src(0,CAM_CLK_SRC_PLL160M);cam_ll_set_group_clock_coeff(0,160,0,0);
    for(unsigned row=0;row<BOARD_ROW_COUNT;++row) {
        int pin=GPIO_MATRIX_CONST_ZERO_INPUT;
        if(rows&(1u<<row)) {
            pin=board_rows[row].mcu_pin;
            if(gpio_input_enable((gpio_num_t)pin)!=ESP_OK)return HAL_IO;
        }
        esp_rom_gpio_connect_in_signal(pin,CAM_DATA_IN0_IDX+row,false);
    }
    if(gpio_set_direction((gpio_num_t)BOARD_CAPTURE_CLOCK_GPIO,GPIO_MODE_INPUT_OUTPUT)!=ESP_OK)return HAL_IO;
    esp_rom_gpio_connect_out_signal(BOARD_CAPTURE_CLOCK_GPIO,CAM_CLK_IDX,false,false);
    esp_rom_gpio_connect_in_signal(BOARD_CAPTURE_CLOCK_GPIO,CAM_PCLK_IDX,false);
    esp_rom_gpio_connect_in_signal(GPIO_MATRIX_CONST_ONE_INPUT,CAM_H_ENABLE_IDX,false);
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    /* vh_de_mode=0 still requires the separate HSYNC input high. */
    esp_rom_gpio_connect_in_signal(GPIO_MATRIX_CONST_ONE_INPUT,CAM_H_SYNC_IDX,false);
#endif
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    esp_rom_gpio_connect_in_signal(GPIO_MATRIX_CONST_ZERO_INPUT,CAM_V_SYNC_IDX,false);
#else
    esp_rom_gpio_connect_in_signal(GPIO_MATRIX_CONST_ONE_INPUT,CAM_V_SYNC_IDX,false);
#endif
    cam_ll_enable_stop_signal(CAM_LL_GET_HW(0),true);
    cam_ll_enable_vsync_generate_eof(CAM_LL_GET_HW(0),false);
    cam_ll_enable_vsync_filter(CAM_LL_GET_HW(0),false);
    cam_ll_set_input_data_width(CAM_LL_GET_HW(0),16);
    cam_ll_set_vh_de_mode(CAM_LL_GET_HW(0),false);
    cam_ll_enable_rgb_yuv_convert(CAM_LL_GET_HW(0),false);
    cam_ll_reverse_dma_data_bit_order(CAM_LL_GET_HW(0),false);
    cam_ll_swap_dma_data_byte_order(CAM_LL_GET_HW(0),true);
    /* Hardware byte count encodes N-1; Espressif esp32-camera S3 ll_cam.c. */
    cam_ll_set_recv_data_bytelen(CAM_LL_GET_HW(0),BLOCK_BYTES-1u);
    cam_ll_reset(CAM_LL_GET_HW(0));cam_ll_fifo_reset(CAM_LL_GET_HW(0));
    atomic_thread_fence(memory_order_release);
    if(gdma_reset(dma)!=ESP_OK || gdma_start(dma,(intptr_t)descriptors)!=ESP_OK)return HAL_IO;
    cam_ll_start(CAM_LL_GET_HW(0));
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    /* Uniform master-style capture: enable after the clock is running, then
     * keep both sync inputs high; byte-count EOF preserves the cyclic stream. */
    esp_rom_delay_us(10);
    esp_rom_gpio_connect_in_signal(GPIO_MATRIX_CONST_ONE_INPUT,CAM_V_SYNC_IDX,false);
#endif
    running=1;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE && defined(SBB_DIAG_RADIO_START_REASON) && SBB_DIAG_RADIO_START_REASON
    if(borrowed_ring)++digital_workspace_diag.loan_starts;else ++digital_workspace_diag.owned_starts;
    digital_workspace_diag.last_begin=(uint32_t)(uintptr_t)buffers[0];digital_workspace_diag.last_bytes=BLOCKS*BLOCK_BYTES;
    memset((void *)digital_workspace_diag.snapshot,0,sizeof digital_workspace_diag.snapshot);
    digital_snapshot_at=(uint64_t)esp_timer_get_time()+100000u;
#endif
    return ERR_OK;
}
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
ErrorCode sampler_digital_start(uint16_t requested_rows,uint32_t requested_rate)
{return sampler_digital_start_with_workspace(requested_rows,requested_rate,NULL);}
ErrorCode sampler_digital_start_with_workspace(uint16_t requested_rows,uint32_t requested_rate,
    const HalSamplerWorkspace *workspace)
#else
ErrorCode sampler_digital_start(uint16_t requested_rows,uint32_t requested_rate)
#endif
{
    if(dma || peripheral_on || source_on || leased_rows)return HAL_BUSY;
    ErrorCode err=platform_row_digital_claim(requested_rows);if(err!=ERR_OK)return err;
    leased_rows=requested_rows;
    err=start_digital(requested_rows,requested_rate
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
        ,workspace
#endif
    );
    if(err!=ERR_OK)while(sampler_digital_stop()==HAL_BUSY)vTaskDelay(1);
    return err;
}
ErrorCode sampler_digital_read(uint16_t *samples,uint16_t max,uint16_t *count)
{
    if(!samples || !max || !count)return HAL_INVALID_PARAM;
    *count=0;ErrorCode err=(ErrorCode)atomic_load_explicit(&sampler_dma_failure,memory_order_acquire);
    if(err!=ERR_OK)return err;
    if(!running)return HAL_BUSY;
    volatile dma_descriptor_t *descriptor=&descriptors[reading];
    if(descriptor->dw0.owner) {
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE && defined(SBB_DIAG_RADIO_START_REASON) && SBB_DIAG_RADIO_START_REASON
        observe_waiting_source((uint32_t)descriptor->dw0.size|((uint32_t)descriptor->dw0.length<<12)|((uint32_t)descriptor->dw0.owner<<31));
#endif
        return HAL_BUSY;
    }
    atomic_thread_fence(memory_order_acquire);
    if(descriptor->dw0.err_eof || descriptor->dw0.length!=BLOCK_BYTES)return HAL_IO;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    if(borrowed_ring&&!offset) {
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
        uint64_t sync_at=(uint64_t)esp_timer_get_time();
#endif
        esp_err_t sync=esp_cache_msync(buffers[reading],BLOCK_BYTES,ESP_CACHE_MSYNC_FLAG_DIR_M2C);
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
        sampler_stage_note(2,sync_at);
#endif
        if(sync!=ESP_OK)return HAL_IO;
    }
#endif
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
    uint64_t transform_at=(uint64_t)esp_timer_get_time();
#endif
#if defined(SBB_EXPERIMENT_SAMPLER_NATIVE_BLOCK) && SBB_EXPERIMENT_SAMPLER_NATIVE_BLOCK
    if(rate==NATIVE_HZ) {
        /* Native rate never discards a sample. Keep phase unchanged, exactly
         * as adding then subtracting NATIVE_HZ in the scalar loop. */
        uint16_t n=(uint16_t)(BLOCK_SAMPLES-offset);if(n>max)n=max;
        const uint16_t *source=buffers[reading]+offset;
        uint16_t mask=rows;
        for(unsigned i=0;i<n;++i)samples[i]=source[i]&mask;
        offset+=n;*count=n;
    } else
#endif
    while(offset<BLOCK_SAMPLES && *count<max) {
        uint16_t value=buffers[reading][offset++];phase+=rate;
        if(phase>=NATIVE_HZ) {phase-=NATIVE_HZ;samples[(*count)++]=value&rows;}
    }
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
    sampler_stage_note(1,transform_at);
#endif
    if(offset==BLOCK_SAMPLES) {
        descriptor->dw0.length=0;descriptor->dw0.err_eof=0;descriptor->dw0.suc_eof=0;
        atomic_thread_fence(memory_order_release);descriptor->dw0.owner=1;
        reading=(reading+1)%BLOCKS;offset=0;
    }
    err=(ErrorCode)atomic_load_explicit(&sampler_dma_failure,memory_order_acquire);
    if(err!=ERR_OK) {*count=0;return err;}
    return *count?ERR_OK:HAL_BUSY;
}
ErrorCode sampler_digital_stop(void)
{
    if(peripheral_on)cam_ll_stop(CAM_LL_GET_HW(0));
    running=0;
    if(dma) {
        if(gdma_stop(dma)!=ESP_OK)return HAL_BUSY;
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
        /* Stop requests link retirement; reset also clears pending RX FIFO/FSM
         * before deleting the channel and releasing owned or borrowed storage. */
        if(gdma_reset(dma)!=ESP_OK)return HAL_BUSY;
#endif
        if(connected) {if(gdma_disconnect(dma)!=ESP_OK)return HAL_BUSY;connected=0;}
        if(gdma_del_channel(dma)!=ESP_OK)return HAL_BUSY;
        dma=NULL;
    }
    if(peripheral_on) {
        gpio_reset_pin((gpio_num_t)BOARD_CAPTURE_CLOCK_GPIO);
        periph_module_disable(PERIPH_LCD_CAM_MODULE);peripheral_on=0;
    }
    if(source_on) {
        if(esp_clk_tree_enable_src((soc_module_clk_t)CAM_CLK_SRC_PLL160M,false)!=ESP_OK)return HAL_BUSY;
        source_on=0;
    }
#if CONFIG_PM_ENABLE
    if(sleep_locked) {if(esp_pm_lock_release(sleep_lock)!=ESP_OK)return HAL_BUSY;sleep_locked=0;}
#endif
    #if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    /* DMA is stopped, disconnected and deleted. No descriptor can retain the
     * loan, and owned fallback buffers must not consume later radio headroom. */
    release_ring();
#endif
    if(leased_rows){platform_row_digital_release(leased_rows);leased_rows=0;}
    return ERR_OK;
}
