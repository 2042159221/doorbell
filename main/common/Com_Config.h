#ifndef __COM_CONFIG_H__
#define __COM_CONFIG_H__
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "Com_debug.h"

typedef enum{
    MASTER_AUDIO_OPEN = 1,
    MASTER_AUDIO_CLOSE,
    VISITOR_AUDIO_OPEN,
    VISITOR_AUDIO_CLOSE,
    VIDEO_OPEN,
    VIDEO_CLOSE
}WebsocketStatus;

//公共的事件标志组
extern EventGroupHandle_t events;
//WIFI连接成功的事件标志
#define WIFI_CONNECT_SUCCESS (1 << 0)

#define HOST_NAME "192.168.51.24"
//MQTT url
#define MQTT_URL ("ws://" HOST_NAME ":8083/mqtt")

#define TOPIC_NAME "atguigu"
//视频websocket url
#define VIDEO_WEBSOCKET_URL ("ws://" HOST_NAME ":8088/ws/image")
//主人音频websocket
#define MASTER_AUDIO_WEBSOCKET_URL ("ws://" HOST_NAME ":8088/ws/from_esp/master")
//访客音频websocket
#define VISITOR_AUDIO_WEBSOCKET_URL ("ws://" HOST_NAME ":8088/ws/from_esp/visitor")
#endif
