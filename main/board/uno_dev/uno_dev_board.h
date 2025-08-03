#pragma once
#include "wifi_board.h"
#include "audio_hal.h"

#define MIC_I2S_PIN_SCK GPIO_NUM_14
#define MIC_I2S_PIN_WS GPIO_NUM_3
#define MIC_I2S_PIN_SD GPIO_NUM_20

#define SPK_I2S_PIN_BCLK GPIO_NUM_17
#define SPK_I2S_PIN_LRCK GPIO_NUM_19
#define SPK_I2S_PIN_DOUT GPIO_NUM_18

#define AUDIO_OUT_SAMPLE_RATE (24000)
#define AUDIO_IN_SAMPLE_RATE (24000)

class UnoDevBoard : public WifiBoard
{
public:
    UnoDevBoard();
    ~UnoDevBoard();

    virtual AudioHAL* GetAudioHAL() override;

protected:

};
