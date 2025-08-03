#include "wake_word_hal.h"

WakeWordHAL::WakeWordHAL()
{
    evnent_group_handle_ = xEventGroupCreate();
}


void WakeWordHAL::Start() 
{
    xEventGroupSetBits(evnent_group_handle_, WAKE_WORD_RUNNING_BIT);
}

void WakeWordHAL::Stop() 
{
    xEventGroupClearBits(evnent_group_handle_, WAKE_WORD_RUNNING_BIT);
}