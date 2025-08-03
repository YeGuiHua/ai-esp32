#include "wifi_configuration_ap.h"
#include <stdlib.h>
#include <cJSON.h>
#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>
#include <nvs.h>
#include <nvs_flash.h>
#include <esp_netif.h>
#include <lwip/ip_addr.h>
#include <esp_mac.h>
#include <esp_log.h>
#include <esp_err.h>
#include "ssid_manager.h"
#include "wifi_station.h"
#include "settings.h"

#define TAG "WifiConfigurationAp"
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1


static const char* index_html = "<!DOCTYPE html><html><head><title>WIFI Configuration</title><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0'><style>#ap_list {margin-top: 20px;border-top: 1px solid #ccc;padding-top: 10px;}#ap_list a {display: block;margin-top: 5px;color: #007bff;text-decoration: none;}#ap_list a:hover {text-decoration: underline;}body {font-family: Arial, sans-serif;background-color: #f2f2f2;}h1 {text-align: center;margin-top: 50px;color: #333;}form {background-color: #fff;padding: 20px;border-radius: 5px;box-shadow: 0 0 10px rgba(0,0,0,0.3);max-width: 600px;margin: 0 auto;text-align: center;}input[type='text'], input[type='password'] {width: 100%;padding: 12px 20px;margin: 8px 0;display: inline-block;border: 1px solid #ccc;box-sizing: border-box;border-radius: 4px;font-size: 16px;}</style></head><body><h1>WIFI Configuration</h1><form action='/submit' method='post' onsubmit=submitForm(event)><label for='ssid'>SSID:</label><input type='text' id='ssid' name='ssid' required><br><br><label for='password'>Password:</label><input type='password' id='password' name='password' required><br><br><input type='submit' value='连接' id='button' data-lang-value='connect'><p id='error' style='color: red; text-align: center;' ></p><p id='ap_list'></p></form></body><script>const button = document.getElementById('button');const ssid = document.getElementById('ssid');const error = document.getElementById('error');async function submitForm(event) {event.preventDefault();button.disabled = true;error.textContent = '';const ssidValue = ssid.value;const passwordValue = document.getElementById('password').value;const payload = {ssid: ssidValue,password: passwordValue};try {const response = await fetch('/submit', {method: 'POST',headers: {'Content-Type': 'application/json'},body: JSON.stringify(payload)});const data = await response.json();if (!data.success) {throw new Error(data.error || '连接失败');}button.disabled = false;window.location.href = '/done.html';} catch (err) {error.textContent = err.message;button.disabled = false;}}function LoadAPList() {if (button.disabled) {return;}fetch('/scan').then(response => response.json()).then(data => {const apList = document.getElementById('ap_list');apList.innerHTML = '<p>从列表中选择一个网络:</p>';data.forEach(ap => {const link = document.createElement('a');link.href = '#';link.textContent = ap.ssid;if (ap.authmode === 0) {link.textContent += ' 🌐';}else {link.textContent += ' 🔒';}link.addEventListener('click', event => {ssid.value = ap.ssid;});apList.appendChild(link);});setTimeout(LoadAPList, 5000);}).catch(error => {console.error(error);});}document.addEventListener('DOMContentLoaded', () => {LoadAPList();});</script></html>";


