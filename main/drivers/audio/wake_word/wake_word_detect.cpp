#include "wake_word_detect.h"
#include <sstream>
#include <esp_log.h>
#include <esp_afe_sr_models.h>


#define TAG "WakeWordDetect"

WakeWordDetect::WakeWordDetect(AudioHAL *audio_hal)
{
    srmodel_list_t* models = esp_srmodel_init("model");

    for (int i = 0; i < models->num; i++) {
        if (esp_srmodel_filter(models, ESP_WN_PREFIX, NULL) != NULL) {
            auto words = esp_srmodel_get_wake_words(models, models->model_name[i]);
            std::stringstream ss_words(words);
            std::string wake_word_name;
            while (std::getline(ss_words, wake_word_name, ';')) {
                wake_words_name_list_.push_back(wake_word_name);
                ESP_LOGI(TAG, "唤醒词: %s", wake_word_name.c_str());
            }
        }
    }

    std::string input_format;
    input_format.push_back('M');
    if (audio_hal->is_input_ref()) {
        input_format.push_back('R');
    }

    afe_config_t* afe_config = afe_config_init(input_format.c_str(), models, AFE_TYPE_SR, AFE_MODE_HIGH_PERF);
    afe_config->aec_init = audio_hal->is_input_ref();
    afe_config->aec_mode = AEC_MODE_SR_HIGH_PERF;
    afe_config->afe_perferred_core = 1;
    afe_config->afe_perferred_priority = 1;
    afe_config->vad_init = true;
    afe_config->vad_mode = VAD_MODE_0;
    afe_config->vad_min_noise_ms = 100;
    afe_config->memory_alloc_mode = AFE_MEMORY_ALLOC_MORE_PSRAM;

    afe_iface_handle_ = esp_afe_handle_from_config(afe_config);
    afe_sr_data_ = afe_iface_handle_->create_from_config(afe_config);

    xTaskCreate([](void* arg) {
        WakeWordDetect* self = static_cast<WakeWordDetect*>(arg);
        self->wake_word_detect_task();
        vTaskDelete(NULL);
    }, "wake_word_detect_task", 4096, this, 3, nullptr);
}

WakeWordDetect::~WakeWordDetect()
{
    if (evnent_group_handle_ != nullptr) {
        vEventGroupDelete(evnent_group_handle_);
        evnent_group_handle_ = nullptr;
    }
}

size_t WakeWordDetect::GetFeedSize(int channel_num)
{
    if (afe_sr_data_ == nullptr) return 0;
    return afe_iface_handle_->get_fetch_chunksize(afe_sr_data_) * channel_num;
}

void WakeWordDetect::Feed(const std::vector<int16_t> &pcm)
{
    if (afe_sr_data_ == nullptr) return;
    afe_iface_handle_->feed(afe_sr_data_, pcm.data());

}

void WakeWordDetect::wake_word_detect_task()
{
    auto fetch_size = afe_iface_handle_->get_fetch_chunksize(afe_sr_data_);
    auto feed_size = afe_iface_handle_->get_feed_chunksize(afe_sr_data_);

    while(true) {
        xEventGroupWaitBits(evnent_group_handle_, WAKE_WORD_RUNNING_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
        auto res = afe_iface_handle_->fetch_with_delay(afe_sr_data_, portMAX_DELAY);
        if (res == nullptr || res->ret_value == ESP_FAIL) {
            continue;
        }

        if (res->wakeup_state == WAKENET_DETECTED) {
            if (on_wake_word_detected_) {
                on_wake_word_detected_(wake_words_name_list_[res->wake_word_index - 1]);
                Stop();
            }
        }
    }
}
