#pragma once
#include <string>
#include <vector>
#include <functional>
#include <esp_afe_sr_iface.h>

class WakeWordHAL {
public:
    WakeWordHAL() ;
    virtual ~WakeWordHAL() = default;

    virtual void Start();
    virtual void Stop();

    virtual size_t GetFeedSize(int channel_num) = 0;
    virtual void Feed(const std::vector<int16_t>& pcm) = 0;

    inline void SetOnWakeWordDetected(std::function<void(const std::string& wake_word)> cb) {
        on_wake_word_detected_ = cb;
    }
    
protected:
    std::function<void(const std::string& wake_word)> on_wake_word_detected_ = nullptr;

    std::vector<std::string> wake_words_name_list_;
    esp_afe_sr_iface_t* afe_iface_handle_ = nullptr;
    esp_afe_sr_data_t* afe_sr_data_ = nullptr;
    EventGroupHandle_t evnent_group_handle_ = nullptr;
    uint32_t WAKE_WORD_RUNNING_BIT = (1 << 0);
};