static const char* done_html_str = "<html> <head> <title>WiFi Configuration</title> <meta charset='utf-8'> <meta name='viewport' content='width=device-width, initial-scale=1, user-scalable=no'> <style> body { margin: 0; padding: 0; overflow: hidden; } .container { display: flex; flex-direction: column; align-items: center; justify-content: center; height: 100vh; font-family: Arial, sans-serif; /* Prevent content from overflowing */ max-height: 100vh; box-sizing: border-box; padding: 20px; } .checkmark { width: 150px; height: 150px; margin-bottom: 30px; } .message { text-align: center; font-size: 20px; margin-bottom: 20px; } </style> </head> <body> <div class='container'> <svg class='checkmark' viewBox='0 0 52 52'> <circle class='checkmark__circle' cx='26' cy='26' r='25' fill='none' stroke='#4CAF50' stroke-width='2'/> <path class='checkmark__check' fill='none' stroke='#4CAF50' stroke-width='2' d='M14.1 27.2l7.1 7.2 16.7-16.8'/> </svg> <div class='message'> <p>设备将在 <span id='countdown'>3</span> 秒后重启</p> <p>Device will restart in <span id='countdown-en'>3</span> seconds</p> </div> </div> <script> window.addEventListener('load', function() { let count = 3; const countdownElement = document.getElementById('countdown'); const countdownEnElement = document.getElementById('countdown-en'); const timer = setInterval(function() { count--; countdownElement.textContent = count; countdownEnElement.textContent = count; if (count <= 0) { clearInterval(timer); fetch('/reboot', { method: 'POST' }) .then(response => { if (response.ok) { console.log('重启指令已发送'); window.close(); } else { console.error('发送重启指令失败'); } }) .catch(error => { console.error('Error:', error); }); } }, 1000); }); </script> </body> </html>";


WifiConfigurationAp::WifiConfigurationAp() {
    _event_group = xEventGroupCreate();
}

WifiConfigurationAp::~WifiConfigurationAp() {
    if (_scan_timer) {
        esp_timer_stop(_scan_timer);
        esp_timer_delete(_scan_timer);
    }
    if (_event_group) {
        vEventGroupDelete(_event_group);
    }
    if (_instance_any_id) {
        esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, _instance_any_id);
    }
    if (_instance_got_ip) {
        esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, _instance_got_ip);
    }
}

void WifiConfigurationAp::Start()
{
    // 在初始化Wi-Fi前注册事件
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, 
        ESP_EVENT_ANY_ID, 
        &WifiConfigurationAp::WifiEventHandler, 
        this,
        &_instance_any_id
    ));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &WifiConfigurationAp::IpEventHandler,
        this,
        &_instance_got_ip
    ));
    StartAccessPoint();
    StartWebserver();

    esp_wifi_scan_start(nullptr, false);
    esp_timer_create_args_t timer_args = {
        .callback = [](void* arg) {
            auto* self = static_cast<WifiConfigurationAp*>(arg);
            if (!self->_isConnecting) {
                esp_wifi_scan_start(nullptr, false);
            }
        },
        .arg = this,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "wifi_scan_timer",
        .skip_unhandled_events = true
    };
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &_scan_timer));
}

void WifiConfigurationAp::StartAccessPoint()
{
    // 初始化网络接口
    ESP_ERROR_CHECK(esp_netif_init());

    // 创建默认的 WiFi 接入点模式网络接口
    _ap_netif = esp_netif_create_default_wifi_ap();

    // Set the router IP address to 192.168.4.1
    esp_netif_ip_info_t ip_info;
    IP4_ADDR(&ip_info.ip, 192, 168, 4, 1);
    IP4_ADDR(&ip_info.gw, 192, 168, 4, 1);
    IP4_ADDR(&ip_info.netmask, 255, 255, 255, 0);
    esp_netif_dhcps_stop(_ap_netif);
    esp_netif_set_ip_info(_ap_netif, &ip_info);
    esp_netif_dhcps_start(_ap_netif);

    // 初始化 WiFi 配置
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK( esp_wifi_init(&cfg) );

    // 配置 AP 信息
    wifi_config_t wifi_config = {};
    strcpy((char*)(wifi_config.ap.ssid), CONFIG_ESP_AP_SSID);
    wifi_config.ap.ssid_len = strlen(CONFIG_ESP_AP_SSID);
    wifi_config.ap.max_connection = 4;
    wifi_config.ap.authmode = WIFI_AUTH_OPEN;

    ESP_ERROR_CHECK( esp_wifi_set_mode(WIFI_MODE_APSTA) );
    ESP_ERROR_CHECK( esp_wifi_set_config(WIFI_IF_AP, &wifi_config) );
    ESP_ERROR_CHECK( esp_wifi_set_ps(WIFI_PS_NONE) );
    ESP_ERROR_CHECK( esp_wifi_start() );
}

