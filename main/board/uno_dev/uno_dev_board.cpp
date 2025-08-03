#include "uno_dev_board.h"
#include "no_audio_codec.h"
#include <esp_log.h>


#define TAG = "UnoBoard"

UnoDevBoard::UnoDevBoard()
{
    audio_hal = new NoAudioCodec(
        AUDIO_IN_SAMPLE_RATE, AUDIO_OUT_SAMPLE_RATE, 
        SPK_I2S_PIN_BCLK, SPK_I2S_PIN_LRCK, SPK_I2S_PIN_DOUT, 
        MIC_I2S_PIN_SCK, MIC_I2S_PIN_WS, MIC_I2S_PIN_SD
    );
    audio_hal->enable_input();
    audio_hal->enable_output();
}

UnoDevBoard::~UnoDevBoard()
{
}

AudioHAL* UnoDevBoard::GetAudioHAL()
{
    return audio_hal;
}

REGISTER_BOARD(UnoDevBoard);