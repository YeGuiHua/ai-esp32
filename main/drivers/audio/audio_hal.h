#pragma once
#include <vector>
#include <cstdint>
#include <driver/i2s_std.h>

class AudioHAL 
{
public:
    AudioHAL();
    virtual ~AudioHAL();

    virtual void Start();
    virtual void Stop();

    virtual void enable_input();
    virtual void disable_input();
    virtual void enable_output();
    virtual void disable_output();
    virtual void set_out_volume(int volume) = 0;
    virtual int get_out_volume() const { return output_volume_; }

    inline int get_output_sample_rate() const { return output_sample_rate_; }
    inline int get_input_sample_rate() const { return input_sample_rate_; }
    inline bool is_input_ref() const { return input_ref_; }
    
    void OutputData(std::vector<int16_t>& pcm);
    bool InputData(std::vector<int16_t>& pcm);

protected:
    virtual int Write(const int16_t* data, int samples) = 0;
    virtual int Read(int16_t* data, int samples) = 0;

protected:
    i2s_chan_handle_t tx_handle_ = NULL;
    i2s_chan_handle_t rx_handle_ = NULL;
    int output_sample_rate_ = 0;
    int input_sample_rate_ = 0;
    int output_volume_ = 50;

    bool enable_input_ = false;
    bool enable_output_ = false;
    bool input_ref_ = false;
};