void WifiConfigurationAp::StartWebserver()
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.lru_purge_enable = true;
    config.enable_so_linger = true;
    config.linger_timeout = 1000;

    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_uri_t favicon = {
            .uri = "/favicon.ico",
            .method = HTTP_GET,
            .handler = [](httpd_req_t *req) -> esp_err_t {
                httpd_resp_set_type(req, "image/x-icon");
                httpd_resp_send(req, NULL, 0);
                return ESP_OK;
            },
            .user_ctx = this
        };
        httpd_uri_t root = {
            .uri = "/", 
            .method = HTTP_GET, 
            .handler = [](httpd_req_t *req) -> esp_err_t {
                const char* html = index_html;
                httpd_resp_send(req, html, strlen(html));
                return ESP_OK;
            }, 
            .user_ctx = this
        };
        httpd_uri_t reboot = {
            .uri = "/reboot",
            .method = HTTP_POST,
            .handler = [](httpd_req_t *req) -> esp_err_t {
                auto* this_ = static_cast<WifiConfigurationAp*>(req->user_ctx);
            
                // 设置响应头，防止浏览器缓存
                httpd_resp_set_type(req, "application/json");
                httpd_resp_set_hdr(req, "Cache-Control", "no-store");
                httpd_resp_set_hdr(req, "Connection", "close");
                // 发送响应
                httpd_resp_send(req, "{\"success\":true}", HTTPD_RESP_USE_STRLEN);

                // 重启设备
                ESP_LOGI(TAG, "Rebooting...");
                xTaskCreate([](void* arg) {
                    vTaskDelay(pdMS_TO_TICKS(200));
                    auto* self = static_cast<WifiConfigurationAp*>(arg);
                    if (self->server) {
                        httpd_stop(self->server);
                    }
                    vTaskDelay(pdMS_TO_TICKS(100));
                    esp_restart();
                }, "reboot_task", 4096, this_, 5, NULL);

                return ESP_OK;
            },
            .user_ctx = this
        };
        httpd_uri_t form_submit = {
            .uri = "/submit", 
            .method = HTTP_POST, 
            .handler = [](httpd_req_t *req) -> esp_err_t {
                size_t buf_len = req->content_len;
                // 添加请求长度验证
                if (buf_len > MAX_RECV_BUF_SIZE) {
                    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, " Payload too large");
                    return ESP_FAIL;
                }

                char* buffer = (char*)malloc(buf_len + 1);
                if (!buffer) {
                    httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to allocate memory");
                    return ESP_FAIL;
                }  

                int len = httpd_req_recv(req, buffer, buf_len);
                if (len < 0) {
                    free(buffer);
                    if (len == HTTPD_SOCK_ERR_TIMEOUT) {
                        httpd_resp_send_408(req);
                    } else {
                        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Failed to receive request");
                    }
                    return ESP_FAIL;
                }
                buffer[len] = '\0';

                cJSON *json = cJSON_Parse(buffer);
                free(buffer);
                if (!json) {
                    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
                    return ESP_FAIL;
                }

                cJSON* ssid_item = cJSON_GetObjectItemCaseSensitive(json, "ssid");
                cJSON* password_item = cJSON_GetObjectItemCaseSensitive(json, "password");

                if (!cJSON_IsString(ssid_item) || (ssid_item->valuestring == NULL)) {
                    cJSON_Delete(json);
                    httpd_resp_sendstr(req, "{\"success\":false,\"error\":\"无效的 SSID\"}");
                    return ESP_FAIL;
                }

                std::string ssid_str = ssid_item->valuestring;
                std::string password_str = "";
                if (cJSON_IsString(password_item) && (password_item->valuestring != NULL)) {
                    password_str = password_item->valuestring;
                }

                auto* _this = static_cast<WifiConfigurationAp*>(req->user_ctx);
                if (!_this->ConnectToWifi(ssid_str, password_str)) {
                    cJSON_Delete(json);
                    httpd_resp_sendstr(req, "{\"success\":false,\"error\":\"连接失败\"}");
                    return ESP_FAIL;
                }

                _this->Save(ssid_str, password_str);
                cJSON_Delete(json);

                // 发送成功响应
                httpd_resp_set_type(req, "application/json");
                httpd_resp_set_hdr(req, "Connection", "close");
                httpd_resp_sendstr(req, "{\"success\":true}");
                
                return ESP_OK;
            },
            .user_ctx = this
        };
        httpd_uri_t done_html = {
            .uri = "/done.html",
            .method = HTTP_GET,
            .handler = [](httpd_req_t *req) -> esp_err_t {
                httpd_resp_set_hdr(req, "Connection", "close");
                httpd_resp_send(req, done_html_str, strlen(done_html_str));
                return ESP_OK;
            },
            .user_ctx = this
        };
        httpd_uri_t scan_wifi = {
            .uri = "/scan",
            .method = HTTP_GET,
            .handler = [](httpd_req_t *req) -> esp_err_t {
                auto* this_ = static_cast<WifiConfigurationAp*>(req->user_ctx);
                std::lock_guard<std::mutex> lock(this_->mutex_);

                httpd_resp_set_type(req, "application/json");
                httpd_resp_set_hdr(req, "Connection", "close");
                httpd_resp_sendstr_chunk(req, "[");
                for (auto& ap : this_->_ap_records) {
                    ESP_LOGI(TAG, "SSID: %s, RSSI: %d, Authmode: %d", (char*)ap.ssid, ap.rssi, ap.authmode);
                    char buf[128];
                    snprintf(buf, sizeof(buf), "{\"ssid\":\"%s\",\"rssi\":%d,\"authmode\":%d}", (char*)ap.ssid, ap.rssi, ap.authmode);
                    httpd_resp_sendstr_chunk(req, buf);
                    if (&ap != &this_->_ap_records.back()) {
                        httpd_resp_sendstr_chunk(req, ",");
                    }
                }
                httpd_resp_sendstr_chunk(req, "]");
                httpd_resp_sendstr_chunk(req, NULL);
                return ESP_OK;
            },
            .user_ctx = this
        };
        
        // 注册 URI 处理器
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &favicon));
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &root));
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &reboot));
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &form_submit));
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &done_html));
        ESP_ERROR_CHECK(httpd_register_uri_handler(server, &scan_wifi));
        ESP_LOGI(TAG, "Web server started");
    } else {
        ESP_LOGE("WEB", "Error starting server");
    }
}

