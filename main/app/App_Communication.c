#include "App_Communication.h"

static void App_Commucation_WIFIConnectedCallback(void);
static void App_Communication_MQTTConncectedCallback(void);
static void App_Communication_MQTTReceiveDataCallback(char *data, int len);
static void App_Communication_MasterWebsocketReceiveCallback(char *datas, int len);
esp_websocket_client_handle_t masterAudioClient, visitorAudioClient, videoClient;

// 发送访客声音的任务是否再运行中
static bool vis2buffer_is_running = false, buffer2ws_is_running = false, video_is_running = false;

// 是否开启master、visitor通道
static bool master_is_running = false, visitor_is_running = false;
// mqtt任务相关宏定义
#define MQTT_TASK_NAME "mqttTask"
#define MQTT_TASK_STACKDEPTH 4096
#define MQTT_TASK_PRIORITY 6
TaskHandle_t mqttHandle;

#define VIS_TO_BUF_TASK_NAME "vis2buf"
#define VIS_TO_BUF_TASK_STACKDEPTH 4096
#define VIS_TO_BUF_TASK_PRIORITY 6
TaskHandle_t vis2BufferHandle;

#define BUF_TO_WS_TASK_NAME "buf2ws"
#define BUF_TO_WS_TASK_STACKDEPTH 4096
#define BUF_TO_WS_TASK_PRIORITY 6
TaskHandle_t buffer2wsHandle;

#define IMAGE_TASK_NAME "image"
#define IMAGE_TASK_STACKDEPTH 4096
#define IMAGE_TASK_PRIORITY 6
TaskHandle_t imageHandle;

// 环形缓冲区句柄
RingbufHandle_t bufferHandle;
// 任务执行逻辑函数
void App_Communication_MQTTTaskFunc(void *args);
void App_Communication_Visitor2BufferTaskFunc(void *args);
void App_Communication_Buffer2WSTaskFunc(void *args);
void App_Communication_SendImage(void *args);

void App_Communication_Init(void)
{

    // 创建一个公共的事件标志组
    events = xEventGroupCreate();

    // 初始化WIFI
    Driver_WIFI_Init();
    // 设置回调函数
    Driver_WIFI_RegisterCallback(App_Commucation_WIFIConnectedCallback);

    // 等待WIFI连接成功
    xEventGroupWaitBits(events, WIFI_CONNECT_SUCCESS, pdTRUE, pdTRUE, portMAX_DELAY);

    MY_LOGE("wifi 连接成功...");
    // 初始化MQTT
    Driver_MQTT_Init();
    // 注册MQTT回调
    Driver_MQTT_RegisterCallback(App_Communication_MQTTConncectedCallback, App_Communication_MQTTReceiveDataCallback);

    // 创建一个MQTT任务用于接受通知
    xTaskCreate(App_Communication_MQTTTaskFunc, MQTT_TASK_NAME, MQTT_TASK_STACKDEPTH, NULL, MQTT_TASK_PRIORITY, &mqttHandle);
    // 创建websocket
    Driver_Websocket_Create(MASTER_AUDIO_WEBSOCKET_URL, &masterAudioClient);
    Driver_Websocket_Create(VISITOR_AUDIO_WEBSOCKET_URL, &visitorAudioClient);
    Driver_Websocket_Create(VIDEO_WEBSOCKET_URL, &videoClient);

    //lcd初始化
    Inf_Lcd_Init();
    //Inf_Lcd_Refernsh(0xF800);

    Inf_WS2812_Init();
    //默认关灯
    Inf_WS2812_Close();
    //初始化OV2640
    Inf_OV2640_Init();
    // 绑定websocket回调
    Driver_Websocket_RegisterEvent(&masterAudioClient);
    // 注册主人websocket收到数据的回调
    Driver_Websocket_RegisterCallback(App_Communication_MasterWebsocketReceiveCallback);

    // 创建环形缓冲区
    bufferHandle = xRingbufferCreate(16000, RINGBUF_TYPE_NOSPLIT);
    // 创建任务: 将访客声音->环形缓冲区
    xTaskCreate(App_Communication_Visitor2BufferTaskFunc, VIS_TO_BUF_TASK_NAME, VIS_TO_BUF_TASK_STACKDEPTH, NULL, VIS_TO_BUF_TASK_PRIORITY, &vis2BufferHandle);
    // 创建任务: 缓冲区数据取出->webscoekt发送
    xTaskCreate(App_Communication_Buffer2WSTaskFunc, BUF_TO_WS_TASK_NAME, BUF_TO_WS_TASK_STACKDEPTH, NULL, BUF_TO_WS_TASK_PRIORITY, &buffer2wsHandle);
    // 创建任务: 发送摄像头的图片到服务器
    xTaskCreate(App_Communication_SendImage, IMAGE_TASK_NAME, IMAGE_TASK_STACKDEPTH, NULL, IMAGE_TASK_PRIORITY, &imageHandle);

    // 默认应该是挂起
    vTaskSuspend(vis2BufferHandle);
    vTaskSuspend(buffer2wsHandle);
    vTaskSuspend(imageHandle);
}
/**
 * @brief wifi连接成功回调
 *
 */
