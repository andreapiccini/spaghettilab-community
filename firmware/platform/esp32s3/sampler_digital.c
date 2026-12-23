/** MEAS-03: cyclic LCD_CAM/GDMA, without per-block stop/reset gaps.
 * RX descriptors remain CPU-owned until completely consumed. Falling behind
 * stops acquisition with a descriptor error instead of overwriting history.
 * Native 1 MHz is phase-decimated. Electrical timing/byte order await bench.
 */
#include <stdatomic.h>
#include <string.h>
#include "esp_attr.h"
#include "esp_heap_caps.h"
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
static ErrorCode start_digital(uint16_t requested_rows,uint32_t requested_rate)
{
    if(!requested_rows || !requested_rate || requested_rate>D9_DIGITAL_RATE_HZ)return HAL_INVALID_PARAM;
    if(dma || peripheral_on)return HAL_BUSY;
#if defined(SBB_EXPERIMENT_SAMPLER_ALLOC_TRANSACTION) && SBB_EXPERIMENT_SAMPLER_ALLOC_TRANSACTION
    ErrorCode allocation_status=allocate_ring();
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
    esp_rom_gpio_connect_in_signal(GPIO_MATRIX_CONST_ONE_INPUT,CAM_V_SYNC_IDX,false);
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
    cam_ll_start(CAM_LL_GET_HW(0));running=1;return ERR_OK;
}
ErrorCode sampler_digital_start(uint16_t requested_rows,uint32_t requested_rate)
{
    if(dma || peripheral_on || source_on || leased_rows)return HAL_BUSY;
    ErrorCode err=platform_row_digital_claim(requested_rows);if(err!=ERR_OK)return err;
    leased_rows=requested_rows;
    err=start_digital(requested_rows,requested_rate);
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
    if(descriptor->dw0.owner)return HAL_BUSY;
    atomic_thread_fence(memory_order_acquire);
    if(descriptor->dw0.err_eof || descriptor->dw0.length!=BLOCK_BYTES)return HAL_IO;
    while(offset<BLOCK_SAMPLES && *count<max) {
        uint16_t value=buffers[reading][offset++];phase+=rate;
        if(phase>=NATIVE_HZ) {phase-=NATIVE_HZ;samples[(*count)++]=value&rows;}
    }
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
    if(leased_rows){platform_row_digital_release(leased_rows);leased_rows=0;}
    return ERR_OK;
}
