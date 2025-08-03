#include <esp_log.h>
#include <tcp_transport.h>
#include "wifi_board.h"
#include "settings.h"
#include "ssid_manager.h"
#include "wifi_configuration_ap.h"
#include "wifi_station.h"


#define TAG "WifiBoard"

WifiBoard::WifiBoard()
{
    Settings settings("wifi", true);
    wifi_config_mode_ = settings.GetInt("force_ap") == 1;
    if (wifi_config_mode_) {
        ESP_LOGI(TAG, "force_ap is set to 1, reset to 0");
        settings.SetInt("force_ap", 0);
    }
}

WifiBoard::~WifiBoard()
{
}

WebSocket *WifiBoard::GetWebSocket()
{
    // std::string url = "ws://192.168.31.71:8000/";
    return new WebSocket(new TcpTransport());
}







void WifiBoard::StartNetwork()
{
    if (wifi_config_mode_) {
        EnterWifiConfigMode();
        return;
    }

    auto& ssid_manager = SsidManager::GetInstance();
    auto ssid_list = ssid_manager.GetSsidList();
    if (ssid_list.empty()) {
        wifi_config_mode_ = true;
        EnterWifiConfigMode();
        return;
    }

    auto& wifi_station = WifiStation::GetInstance();
    wifi_station.Start();

    if (!wifi_station.WaitForConnected(60 * 1000)) {
        wifi_station.Stop();
        wifi_config_mode_ = true;
        EnterWifiConfigMode();
        return;
    }
}

void WifiBoard::StopNetwork()
{
    WifiStation::GetInstance().Stop();
}

void WifiBoard::EnterWifiConfigMode()
{
    auto& wifi_config_ap = WifiConfigurationAp::GetInstance();
    wifi_config_ap.Start();

    while (true) {
        int free_sram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        int min_free_sram = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
        ESP_LOGI(TAG, "Free internal: %u minimal internal: %u", free_sram, min_free_sram);
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
