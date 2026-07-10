#include "Driver_MQTT.h"

static char* MQTT_TAG = "mqtt";

static MQTTConnectCallback connectCallback;
static MQTTReceiveHandle receiveCallback;
static esp_mqtt_client_handle_t mqtt_client;

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    ESP_LOGD(MQTT_TAG, "Event dispatched from event loop base=%s, event_id=%" PRIi32, base, event_id);
    esp_mqtt_event_handle_t event = event_data;
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        //调用回调
        if(connectCallback){
            connectCallback();
        }
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(MQTT_TAG, "MQTT_EVENT_DISCONNECTED");
        break;

    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(MQTT_TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d, return code=0x%02x ", event->msg_id, (uint8_t)*event->data);

        break;
    case MQTT_EVENT_UNSUBSCRIBED:
        ESP_LOGI(MQTT_TAG, "MQTT_EVENT_UNSUBSCRIBED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_PUBLISHED:
        ESP_LOGI(MQTT_TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(MQTT_TAG, "MQTT_EVENT_DATA");
        // printf("TOPIC=%.*s\r\n", event->topic_len, event->topic);
        // printf("DATA=%.*s\r\n", event->data_len, event->data);
        //数据处理回调
        if(receiveCallback){
            receiveCallback(event->data,event->data_len);
        }
        break;
    case MQTT_EVENT_ERROR:
        ESP_LOGI(MQTT_TAG, "MQTT_EVENT_ERROR");
        
        break;
    default:
        ESP_LOGI(MQTT_TAG, "Other event id:%d", event->event_id);
        break;
    }
}

void Driver_MQTT_Init(void){

    const esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_URL,
        .network.reconnect_timeout_ms = 5000, //重连超时时间
        .network.disable_auto_reconnect = false, //不取消自动重连
    };
    //初始化MQTT客户端
    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);
    //注册事件回调
    esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL);
    //启动客户端
    esp_mqtt_client_start(mqtt_client);
}

/**
 * @brief 注册MQTT回调
 * 
 * @param ccb 
 * @param rcb 
 */
void Driver_MQTT_RegisterCallback( MQTTConnectCallback ccb, MQTTReceiveHandle rcb){

    connectCallback = ccb;
    receiveCallback = rcb;
}

/**
 * @brief 订阅topic
 * 
 * @param topicName 
 */
void Driver_MQTT_Subscribe(char* topicName ){

    esp_mqtt_client_subscribe(mqtt_client,topicName,0);
}