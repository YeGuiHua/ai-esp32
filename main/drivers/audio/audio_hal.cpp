#include "audio_hal.h"

AudioHAL::AudioHAL()
{
}

AudioHAL::~AudioHAL()
{
}

void AudioHAL::Start()
{
    ESP_ERROR_CHECK(i2s_channel_enable(tx_handle_));
    ESP_ERROR_CHECK(i2s_channel_enable(rx_handle_));
    enable_input();
    enable_output();
}

void AudioHAL::Stop()
{
    ESP_ERROR_CHECK(i2s_channel_disable(tx_handle_));
    ESP_ERROR_CHECK(i2s_channel_disable(rx_handle_));
    disable_input();
    disable_output();
}

void AudioHAL::enable_input()
{
    enable_input_ = true;
}

void AudioHAL::disable_input()
{
    enable_input_ = false;
}

void AudioHAL::enable_output()
{
    enable_output_ = true;
}

void AudioHAL::disable_output()
{
    enable_output_ = false;
}

void AudioHAL::OutputData(std::vector<int16_t> &pcm)
{
    Write(pcm.data(), pcm.size());
}

bool AudioHAL::InputData(std::vector<int16_t> &pcm)
{
    if (Read(pcm.data(), pcm.size()) > 0) {
        return true;
    }
    return false;
}
