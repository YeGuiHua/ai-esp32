#include <arpa/inet.h>
#include <cstring>
#include <esp_log.h>
#include "app.h"
#include "ops.h"
#include "wake_word_detect.h"

#ifdef CONFIG_PROTOCOL_TYPE_WEBSOCKET
#include "websocket_protocol.h"
#endif

#define TAG "App"

App::App()
{
    background_task_ = std::make_unique<BackgroundTask>(4096 * 8);
    opus_encoder_ = std::make_unique<OpusEncoderWrapper>(16000, 1, 60);
    opus_decoder_ = std::make_unique<OpusDecoderWrapper>(16000, 1, 60);

#ifdef CONFIG_PROTOCOL_TYPE_WEBSOCKET
    protocol_ = std::make_unique<WebsocketProtocol>();
#endif
    if (protocol_ == nullptr) {
        ESP_LOGE(TAG, "网络协议创建失败");
        while(true) vTaskDelay(pdMS_TO_TICKS(500));
    }
    int input_sample_rate = Board::GetInstance().GetAudioHAL()->get_input_sample_rate();
    output_resampler_.Configure(opus_decoder_->sample_rate(), input_sample_rate);
}

App::~App()
{
    if (audio_task_handle_) {
        vTaskDelete(audio_task_handle_);
        audio_task_handle_ = nullptr;
    }
}

void App::audio_task_loop()
{
    auto audio_ = Board::GetInstance().GetAudioHAL();
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(30));
        App::audio_output_process(audio_);
    }
}

void App::Start()
{
    xTaskCreatePinnedToCore([](void* arg){
        App* app = static_cast<App*>(arg);
        app->audio_task_loop();
    }, "audio", 4096 * 2, this, 8, &audio_task_handle_, 0);
}

void App::Run()
{
    auto& board = Board::GetInstance();
    // board.StartNetwork();
    
    auto audio_hal = board.GetAudioHAL();
    audio_hal->Start();
    audio_hal->set_out_volume(30);

    // protocol_->ServerSetParams([this](){
    //     set_opus_param(
    //         protocol_->GetServerSampleRate(), 
    //         protocol_->GetServerFrameDuration(), 
    //         protocol_->GetServerChannels()
    //     );
    // });
    // protocol_->SetBinaryDataCallback([this](const std::vector<uint8_t>&& data){
    //     std::lock_guard<std::mutex> lock(pcm_mutex_);
    //     opus_queue_.emplace_back(data);
    // });
    // protocol_->OpenServerChannel();

    ref_resampler_.Configure(audio_hal->get_input_sample_rate(), 16000);
    input_resampler_.Configure(audio_hal->get_input_sample_rate(), 16000);


    printf("listening...\n");

    auto wake_word_hal = WakeWordDetect(audio_hal);
    wake_word_hal.Start();
    wake_word_hal.SetOnWakeWordDetected([this](const std::string& wake_word){
        std::printf("wake word: %s\n", wake_word.c_str());
    });

    int samples = wake_word_hal.GetFeedSize(1);
    for (size_t i = 0; i < 50; i++) {
        std::vector<int16_t> pcm_data(samples);
        if (!get_audio_pcm_resampl(pcm_data, protocol_->GetServerSampleRate(), samples, false)) 
            break;
        wake_word_hal.Feed(pcm_data);
    }
    printf("stop listening\n");




    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        // print_all_tasks();
    }
}


void App::PlayOpusAudio(const std::string_view &ops_sound_lable)
{
    {
        std::unique_lock<std::mutex> lock(pcm_mutex_);
        opus_queue_cv_.wait(lock, [this]() {
            return opus_queue_.empty();
        });
    }

    background_task_->WaitForCompletion();

    const char* data = ops_sound_lable.data();
    size_t size = ops_sound_lable.size();

    for (const char* p = data; p < data + size;)
    {
        auto ops_frame_header = (OpsHeaderStructure*)p;
        auto payload_size = ntohs(ops_frame_header->payload_size);
        
        std::vector<uint8_t> opus(payload_size);
        memcpy(opus.data(), ops_frame_header->payload, payload_size);
        
        p += sizeof(OpsHeaderStructure) + payload_size;
        std::lock_guard<std::mutex> lock(pcm_mutex_);
        opus_queue_.emplace_back(std::move(opus));
    }

}

void App::PlayNumber(int num)
{
    if (num < 0) {
        num = -num;
    }

    std::string num_str = std::to_string(num);
    for (char c : num_str) {
        int digit = c - '0';
        if (digit >= 0 || digit <= 9) {
            PlayOpusAudio(OpsSoundLable::DIGIT_AUDIO[digit]);
        }
    }
}

