#include "Inf_WS2812.h"
// LED Strip object handle
led_strip_handle_t led_strip;

void Inf_WS2812_Init(void){
    // LED strip general initialization, according to your led board design
    led_strip_config_t strip_config = {
        .strip_gpio_num = 46, // The GPIO that connected to the LED strip's data line
        .max_leds = 2,      // led灯的个数
        .led_model = LED_MODEL_WS2812,        // led灯类型
        .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB, // The color order of the strip: GRB
        .flags = {
            .invert_out = false, // 不翻转输出
        }
    };

    // LED strip backend configuration: RMT
    led_strip_rmt_config_t rmt_config = {
        .clk_src = RMT_CLK_SRC_DEFAULT,        //时钟源
        .resolution_hz =  (10 * 1000 * 1000), // RMT counter clock frequency
        .mem_block_symbols = 0, // the memory block size used by the RMT channel
        .flags = {
            .with_dma = 0,     // Using DMA can improve performance when driving more LEDs
        }
    };

    //创建RMT设备
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
}

/**
 * @brief 打开led灯
 * 
 */
void Inf_WS2812_Open(void){

    for(uint8_t i=0;i<2;i++){
        led_strip_set_pixel(led_strip, i, 247, 247, 247);
    }

    led_strip_refresh(led_strip);
}

/**
 * @brief 关闭led灯
 * 
 */
void Inf_WS2812_Close(void){

    led_strip_clear(led_strip);
}