static void App_Commucation_WIFIConnectedCallback(void)
{

    // 设置标记位
    xEventGroupSetBits(events, WIFI_CONNECT_SUCCESS);
}

/**
 * @brief MQTT连接成功回调
 *
 */
static void App_Communication_MQTTConncectedCallback(void)
{

    // 订阅topic
    Driver_MQTT_Subscribe(TOPIC_NAME);
}

/**
 * @brief mqtt处理数据回调
 *
 * @param data
 * @param len
 */
static void App_Communication_MQTTReceiveDataCallback(char *data, int len)
{

    MY_LOGE("%.*s", len, data);

    // 解析收到的通知数据
    //{"cmd":"on","type":"audio","dir":"client2esp"}
    //{"cmd":"off","type":"audio","dir":"client2esp"}
    //{"cmd":"on","type":"audio","dir":"esp2client"}
    //{"cmd":"off","type":"audio","dir":"esp2client"}
    //{"cmd":"on","type":"video","dir":"esp2client"}
    //{"cmd":"off","type":"video","dir":"esp2client"}
    cJSON *root = cJSON_ParseWithLength(data, len);

    if (root == NULL)
    {
        return;
    }

    cJSON *cmd = cJSON_GetObjectItemCaseSensitive(root, "cmd");
    cJSON *type = cJSON_GetObjectItemCaseSensitive(root, "type");
    cJSON *dir = cJSON_GetObjectItemCaseSensitive(root, "dir");

    if (cmd == NULL || type == NULL || dir == NULL)
    {
        cJSON_Delete(root);
        return;
    }

    if (strcmp(type->valuestring, "audio") == 0)
    {
        // audio
        if (strcmp(dir->valuestring, "client2esp") == 0)
        {
            // client->esp

            if (strcmp(cmd->valuestring, "on") == 0)
            {

                xTaskNotify(mqttHandle, MASTER_AUDIO_OPEN, eSetValueWithOverwrite);
            }
            else
            {
                xTaskNotify(mqttHandle, MASTER_AUDIO_CLOSE, eSetValueWithOverwrite);
            }
        }
        else
        {
            // esp -> client
            if (strcmp(cmd->valuestring, "on") == 0)
            {

                xTaskNotify(mqttHandle, VISITOR_AUDIO_OPEN, eSetValueWithOverwrite);
            }
            else
            {
                xTaskNotify(mqttHandle, VISITOR_AUDIO_CLOSE, eSetValueWithOverwrite);
            }
        }
    }
    else
    {
        // video
        if (strcmp(cmd->valuestring, "on") == 0)
        {

            xTaskNotify(mqttHandle, VIDEO_OPEN, eSetValueWithOverwrite);
        }
        else
        {
            xTaskNotify(mqttHandle, VIDEO_CLOSE, eSetValueWithOverwrite);
        }
    }
}
/**
 * @brief 启动主人的websocket
 *
 */
static void App_Communication_StartMasterWebsocket(void)
{

    // 开启es8311
    Inf_ES8311_Open();

    if (!Driver_Websocket_IsConnected(&masterAudioClient))
    {

        Driver_Websocket_Start(&masterAudioClient);
    }
}
/**
 * @brief 停止主人websocket
 *
 */
static void App_Communication_StopMasterWebsocket(void)
{

    if (Driver_Websocket_IsConnected(&masterAudioClient))
    {
        Driver_Websocoket_Stop(&masterAudioClient);
    }

    // Inf_ES8311_Close();
}
/**
 * @brief 收到主人声音
 *
 * @param datas
 * @param len
 */
static void App_Communication_MasterWebsocketReceiveCallback(char *datas, int len)
{

    // 播放主人声音
    Inf_ES8311_Write((uint8_t *)datas, len);
}
/**
 * @brief 启动访客websocket
 *
 */
static void App_Communication_VisitorStart(void)
{

    // 启动es8311
    Inf_ES8311_Open();

    if (!Driver_Websocket_IsConnected(&visitorAudioClient))
    {
        Driver_Websocket_Start(&visitorAudioClient);
    }

    // 唤醒访客声音存储到环形缓冲区任务
    if (!vis2buffer_is_running)
    {
        vis2buffer_is_running = true;
        vTaskResume(vis2BufferHandle);
    }
    // 唤醒从环形缓冲区到ws发送任务
    if (!buffer2ws_is_running)
    {
        buffer2ws_is_running = true;
        vTaskResume(buffer2wsHandle);
    }
}
/**
 * @brief 停止访客声音操作
 *
 */
