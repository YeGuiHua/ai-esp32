#pragma once
#include "wake_word_hal.h"

class CmdWordDetect : public WakeWordHAL
{
public:
    CmdWordDetect();
    ~CmdWordDetect();

private:
    void cmd_word_detect_task();

private:

};