#pragma once
#include "audio_hal.h"
#include <driver/gpio.h>
#include <esp_codec_dev.h>
#include <esp_codec_dev_defaults.h>
#include <hal/i2c_types.h>

class AudioES8311ES7210 : public AudioHAL   
{
public:
    AudioES8311ES7210(void* i2c_bus_handle, i2c_port_t i2c_port, 
        int input_sample_rate, int output_sample_rate, 
        gpio_num_t mclk_pin, gpio_num_t bclk_pin, gpio_num_t ws_pin, 
        gpio_num_t dout_pin, gpio_num_t din_pin, gpio_num_t pa_pin, 
        bool pa_reverted, uint8_t es8311_i2c_addr, uint8_t es7210_i2c_addr, bool input_ref);
    virtual ~AudioES8311ES7210();

    virtual void enable_input() override;
    virtual void disable_input() override;
    virtual void enable_output() override;
    virtual void disable_output() override;
    virtual void set_out_volume(int volume) override;

    virtual int Write(const int16_t* data, int samples) override;
    virtual int Read(int16_t* data, int samples) override;

private:
    void init_i2s_channle(gpio_num_t mclk_pin, gpio_num_t bclk_pin, gpio_num_t ws_pin, gpio_num_t dout_pin, gpio_num_t din_pin);
    
    void init_es8311(void* i2c_bus_handle, i2c_port_t i2c_port, uint8_t es8311_i2c_addr, gpio_num_t pa_pin, bool pa_reverted);

    void init_es7210(void* i2c_bus_handle, i2c_port_t i2c_port, uint8_t es7210_i2c_addr);

private:
    const audio_codec_data_if_t* data_if_ = nullptr;
    const audio_codec_ctrl_if_t* out_ctrl_if = nullptr;
    const audio_codec_ctrl_if_t* in_ctrl_if = nullptr;
    const audio_codec_if_t* out_codec_if = nullptr;
    const audio_codec_if_t* in_codec_if = nullptr;
    const audio_codec_gpio_if_t* gpio_if = nullptr;
    esp_codec_dev_handle_t audio_output_dev = nullptr;
    esp_codec_dev_handle_t audio_input_dev = nullptr;
};