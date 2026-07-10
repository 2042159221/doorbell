#ifndef __INF_LCD_H__
#define __INF_LCD_H__
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_timer.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_lcd_panel_st7789.h"
#include "string.h"
#include <string.h>
#include "jpeg_decoder.h"
#include "esp_check.h"
#include "Com_debug.h"

void Inf_Lcd_Init(void);

/**
 * @brief 刷屏
 * 
 * @param color 
 */
void Inf_Lcd_Refernsh(uint16_t color);

void Inf_Lcd_ShowImage(uint8_t *img, size_t size);

#endif