bool WifiConfigurationAp::ConnectToWifi(const std::string& ssid, const std::string& password)
{
    if (ssid.empty()) {
        ESP_LOGE(TAG, "SSID cannot be empty");
        return false;
    }

    if (ssid.length() > 32) {
        ESP_LOGE(TAG, "SSID is too long");
        return false;
    }

    _isConnecting = true;
    xEventGroupClearBits(_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT);

    wifi_config_t wifi_config = {};
    bzero(&wifi_config, sizeof(wifi_config));
    strncpy((char*)wifi_config.sta.ssid, ssid.c_str(), ssid.length());
    strncpy((char*)wifi_config.sta.password, password.c_str(), password.length());
    wifi_config.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    wifi_config.sta.failure_retry_cnt = 1;

    ESP_ERROR_CHECK( esp_wifi_set_config(WIFI_IF_STA, &wifi_config) );

    auto ret = esp_wifi_connect();
    if (ret != ESP_OK) {
        _isConnecting = false; 
        ESP_LOGE(TAG, "Failed to connect to %s, ret=%d", ssid.c_str(), ret);
        return false;
    }
    ESP_LOGI(TAG, "Connecting to WifiConfigurationAp %s", ssid.c_str());

    // 等待连接结果
    EventBits_t bits = xEventGroupWaitBits(_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT, pdTRUE, pdFALSE, pdMS_TO_TICKS(10000));
    _isConnecting = false;
    
    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "Connected to WifiConfigurationAp %s", ssid.c_str());
        return true;
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGE(TAG, "Failed to connect to WifiConfigurationAp %s", ssid.c_str());
        return false;
    } else {
        ESP_LOGE(TAG, "Timeout connecting to WifiConfigurationAp %s", ssid.c_str());
        return false;
    }
}

