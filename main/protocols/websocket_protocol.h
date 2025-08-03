#pragma once 
#include "protocol_adapter.h"
#include <web_socket.h>
#include <cJSON.h>
#include <esp_event.h>

class WebsocketProtocol : public ProtocolAdapter
{
public:
    WebsocketProtocol();
    ~WebsocketProtocol();

    virtual bool OpenServerChannel() override;
    virtual void SendAudioData(const std::vector<uint8_t>& audio_data) override;
    
private:
    virtual bool SendText(const std::string& text) override;
    bool SendHelloMessage();
    void ParseTextRoute(const std::string_view& text);
    bool ParseHelloMessage(const char* type, const cJSON* json);

private:
    WebSocket *websocket_ = nullptr;
    EventGroupHandle_t event_group_ = nullptr;
};

