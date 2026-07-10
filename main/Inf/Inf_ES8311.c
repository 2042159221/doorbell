#include "Inf_ES8311.h"


#define I2C_SCL_PIN 1
#define I2C_SDA_PIN 0

#define I2S_BCK_PIN 2
#define I2S_MCK_PIN 3
#define I2S_DI_PIN 4
#define I2S_WS_PIN 5
#define I2S_DO_PIN 6

#define PA_EN_PIN 7

i2s_chan_handle_t mic_handle;
i2s_chan_handle_t speaker_handle;
esp_codec_dev_handle_t play_dev;

i2c_master_bus_handle_t i2c_bus_handle;

//最后一次设置的音量
int last_volume = 60;

/**
 * @brief 初始化I2C
 */
static void Inf_ES8311_I2C_Init(void)
{
    i2c_master_bus_config_t i2c_bus_config = {0};
    i2c_bus_config.clk_source = I2C_CLK_SRC_DEFAULT; // i2c时钟
    i2c_bus_config.i2c_port = I2C_NUM_0;             // I2C端口
    i2c_bus_config.scl_io_num = I2C_SCL_PIN;
    i2c_bus_config.sda_io_num = I2C_SDA_PIN;
    i2c_bus_config.glitch_ignore_cnt = 7;
    i2c_bus_config.flags.enable_internal_pullup = true; // 是否启用内部上拉电阻
    i2c_new_master_bus(&i2c_bus_config, &i2c_bus_handle);
}
/**
 * @brief 初始化I2S
 *
 */
static void Inf_ES8311_I2S_Init(void)
{

    // I2S通道默认配置
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.auto_clear = true; // 错误数据自动清除
    // 标准I2S配置
    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),                            // 声音采样率16K
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(16, I2S_SLOT_MODE_MONO), // 使用菲利普格式 16bit位宽 单声道
        .gpio_cfg = {
            .mclk = I2S_MCK_PIN,
            .bclk = I2S_BCK_PIN,
            .ws = I2S_WS_PIN,
            .dout = I2S_DO_PIN,
            .din = I2S_DI_PIN,
        },
    };

    //创建通道
    i2s_new_channel(&chan_cfg, &speaker_handle,&mic_handle);

    //初始化通道标准模式
    i2s_channel_init_std_mode(speaker_handle, &std_cfg);
    i2s_channel_init_std_mode(mic_handle, &std_cfg);
    //开启通道
    i2s_channel_enable(speaker_handle);
    i2s_channel_enable(mic_handle);
}
/**
 * @brief 初始化编解码器
 * 
 */
static void Inf_ES8311_Codec_Init(void)
{
    //编解码器I2S配置
    audio_codec_i2s_cfg_t i2s_cfg = {
        .port = I2S_NUM_0, //I2S端口 必须与I2S初始化的时候指定的端口一样
        .rx_handle = mic_handle,
        .tx_handle = speaker_handle,
    };
    //创建I2S数据接口
    const audio_codec_data_if_t *data_if = audio_codec_new_i2s_data(&i2s_cfg);

    //I2C配置
    audio_codec_i2c_cfg_t i2c_cfg = {
        .port = I2C_NUM_0, //I2C端口 必须与I2C初始化时候指定的端口一样
        .addr = ES8311_CODEC_DEFAULT_ADDR, //I2C地址
        .bus_handle = i2c_bus_handle, //i2c句柄
    };

    //创建I2C控制接口
    const audio_codec_ctrl_if_t *out_ctrl_if = audio_codec_new_i2c_ctrl(&i2c_cfg);

    //创建GPIO接口
    const audio_codec_gpio_if_t *gpio_if = audio_codec_new_gpio();

    //编解码器配置
    es8311_codec_cfg_t es8311_cfg = {
        .ctrl_if = out_ctrl_if,
        .gpio_if = gpio_if,
        .pa_pin = PA_EN_PIN, //PA使能引脚
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_BOTH, //ES8311需要同时支持输入[麦克风]和输出[扬声器]
        .use_mclk = true,
    };
    //创建编码器
    const audio_codec_if_t *codec_if = es8311_codec_new(&es8311_cfg);

    // New output codec device
    esp_codec_dev_cfg_t dev_cfg = {
        .codec_if = codec_if,
        .data_if = data_if,
        .dev_type = ESP_CODEC_DEV_TYPE_IN_OUT, //设备类型: 输入也输出
    };
    //创建设备
    play_dev = esp_codec_dev_new(&dev_cfg);

    //设置输出音量
    esp_codec_dev_set_out_vol(play_dev, last_volume);
    //设置输入增益
    esp_codec_dev_set_in_gain(play_dev, 30.0);

}
void Inf_ES8311_Init(void)
{
    // 1、初始化I2C
    Inf_ES8311_I2C_Init();
    // 2、初始化I2S
    Inf_ES8311_I2S_Init();
    // 3、初始化编解码器
    Inf_ES8311_Codec_Init();
}
/**
 * @brief 打开设备
 * 
 * @return int 
 */
int Inf_ES8311_Open(void){

    esp_codec_dev_sample_info_t fs = {
        .sample_rate = 16000, //采样率 要和之前配置的一样
        .channel = 1, //通道数
        .channel_mask = ESP_CODEC_DEV_MAKE_CHANNEL_MASK(0),
        .bits_per_sample = 16, //采样位数
    };
    return esp_codec_dev_open(play_dev, &fs);
}
/**
 * @brief 关闭设备
 * 
 * @return int 
 */
int Inf_ES8311_Close(void){
    return esp_codec_dev_close(play_dev);
}
/**
 * @brief 读取麦克风数据
 * 
 * @param datas 
 * @param len 
 * @return int 
 */
int Inf_ES8311_Read(uint8_t* datas, int len){
    if( datas && len){

        return esp_codec_dev_read(play_dev, datas, len);
    }

    return ESP_CODEC_DEV_INVALID_ARG;
}
/**
 * @brief 播放声音到扬声器
 * 
 * @param datas 
 * @param len 
 * @return int 
 */
int Inf_ES8311_Write(uint8_t* datas, int len){
    if( datas && len){

        return esp_codec_dev_write(play_dev, datas, len);
    }

    return ESP_CODEC_DEV_INVALID_ARG;
}
/**
 * @brief 设置静音
 * 
 * @param mute 
 */
void Inf_ES8311_SetMute(bool mute){

    if(mute){
        //设置输出音量
        esp_codec_dev_set_out_vol(play_dev, 0);
    }else{
        esp_codec_dev_set_out_vol(play_dev, last_volume);
    }
}
/**
 * @brief 设置音量
 * 
 * @param volume 
 */
void Inf_ES8311_SetVolume(int volume){
    last_volume = volume;
    esp_codec_dev_set_out_vol(play_dev, volume);
}