void App::audio_output_process(AudioHAL* audio_)
{
    std::unique_lock<std::mutex> lock(pcm_mutex_);
    if (opus_queue_.empty()) {
        opus_queue_cv_.notify_one();
        return;
    }
    auto opus = std::move(opus_queue_.front());
    opus_queue_.pop_front();
    lock.unlock();
    audio_->enable_output();

    background_task_->AddTask([this, opus = std::move(opus), audio_]() mutable {
        std::vector<int16_t> pcm;
        if (!opus_decoder_->Decode(std::move(opus), pcm)) {
            return;
        }
        int target_size = output_resampler_.GetOutputSamples(pcm.size());
        std::vector<int16_t> resampled_pcm(target_size);
        output_resampler_.Process(pcm.data(), pcm.size(), resampled_pcm.data());
        pcm = std::move(resampled_pcm);

        audio_->OutputData(pcm);
    });
}

/**
 * @brief 获取音频pcm数据 (重采样后)
 * @param pcm_data 存储PCM数据的向量
 * @param target_sample_rate 目标采样率
 * @param samples 要获取的采样数
 * @param ref 是否使用参考音频
 * @return 是否获取成功
 */
bool App::get_audio_pcm_resampl(std::vector<int16_t> &pcm_data, int target_sample_rate, int samples, bool ref)
{
    bool is_target = true;
    auto audio_ = Board::GetInstance().GetAudioHAL();

    // 目标采样率与麦克风采样率不一致时需要重采样
    if (audio_->get_input_sample_rate() != target_sample_rate) 
    {
        samples = samples * audio_->get_input_sample_rate() / target_sample_rate;
        is_target = false;
    }

    pcm_data.resize(samples);
    if (!audio_->InputData(pcm_data)) {
        return false;
    }

    // 如果音频为设置参考通道(单通道)
    if (!audio_->is_input_ref()){
        if (!is_target) {
            auto out_sizze = input_resampler_.GetOutputSamples(pcm_data.size());
            std::vector<int16_t> target_pcm(out_sizze);
            input_resampler_.Process(pcm_data.data(), pcm_data.size(), target_pcm.data());
            pcm_data = std::move(target_pcm);
        }
        return true;
    }

    auto mic_pcm = std::vector<int16_t>(pcm_data.size() / 2);
    auto ref_pcm = std::vector<int16_t>(pcm_data.size() / 2);
    for (int i = 0, j = 0; i < mic_pcm.size(); i++, j += 2) {
        mic_pcm[i] = pcm_data[j];
        ref_pcm[i] = pcm_data[j + 1];
    }

    auto out_sizze = input_resampler_.GetOutputSamples(mic_pcm.size());
    auto mic_target_pcm = std::vector<int16_t>(out_sizze);
    input_resampler_.Process(mic_pcm.data(), mic_pcm.size(), mic_target_pcm.data());

    if (!ref)
    {
        if (!is_target) {
            pcm_data = std::move(mic_target_pcm);
        } else {
            pcm_data = std::move(mic_pcm);
        }
        return true;
    }

    // TODO: 参考音频处理
    auto ref_target_pcm = std::vector<int16_t>(ref_resampler_.GetOutputSamples(ref_pcm.size()));
    ref_resampler_.Process(ref_pcm.data(), ref_pcm.size(), ref_target_pcm.data());
    pcm_data.resize(mic_target_pcm.size() + ref_target_pcm.size());
    for (size_t i = 0, j = 0; i < mic_target_pcm.size(); i++, j+=2) {
        pcm_data[j] = mic_target_pcm[i];
        pcm_data[j+1] = ref_target_pcm[i];
    }
    return true;
}

void App::set_opus_param(int sample_rate, int frame_duration_ms, int channels)
{
    if (opus_encoder_->sample_rate() != sample_rate ||
        opus_encoder_->duration_ms() != frame_duration_ms) 
    {
        opus_encoder_.reset();
        opus_encoder_ = std::make_unique<OpusEncoderWrapper>(sample_rate, channels, frame_duration_ms);
    }

    if (opus_decoder_->sample_rate() != sample_rate ||
        opus_decoder_->duration_ms() != frame_duration_ms) 
    {
        ESP_LOGW(TAG, "opus解码器参数改变,本地音频播可能异常");
        opus_decoder_.reset();
        opus_decoder_ = std::make_unique<OpusDecoderWrapper>(sample_rate, channels, frame_duration_ms);
    }

    auto audio_ = Board::GetInstance().GetAudioHAL();
    if (opus_encoder_->sample_rate() != audio_->get_input_sample_rate())
    {
        input_resampler_.Configure(audio_->get_input_sample_rate(), opus_encoder_->sample_rate());
    }
    if (opus_decoder_->sample_rate() != audio_->get_output_sample_rate())
    {
        output_resampler_.Configure(opus_decoder_->sample_rate(), audio_->get_output_sample_rate());
    }
    

}

void App::print_all_tasks() {
    char task_list_buffer[1024];
    vTaskList(task_list_buffer);
    std::printf("Task List:\n%s", task_list_buffer);
}
