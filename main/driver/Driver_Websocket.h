#ifndef __DRIVER_WEBSOCKET_H__
#define __DRIVER_WEBSOCKET_H__

#include <stdio.h>
#include "esp_wifi.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_crt_bundle.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "esp_log.h"
#include "esp_websocket_client.h"
#include "esp_event.h"
#include <cJSON.h>

typedef void (*WebsocketReceiveHandle)(char*,int  );

void Driver_Websocket_Create(char *url, esp_websocket_client_handle_t *client);
void Driver_Websocket_RegisterEvent(esp_websocket_client_handle_t *client);
void Driver_Websocket_Start(esp_websocket_client_handle_t *client);
void Driver_Websocoket_Stop(esp_websocket_client_handle_t *client);
bool Driver_Websocket_IsConnected(esp_websocket_client_handle_t *client);
void Driver_Websocket_SendBinarry(esp_websocket_client_handle_t *client, char *data, int len);
void Driver_Websocket_RegisterCallback(WebsocketReceiveHandle cb);
#endif
