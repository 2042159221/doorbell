#include "Driver_Websocket.h"

static char* TAG = "webscoket";

static WebsocketReceiveHandle recieveCallback;

static void websocket_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_websocket_event_data_t *data = (esp_websocket_event_data_t *)event_data;
    switch (event_id) {
    case WEBSOCKET_EVENT_BEGIN:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_BEGIN");
        break;
    case WEBSOCKET_EVENT_CONNECTED:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_CONNECTED");
        break;
    case WEBSOCKET_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_DISCONNECTED");
        break;
    case WEBSOCKET_EVENT_DATA:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_DATA");
        ESP_LOGI(TAG, "Received opcode=%d", data->op_code);
        if (data->op_code == 0x2) { // Opcode 0x2 indicates binary data
            //ESP_LOG_BUFFER_HEX("Received binary data", data->data_ptr, data->data_len);

            //数据处理回调
            if(recieveCallback){

                recieveCallback(data->data_ptr,data->data_len);
            }
        } 

    
        break;
    case WEBSOCKET_EVENT_ERROR:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_ERROR");
        
        break;
    case WEBSOCKET_EVENT_FINISH:
        ESP_LOGI(TAG, "WEBSOCKET_EVENT_FINISH");
        break;
    }
}

void Driver_Websocket_Create( char* url,esp_websocket_client_handle_t* client ){

    //websocket配置
    esp_websocket_client_config_t websocket_cfg = {};
    //websocket连接的url
    websocket_cfg.uri = url;
    //证书绑定
    websocket_cfg.crt_bundle_attach = esp_crt_bundle_attach;
    //开启自动重连
    websocket_cfg.disable_auto_reconnect = false;
    //指定ws形式的url
    websocket_cfg.transport = WEBSOCKET_TRANSPORT_OVER_TCP;
    //自动重连超时时间
    websocket_cfg.reconnect_timeout_ms = 5000;
    //网络超时时间
    websocket_cfg.network_timeout_ms = 5000;

    //初始化客户端
    *client = esp_websocket_client_init(&websocket_cfg);

}

void Driver_Websocket_RegisterEvent(esp_websocket_client_handle_t* client){
    if(client){

        //绑定事件回调
        esp_websocket_register_events(*client, WEBSOCKET_EVENT_ANY, websocket_event_handler, (void *)*client);
    }
}
/**
 * @brief 启动客户端
 * 
 * @param client 
 */
void Driver_Websocket_Start(esp_websocket_client_handle_t* client){

    if(client){

        esp_websocket_client_start(*client);
    }
}
/**
 * @brief 停止websocket
 * 
 * @param client 
 */
void Driver_Websocoket_Stop(esp_websocket_client_handle_t* client){
    if(client){

        esp_websocket_client_stop(*client);
    }
}
/**
 * @brief 是否连接服务器
 * 
 * @param client 
 * @return true 
 * @return false 
 */
bool Driver_Websocket_IsConnected(esp_websocket_client_handle_t* client){

    if(client){

        return esp_websocket_client_is_connected(*client);
    }

    return false;
}
/**
 * @brief 发送二进制数据
 * 
 * @param client 
 * @param data 
 * @param len 
 */
void Driver_Websocket_SendBinarry(esp_websocket_client_handle_t* client,char* data, int len){

    if(client && data && len && Driver_Websocket_IsConnected(client)){

        esp_websocket_client_send_bin(*client,data,len,200);
    }
}
/**
 * @brief 注册回调函数
 * 
 * @param cb 
 */
void Driver_Websocket_RegisterCallback(WebsocketReceiveHandle cb ){
    recieveCallback = cb;
}
