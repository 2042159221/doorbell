#include "Inf_Key.h"

static button_handle_t key1,key2;
void Inf_Key_Init(void){

    const button_config_t btn_cfg = {0};
    button_adc_config_t btn_adc_cfg = {
        .unit_id = ADC_UNIT_1, //引脚对应的ADC编号
        .adc_channel = 7, //ADC通道号
    };

    //配置第一个按键
    btn_adc_cfg.button_index = 1; //按键编号[不能重复]
    btn_adc_cfg.min = 0; //按键被按下后最小电压
    btn_adc_cfg.max = 500; //按键被按下后最大电压
    iot_button_new_adc_device(&btn_cfg, &btn_adc_cfg, &key1);
    //配置第一个按键
    btn_adc_cfg.button_index = 2;
    btn_adc_cfg.min = 1450;
    btn_adc_cfg.max = 1850;
    iot_button_new_adc_device(&btn_cfg, &btn_adc_cfg, &key2);
}

/**
 * @brief 给按键1注册事件回调
 * 
 * @param event 
 * @param cb 
 * @param usr_data 
 */
void Inf_Key_RegisterKey1Callback(button_event_t event,button_cb_t cb ,void *usr_data ){
    iot_button_register_cb(key1,event,NULL,cb,usr_data);
}

/**
 * @brief 给按键2注册事件回调
 * 
 * @param event 
 * @param cb 
 * @param usr_data 
 */
void Inf_Key_RegisterKey2Callback(button_event_t event,button_cb_t cb ,void *usr_data ){
    iot_button_register_cb(key2,event,NULL,cb,usr_data);
}