static void App_Communication_VisitorStop(void)
{

    if (vis2buffer_is_running)
    {
        vis2buffer_is_running = false;
    }

    if (buffer2ws_is_running)
    {
        buffer2ws_is_running = false;
    }
}

/**
 * @brief 开始播放视频
 * 
 */
static void App_Communication_VideoStart(void){

    //启动websocket
    if( !Driver_Websocket_IsConnected(&videoClient) ){
        Driver_Websocket_Start(&videoClient);
    }


    if( !video_is_running ){
        video_is_running = true;
        vTaskResume(imageHandle);
    }
}

/**
 * @brief 停止播放视频
 * 
 */
static void App_Communication_VideoStop(void){

    if( video_is_running ){
        video_is_running = false;
    }
}

void App_Communication_MQTTTaskFunc(void *args)
{

    MY_LOGE("MQTT任务开始启动....");

    uint32_t value = 0;
    while (1)
    {

        // 等通知
        xTaskNotifyWait(0xffffffff, 0xffffffff, &value, portMAX_DELAY);

        switch (value)
        {
        case MASTER_AUDIO_OPEN:
            master_is_running = true;
            // 启动主人的websocket
            App_Communication_StartMasterWebsocket();

            break;
        case MASTER_AUDIO_CLOSE:
            master_is_running = false;
            //只有master和visitor都关闭的时候 才能关闭es8311
            if (!master_is_running && !visitor_is_running)
            {
                Inf_ES8311_Close();
            }
            App_Communication_StopMasterWebsocket();
            break;
        case VISITOR_AUDIO_OPEN:
            visitor_is_running = true;
            App_Communication_VisitorStart();
            break;
        case VISITOR_AUDIO_CLOSE:
            //只有master和visitor都关闭的时候 才能关闭es8311
            visitor_is_running = false;
            if (!master_is_running && !visitor_is_running)
            {
                Inf_ES8311_Close();
            }
            App_Communication_VisitorStop();
            break;
        case VIDEO_OPEN:
            Inf_WS2812_Open();
            App_Communication_VideoStart();
            break;
        case VIDEO_CLOSE:
            Inf_WS2812_Close();
            App_Communication_VideoStop();
            break;
        }
    }
}

/**
 * @brief ES8311->环形缓冲区
 *
 * @param args
 */
void App_Communication_Visitor2BufferTaskFunc(void *args)
{
    vTaskDelay(5);
    MY_LOGE("将访客声音存储到环形缓冲区任务启动..");

    uint8_t datas[256] = {0};
    while (1)
    {

        // 取出es8311数据
        Inf_ES8311_Read(datas, 256);

        // 存储到环形缓冲区
        xRingbufferSend(bufferHandle, datas, 256, 0);

        if (!vis2buffer_is_running)
        {
            vTaskSuspend(vis2BufferHandle);
        }
        vTaskDelay(3);
    }
}

/**
 * @brief 环形缓冲->websocket
 *
 * @param args
 */
void App_Communication_Buffer2WSTaskFunc(void *args)
{
    vTaskDelay(10);
    MY_LOGE("将环形缓冲区数据通过websocket发送");

    size_t size = 0;
    void *ptr = NULL;
    while (1)
    {

        // 取出环形缓冲区数据
        ptr = xRingbufferReceive(bufferHandle, &size, portMAX_DELAY);
        // 通过websocket发送
        if (ptr && size > 0)
        {
            // websocket发送
            Driver_Websocket_SendBinarry(&visitorAudioClient, (char *)ptr, size);

            // 回收内存
            vRingbufferReturnItem(bufferHandle, ptr);


        }
        else
        {

            if (!buffer2ws_is_running)
            {
                MY_LOGE("停止websocket");
                // 停止websocket
                Driver_Websocoket_Stop(&visitorAudioClient);
                // 挂起任务
                vTaskSuspend(buffer2wsHandle);
            }
        }

        ptr = NULL;
        size = 0;

        vTaskDelay(3);
    }
}
/**
 * @brief 发送图片任务的执行函数
 * 
 * @param args 
 */
void App_Communication_SendImage(void *args){
    vTaskDelay(15);
    MY_LOGE("发送图片任务启动...");

    uint8_t* pic = NULL;
    size_t size = 0;
    while(1){

        //获取摄像头的图片
        Inf_OV2640_GetPicture(&pic,&size);

        //lcd显示图片
        Inf_Lcd_ShowImage(pic,size);
        //发送到服务器
        if( size > 0 ){

            //MY_LOGE("1......");
            if( Driver_Websocket_IsConnected( &videoClient ) ){

                Driver_Websocket_SendBinarry(&videoClient,(char*)pic, (int)size);
            }

            //回收图片内存空间
            Inf_OV2640_free();
        }else{

            if( !video_is_running ){
                //关闭websocket
                Driver_Websocoket_Stop(&videoClient);
                //挂起任务
                vTaskSuspend(NULL);
            }
        }

        vTaskDelay(10);
    }
}
