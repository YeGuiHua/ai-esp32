#pragma once
#include <cstdio>
#include <list>
#include <vector>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <mutex>
#include <opus_encoder.h>
#include <opus_decoder.h>
#include <opus_resampler.h>

#include "protocol_adapter.h"
#include "background_task.h"
#include "board.h"
#include "audio_hal.h"

class App 
{
public:
    static App& GetInstance() {
        static App instance;
        return instance;
    }
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    void Start();
    void Run();

    void PlayOpusAudio(const std::string_view& ops_sound_lable);
    void PlayNumber(int num);

private:
    App();
    ~App();
    void print_all_tasks();

    void audio_task_loop();
    void audio_output_process(AudioHAL* audio_);
    bool get_audio_pcm_resampl(std::vector<int16_t>& pcm_data, int target_sample_rate, int samples, bool ref = true);

    void set_opus_param(int sample_rate, int frame_duration_ms, int channels);
    
private:
    std::mutex pcm_mutex_;

    std::unique_ptr<OpusEncoderWrapper> opus_encoder_;
    std::unique_ptr<OpusDecoderWrapper> opus_decoder_;
    OpusResampler input_resampler_;
    OpusResampler output_resampler_;
    OpusResampler ref_resampler_;

    std::unique_ptr<ProtocolAdapter> protocol_;

    std::list<std::vector<uint8_t>> opus_queue_;
    std::condition_variable opus_queue_cv_;

    std::unique_ptr<BackgroundTask> background_task_;

    TaskHandle_t audio_task_handle_ = nullptr;


};