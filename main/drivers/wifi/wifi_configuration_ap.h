#pragma once
#include <string>
#include <esp_http_server.h>
#include <sdkconfig.h>
#include <esp_netif_types.h>
#include <mutex>
#include <vector>
#include <esp_timer.h>
#include <esp_wifi.h>

#define CONFIG_HTTPD_MAX_OPEN_SOCKETS 4
#define MAX_RECV_BUF_SIZE 1024

class WifiConfigurationAp {
public:
    static WifiConfigurationAp& GetInstance() {
        static WifiConfigurationAp instance;
        return instance;
    }
    void Start();
    void Stop();

    WifiConfigurationAp(const WifiConfigurationAp&) = delete;
    WifiConfigurationAp& operator=(const WifiConfigurationAp&) = delete;
private:
    WifiConfigurationAp();
    ~WifiConfigurationAp();

    void StartAccessPoint();
    void StartWebserver();
    bool ConnectToWifi(const std::string& ssid, const std::string& password);
    void Save(const std::string& ssid, const std::string& password);

    static void WifiEventHandler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);
    static void IpEventHandler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data);


private:
    bool _isConnecting = false;
    esp_netif_t *_ap_netif;
    EventGroupHandle_t _event_group;
    httpd_handle_t server = NULL;
    esp_event_handler_instance_t _instance_any_id;
    esp_event_handler_instance_t _instance_got_ip;
    std::mutex mutex_;
    std::vector<wifi_ap_record_t> _ap_records;

    esp_timer_handle_t _scan_timer;
};