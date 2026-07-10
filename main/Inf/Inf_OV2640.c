#include "Inf_OV2640.h"

camera_fb_t* pic = NULL;

static camera_config_t camera_config = {
    .pin_pwdn = -1,
    .pin_reset = -1,
    .pin_xclk = 37,
    .pin_sccb_sda = 0, //I2C SDA引脚
    .pin_sccb_scl = 1, //I2C SCL引脚
    .pin_d7 = 38,
    .pin_d6 = 36,
    .pin_d5 = 35,
    .pin_d4 = 33,
    .pin_d3 = 10,
    .pin_d2 = 12,
    .pin_d1 = 11,
    .pin_d0 = 9,
    .pin_vsync = 41,
    .pin_href = 39,
    .pin_pclk = 34,
    .xclk_freq_hz = 20000000,
    .ledc_timer = LEDC_TIMER_0, //用于生成XCLK的定时器和通道
    .ledc_channel = LEDC_CHANNEL_0,
    .pixel_format = PIXFORMAT_JPEG, //数据输出格式
    .frame_size = FRAMESIZE_QVGA,    //图片尺寸
    .jpeg_quality = 12, //图片质量[0-63],值越小质量越高
    .fb_count = 1,       //缓冲区个数
    .fb_location = CAMERA_FB_IN_DRAM, //缓冲区的位置
    .grab_mode = CAMERA_GRAB_LATEST, //获取最新数据
};

void Inf_OV2640_Init(void){

    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK)
    {
        MY_LOGE("Camera Init Failed");
    }else{
        MY_LOGE("Camera Init success");
    }
}
/**
 * @brief 获取图片
 * 
 */
void Inf_OV2640_GetPicture(uint8_t** buf,size_t* size){
    pic = esp_camera_fb_get();
    *size = 0;
    if( pic && pic->format ==  PIXFORMAT_JPEG){
        *buf = pic->buf;
        *size = pic->len;
    }

}
/**
 * @brief 回收图片内存
 * 
 */
void Inf_OV2640_free(void){
    if(pic){

        esp_camera_fb_return(pic);
        pic = NULL;
    }
}