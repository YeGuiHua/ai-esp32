#pragma once
#include <string>
#include <vector>
#include <functional>

class ProtocolAdapter
{
public:
    ProtocolAdapter();
    ~ProtocolAdapter();

    virtual bool OpenServerChannel() = 0;
    
    virtual void SendAudioData(const std::vector<uint8_t>& audio_data) = 0;
    virtual bool SendListeningStart(bool is_auto);
    virtual bool SendListeningStop();
    
    inline const std::string& GetSessionId() const { return session_id_; }
    inline int GetServerSampleRate() const { return sample_rate_; }
    inline int GetServerChannels() const { return channels_; }
    inline int GetServerFrameDuration() const { return frame_duration_ms_; }
    
    inline void ServerSetParams(const std::function<void()>& callback) { 
        server_set_params_callback_ = callback;
    }
    inline void SetBinaryDataCallback(const std::function<void(const std::vector<uint8_t>&& data)>& callback) {
        binary_data_callback_ = callback;
    }
    
protected:
    virtual bool SendText(const std::string& text) = 0;

protected:
    int sample_rate_ = 16000;
    int channels_ = 1;
    int frame_duration_ms_ = 60;
    std::string session_id_;

    std::function<void()> server_set_params_callback_;
    std::function<void(const std::vector<uint8_t>&& data)> binary_data_callback_;
};

