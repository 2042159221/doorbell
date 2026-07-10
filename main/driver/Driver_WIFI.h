#ifndef __DRIVER_WIFI_H__
#define __DRIVER_WIFI_H__

#include <stdio.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/event_groups.h>
#include <esp_log.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <nvs_flash.h>
#include <wifi_provisioning/manager.h>
#include <wifi_provisioning/scheme_ble.h>
#include "qrcode.h"

typedef void (*WIFI_ConnectedCallback)(void);


void Driver_WIFI_Init(void);

void Driver_WIFI_ResetProvision(void);

void Driver_WIFI_RegisterCallback(WIFI_ConnectedCallback cb);

#endif
