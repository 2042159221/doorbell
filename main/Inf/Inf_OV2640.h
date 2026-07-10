#ifndef __INF_OV2640_H__
#define __INF_OV2640_H__
#include "esp_camera.h"
#include "sdkconfig.h"
#include <esp_log.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <sys/param.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "Com_debug.h"

void Inf_OV2640_Init(void);
void Inf_OV2640_GetPicture(uint8_t **buf, size_t *size);
void Inf_OV2640_free(void);
#endif
