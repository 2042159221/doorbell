#include "App_KeyRinging.h"

//_binarry_目录名_文件名_后缀_start : 指向指定二进制文件的开头
//_binarry_目录名_文件名_后缀_end : 指向指定二进制文件的结尾
extern uint8_t dingdong_start[] asm("_binary_dingdong_pcm_start");
extern uint8_t dingdong_end[]   asm("_binary_dingdong_pcm_end");

static void App_KeyRinging_KeyCallback(void *button_handle, void *usr_data);

void App_KeyRinging_Init(void){


    //初始化ES8311
    Inf_ES8311_Init();
    //初始化按键
    Inf_Key_Init();
    //注册回调
    Inf_Key_RegisterKey1Callback(BUTTON_SINGLE_CLICK,App_KeyRinging_KeyCallback,NULL);

}

/**
 * @brief 按键回调
 * 
 * @param button_handle 
 * @param usr_data 
 */
void App_KeyRinging_KeyCallback(void *button_handle, void *usr_data){

    //响铃
    //打开ES8311准备播放声音
    Inf_ES8311_Open();
    //播放铃声
    Inf_ES8311_Write(dingdong_start, dingdong_end - dingdong_start);
    //关闭ES8311
    Inf_ES8311_Close();
}