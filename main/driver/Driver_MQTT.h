#ifndef __DRIVER_MQTT_H__
#define __DRIVER_MQTT_H__
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "esp_wifi.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"
#include "lwip/sockets.h"
#include "lwip/dns.h"
#include "lwip/netdb.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "Com_Config.h"

typedef void (*MQTTConnectCallback)(void);
typedef void (*MQTTReceiveHandle)(char*, int);

void Driver_MQTT_Init(void);
/**
 * @brief 注册MQTT回调
 * 
 * @param ccb 
 * @param rcb 
 */
void Driver_MQTT_RegisterCallback( MQTTConnectCallback ccb, MQTTReceiveHandle rcb);

void Driver_MQTT_Subscribe(char *topicName);
#endif
