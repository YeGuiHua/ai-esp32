#pragma once
#include <driver/i2s_std.h>
#include <vector>

#include "audio_hal.h"


class NoAudioCodec : public AudioHAL {
public:
    NoAudioCodec(int input_sample_rate, int output_sample_rate, 
        gpio_num_t spk_bclk, gpio_num_t spk_ws, gpio_num_t spk_dout, 
        gpio_num_t mic_sck, gpio_num_t mic_ws, gpio_num_t mic_din
    );
    ~NoAudioCodec();

    // virtual void enable_input() override;
    // virtual void disable_input() override;
    // virtual void enable_output() override;
    // virtual void disable_output() override;
    virtual void set_out_volume(int volume) override;

    virtual int Write(const int16_t* data, int samples) override;
    virtual int Read(int16_t* data, int samples) override;

protected:

};