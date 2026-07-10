#ifndef __APP_COMMUNICATION_H__
#define __APP_COMMUNICATION_H__
#include "Driver_WIFI.h"
#include "Com_Config.h"
#include "Driver_MQTT.h"
#include "Driver_Websocket.h"
#include "Inf_ES8311.h"
#include "freertos/ringbuf.h"
#include "Inf_OV2640.h"
#include "Inf_WS2812.h"
#include "Inf_Lcd.h"

void App_Communication_Init(void);
#endif
