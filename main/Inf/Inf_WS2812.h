#ifndef __INF_WS2812_H__
#define __INF_WS2812_H__
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"
#include "esp_log.h"
#include "esp_err.h"

void Inf_WS2812_Init(void);
void Inf_WS2812_Open(void);
void Inf_WS2812_Close(void);
#endif
