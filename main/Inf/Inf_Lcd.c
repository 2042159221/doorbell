#include "Inf_Lcd.h"

// Using SPI2 in the example
#define LCD_HOST  SPI2_HOST

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////// Please update the following configuration according to your LCD spec //////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define LCD_PIXEL_CLOCK_HZ     (20 * 1000 * 1000)
#define LCD_BK_LIGHT_ON_LEVEL  1
#define LCD_BK_LIGHT_OFF_LEVEL !EXAMPLE_LCD_BK_LIGHT_ON_LEVEL
#define PIN_NUM_SCLK           47
#define PIN_NUM_MOSI           48
#define PIN_NUM_MISO           18
#define PIN_NUM_LCD_DC         45
#define PIN_NUM_LCD_CS         21
#define PIN_NUM_BK_LIGHT       40

#define LCD_H_RES              320
#define LCD_V_RES              240

// Bit number used to represent command and parameter
#define LCD_CMD_BITS           8
#define LCD_PARAM_BITS         8

#define LVGL_TICK_PERIOD_MS    2
#define LVGL_TASK_MAX_DELAY_MS 500
#define LVGL_TASK_MIN_DELAY_MS 1
#define LVGL_TASK_STACK_SIZE   (4 * 1024)
#define LVGL_TASK_PRIORITY     2

uint8_t* buffer  = NULL;
esp_lcd_panel_handle_t panel_handle = NULL;
QueueHandle_t semaph ;

/**
 * @brief 颜色数据传输完成的回调
 * 
 * @param panel_io 
 * @param edata 
 * @param user_ctx 
 * @return true 
 * @return false 
 */
bool Inf_Lcd_Callback(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx){

    //释放信号量,告知数据传输完成
    xSemaphoreGive(semaph);

    return true;
}

void Inf_Lcd_Init(void){

    //配置背光引脚
    gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << PIN_NUM_BK_LIGHT
    };
    gpio_config(&bk_gpio_config);

    //配置SPI
    spi_bus_config_t buscfg = {
        .sclk_io_num = PIN_NUM_SCLK,
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = PIN_NUM_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_H_RES * 30 * sizeof(uint16_t), //一次最大传输大小60行
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &buscfg, SPI_DMA_CH_AUTO));


    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = PIN_NUM_LCD_DC,
        .cs_gpio_num = PIN_NUM_LCD_CS,
        .pclk_hz = LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = LCD_CMD_BITS,
        .lcd_param_bits = LCD_PARAM_BITS,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    // Attach the LCD to the SPI bus
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_HOST, &io_config, &io_handle));


    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = -1,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB, //RGB数据类型
        .bits_per_pixel = 16, //颜色大小
    };

    esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle);
    //复位
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
    //lcd初始化
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
    //是否镜像
    //ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel_handle, true, false));
    //交换xy轴
    esp_lcd_panel_swap_xy(panel_handle, true);
    //开启屏幕显示
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));
    //开启背光
    gpio_set_level(PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_ON_LEVEL);

    //创建一个信号量[默认释放]
    vSemaphoreCreateBinary(semaph);

    esp_lcd_panel_io_callbacks_t event = {
        .on_color_trans_done = Inf_Lcd_Callback
    };
    esp_lcd_panel_io_register_event_callbacks(io_handle,&event,NULL);
    //用于存储整个屏幕颜色的缓冲
    buffer =  (uint8_t*)heap_caps_malloc( LCD_H_RES * LCD_V_RES * sizeof(uint16_t) ,MALLOC_CAP_SPIRAM);
    memset(buffer,0,LCD_H_RES * LCD_V_RES * sizeof(uint16_t));

    
}


/**
 * @brief 刷屏
 * 
 * @param color 
 */
void Inf_Lcd_Refernsh(uint16_t color){

    uint16_t* buf = (uint16_t*)buffer;

    for( uint32_t i = 0; i< LCD_H_RES * LCD_V_RES ; i ++ ){
        buf[i] = (( color << 8 ) | (color >> 8));  //因为ESP32是小端序 SPI是大端序 导致颜色本来是红色的变成蓝色了
    }

    //分批写入lcd,如果整个屏幕数据一次写入会导致看门狗触发
    for( uint16_t i=0;i < LCD_V_RES ; i += 10 ){

        //获取信号量,等待上一个批次颜色数据传输完成
        xSemaphoreTake(semaph,portMAX_DELAY);
        //开始写入颜色数据
        esp_lcd_panel_draw_bitmap(panel_handle,i,0, i  + 10 ,LCD_H_RES,&buf[240 * i]);

    }
}

/**
 * @brief 显示图片到lcd
 * 
 * @param img 
 * @param size 
 */
void Inf_Lcd_ShowImage(uint8_t* img, size_t size){

    //对jpeg图片解码 转成RGB565数据
    esp_jpeg_image_cfg_t jpeg_cfg = {
        .indata = img, //需要解码的图片
        .indata_size = size, //图片大小
        .out_format = JPEG_IMAGE_FORMAT_RGB565, //解码后的数据格式
        .outbuf = buffer, //输出的RGB565数据存储位置
        .outbuf_size = LCD_H_RES * LCD_V_RES * sizeof(uint16_t), //输出缓冲的大小
        .out_scale = JPEG_IMAGE_SCALE_0, //不缩放
        .flags = {
            .swap_color_bytes = 1, //交换颜色的字节
        }
    };

    esp_jpeg_image_output_t outimg;
    esp_jpeg_decode(&jpeg_cfg, &outimg);

    uint16_t* bu = (uint16_t*)buffer;
    //分批写入lcd,如果整个屏幕数据一次写入会导致看门狗触发
    for( uint16_t i=0;i < LCD_V_RES ; i += 40 ){

        //获取信号量,等待上一个批次颜色数据传输完成
        xSemaphoreTake(semaph,portMAX_DELAY);
        //开始写入颜色数据
        esp_lcd_panel_draw_bitmap(panel_handle, 0, i, LCD_H_RES, i + 40,&bu[LCD_H_RES * i]);

    }
}