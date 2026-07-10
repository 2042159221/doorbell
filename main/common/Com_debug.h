#ifndef __COM_DEBUG_H__
#define __COM_DEBUG_H__ 
#include "esp_log.h"
#include "string.h"
#include "stdio.h"

extern char TAG[100];

#define DEBUG

#ifdef DEBUG
    //使用我们的日志系统
#define FILE_NAME (strrchr( __FILE__, '/') ? strrchr( __FILE__, '/') + 1 : __FILE__)

#define MY_LOGE(format,...) { \
    sprintf(TAG,"%s:%d ",FILE_NAME,__LINE__); \
    ESP_LOGE(TAG,format,##__VA_ARGS__); \
}

#define MY_LOGW(format,...) { \
    sprintf(TAG,"%s:%d ",FILE_NAME,__LINE__); \
    ESP_LOGW(TAG,format,##__VA_ARGS__); \
}

#define MY_LOGI(format,...) { \
    sprintf(TAG,"%s:%d ",FILE_NAME,__LINE__); \
    ESP_LOGI(TAG,format,##__VA_ARGS__); \
}
#else
    //不使用
    #define MY_LOGI(format,...) 
    #define MY_LOGW(format,...) 
    #define MY_LOGE(format,...) 
#endif

#endif