void WifiConfigurationAp::Save(const std::string& ssid, const std::string& password)
{
    ESP_LOGI(TAG, "[Saving SSID: %s, Password: %s]", ssid.c_str(), password.c_str());
    SsidManager::GetInstance().AddSsid(ssid, password);
}

void WifiConfigurationAp::WifiEventHandler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) 
{
    WifiConfigurationAp* self = static_cast<WifiConfigurationAp*>(arg);
    if (event_id == WIFI_EVENT_AP_STACONNECTED) {
        wifi_event_ap_staconnected_t* event = (wifi_event_ap_staconnected_t*)event_data;
        ESP_LOGI(TAG, "Station " MACSTR " joined, AID=%d", MAC2STR(event->mac), event->aid);
    } else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) {
        wifi_event_ap_stadisconnected_t* event = (wifi_event_ap_stadisconnected_t*)event_data;
        ESP_LOGI(TAG, "Station " MACSTR " left, AID=%d", MAC2STR(event->mac), event->aid);
    } else if (event_id == WIFI_EVENT_STA_CONNECTED) {  
        wifi_event_sta_connected_t* event = (wifi_event_sta_connected_t*)event_data;
        ESP_LOGI(TAG, "Connected to AP SSID:%s", event->ssid);
        xEventGroupSetBits(self->_event_group, WIFI_CONNECTED_BIT);
    } else if (event_id == WIFI_EVENT_STA_DISCONNECTED) {
        wifi_event_sta_disconnected_t* event = (wifi_event_sta_disconnected_t*)event_data;
        ESP_LOGI(TAG, "Disconnected from AP, SSID:%s", event->ssid);
        xEventGroupSetBits(self->_event_group, WIFI_FAIL_BIT);
    } else if (event_id == WIFI_EVENT_SCAN_DONE) {
        std::lock_guard<std::mutex> lock(self->mutex_);
        uint16_t ap_num = 0;
        esp_wifi_scan_get_ap_num(&ap_num);
        self->_ap_records.resize(ap_num);
        esp_wifi_scan_get_ap_records(&ap_num, self->_ap_records.data());
        // 扫描完成，等待10秒后再次扫描
        esp_timer_start_once(self->_scan_timer, 10 * 1000000);
    }
}

void WifiConfigurationAp::IpEventHandler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    WifiConfigurationAp* self = static_cast<WifiConfigurationAp*>(arg);
    if (event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*)event_data;
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        xEventGroupSetBits(self->_event_group, WIFI_CONNECTED_BIT);
    }
}

void WifiConfigurationAp::Stop()
{
    if (_scan_timer) {
        esp_timer_stop(_scan_timer);
        esp_timer_delete(_scan_timer);
        _scan_timer = nullptr;
    }

    // 停止 Web 服务
    if (server) {
        httpd_stop(server);
        server = nullptr;
    }

    // 注销事件处理器
    if (_instance_any_id) {
        esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, _instance_any_id);
        _instance_any_id = nullptr;
    }
    if (_instance_got_ip) {
        esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, _instance_got_ip);
        _instance_got_ip = nullptr;
    }

    // 停止WiFi并重置模式
    esp_wifi_stop();
    esp_wifi_deinit();
    esp_wifi_set_mode(WIFI_MODE_NULL);

    // 释放网络接口资源
    if (_ap_netif) {
        esp_netif_destroy(_ap_netif);
        _ap_netif = nullptr;
    }

    ESP_LOGI(TAG, "Wifi configuration AP stopped");
}
