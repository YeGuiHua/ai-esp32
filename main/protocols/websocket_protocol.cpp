#include "websocket_protocol.h"
#include "board.h"
#include <string>
#include <cJSON.h>
#include <esp_log.h>
#include "app_config.h"
#include <cstring>


#define TAG "WebsocketProtocol"

#define HELLO_TEXT "hello"
#define RECV_SERVER_HELLO_EVENT_BIT (1 << 0)

WebsocketProtocol::WebsocketProtocol()
{
    websocket_ = Board::GetInstance().GetWebSocket();
    event_group_ = xEventGroupCreate();
}

WebsocketProtocol::~WebsocketProtocol()
{
    if (websocket_!= nullptr) vEventGroupDelete(event_group_);
}

bool WebsocketProtocol::OpenServerChannel()
{
    std::string url = CONFIG_WEBSOCKET_URL;

    websocket_->OnData([this](const char* data, size_t len, bool binary){
        std::string_view data_str(data, len);
        if (binary) {
            if (binary_data_callback_) {
                binary_data_callback_(std::vector<uint8_t>(data_str.begin(), data_str.end()));
            }
        } else {
            // ESP_LOGI(TAG, "Received data: %s", data_str.data());
            ParseTextRoute(data_str);
        }
    });

    if (!websocket_->Connect(url.c_str())) {
        return false;
    }

    uint32_t bits = 0;
    for (int i = 0; i < 3; i++) {
        SendHelloMessage();
        bits = xEventGroupWaitBits(event_group_, RECV_SERVER_HELLO_EVENT_BIT, true, false, pdMS_TO_TICKS(5000));
        if(bits & RECV_SERVER_HELLO_EVENT_BIT) {
            break;
        }
    }

    if (bits & RECV_SERVER_HELLO_EVENT_BIT) {
        if (server_set_params_callback_) server_set_params_callback_();
        return true;
    }
    ESP_LOGI(TAG, "服务器无回应");
    return false;
}

void WebsocketProtocol::SendAudioData(const std::vector<uint8_t> &audio_data)
{
    if (websocket_ == nullptr) {
        return;
    }
    websocket_->Send(audio_data.data(), audio_data.size(), true);
}

bool WebsocketProtocol::SendText(const std::string &text)
{
    if (websocket_ == nullptr) {
        return false;
    }
    return websocket_->Send(text.c_str());
}

bool WebsocketProtocol::SendHelloMessage()
{
    cJSON* root = cJSON_CreateObject();
    if (root == nullptr) {
        return false;
    }
    cJSON_AddStringToObject(root, "type", "hello");
    cJSON_AddStringToObject(root, "uuid", "1234567890");
    cJSON_AddNumberToObject(root, "version", VERSION);
    cJSON_AddStringToObject(root, "transport", "websocket");

    cJSON* audio_params = cJSON_CreateObject();
    if (audio_params == nullptr) {
        cJSON_Delete(root);
        return false;
    }
    cJSON_AddStringToObject(audio_params, "format", "opus");
    cJSON_AddNumberToObject(audio_params, "sample_rate", OPUS_SAMPLE_RATE);
    cJSON_AddNumberToObject(audio_params, "channels", 1);
    cJSON_AddNumberToObject(audio_params, "frame_duration", OPUS_FRAME_DURATION);

    cJSON_AddItemToObject(root, "audio_params", audio_params);

    char* json_str = cJSON_Print(root);
    if (json_str == nullptr) {
        cJSON_Delete(root);
        return false;
    }
    bool ret = SendText(json_str);
    cJSON_free(json_str);
    cJSON_Delete(root);

    return ret;
}

void WebsocketProtocol::ParseTextRoute(const std::string_view &text)
{
    cJSON* root = cJSON_Parse(text.data());
    if (root == nullptr) {
        return;
    }
    cJSON* type_obj = cJSON_GetObjectItem(root, "type");
    if (type_obj == nullptr) {
        ESP_LOGE(TAG, "没有消息类型");
        cJSON_Delete(root);
        return;
    }

    if (ParseHelloMessage(type_obj->valuestring, root)) {
        cJSON_Delete(root);
        return;
    }

}

bool WebsocketProtocol::ParseHelloMessage(const char *type, const cJSON *json)
{
    if (strcmp(type, HELLO_TEXT) != 0) {
        return false;
    }

    cJSON* session_id = cJSON_GetObjectItem(json, "session_id");
    if (session_id == nullptr) {
        return true;
    }

    session_id_ = session_id->valuestring;

    cJSON* audio_params = cJSON_GetObjectItem(json, "audio_params");
    if (audio_params == nullptr) {
        return true;
    }

    cJSON* sample_rate = cJSON_GetObjectItem(audio_params, "sample_rate");
    if (sample_rate == nullptr) {
        return true;
    }
    sample_rate_ = sample_rate->valueint;

    cJSON* channels = cJSON_GetObjectItem(audio_params, "channels");
    if (channels == nullptr) {
        return true;
    }
    channels_ = channels->valueint;

    cJSON* frame_duration = cJSON_GetObjectItem(audio_params, "frame_duration");
    if (frame_duration == nullptr) {
        return true;
    }
    frame_duration_ms_ = frame_duration->valueint;

    xEventGroupSetBits(event_group_, RECV_SERVER_HELLO_EVENT_BIT);
    return true;
}
