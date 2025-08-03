#pragma once
#include "audio_hal.h"
#include <web_socket.h>

void* create_board();

class Board 
{
public:
    virtual ~Board() = default;

    static Board& GetInstance() 
    {
        static Board* instance = static_cast<Board*>(create_board());
        return *instance;
    }
    virtual int GetRandom();
    
    virtual void StartNetwork() = 0;
    virtual void StopNetwork() = 0;

    virtual AudioHAL* GetAudioHAL() = 0;

    virtual WebSocket* GetWebSocket() = 0;

protected:
    Board();

protected:
    AudioHAL* audio_hal;
    
private:
    Board(const Board&) = delete;
    Board& operator=(const Board&) = delete;
};

#define REGISTER_BOARD(Board_type_class_name) \
void* create_board() { \
    return new Board_type_class_name(); \
}
