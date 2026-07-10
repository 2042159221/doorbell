/*
 * SPDX-FileCopyrightText: 2010-2022 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */


#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "Com_debug.h"
#include "App_KeyRinging.h"
#include "App_Communication.h"

void app_main(void)
{

    //我当前ESP-IDF版本是5.3.3 OV2640只有ESP-IDF>=5.4的时候才会使用新版本的I2C驱动
    //所以我的OV2640当前使用的是旧版本的I2C驱动,此时会直接报错重启
    //解决方案有两个: 
    //  1、升级ESP-IDF到5.4以上
    //  2、注释esp-idf-v5.3.3\components\driver\i2c.c的1723行
    // OV2640的初始化必须在ES8311初始化前面,原因:
    //      OV2640使用的旧版本I2C驱动,ES8311使用的是新版本I2C驱动
    //      旧版本I2C驱动在初始化的时候,如果发现之前已经初始化过,不会覆盖
    //      新版本I2C驱动在初始化的时候,发现之前初始化过会覆盖I2C配置,不会影响之前的初始化
    App_Communication_Init();
    App_KeyRinging_Init();

    

    // uint8_t* pic = NULL;
    // size_t size = 0;
    // while(1){
    //     Inf_OV2640_GetPicture(&pic,&size);

    //     if(size > 0){
    //         MY_LOGE("获取到图片..");
    //         Inf_OV2640_free();
    //     }

    //     vTaskDelay(10);
    // }
 
}
