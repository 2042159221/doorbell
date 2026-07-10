#ifndef __INF_KEY_H__
#define __INF_KEY_H__
#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/timers.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "esp_idf_version.h"
#include "esp_log.h"
#include "unity.h"
#include "iot_button.h"
#include "button_adc.h"

void Inf_Key_Init(void);

void Inf_Key_RegisterKey1Callback(button_event_t event, button_cb_t cb, void *usr_data);

void Inf_Key_RegisterKey2Callback(button_event_t event, button_cb_t cb, void *usr_data);

#endif
