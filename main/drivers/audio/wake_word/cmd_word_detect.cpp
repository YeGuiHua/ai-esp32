#include "cmd_word_detect.h"
#include <esp_log.h>
#include <esp_mn_iface.h>
#include <esp_mn_models.h>
#include <esp_mn_speech_commands.h>

#define TAG "CmdWordDetect"

typedef struct {
    int id;
    const char *command_en;
    const char *command_cn;
} CommandEntry;

CommandEntry command_table[] = {
    {0, "hai mo si", "嗨莫斯"},
    {1, "ni hao mo si", "你好莫斯"},
};

CmdWordDetect::~CmdWordDetect()
{
}

void CmdWordDetect::cmd_word_detect_task()
{
    // int afe_chunk_size = afe_iface_handle_->get_fetch_chunksize(afe_sr_data_);
    // char* mn_name = esp_srmodel_filter(models, ESP_MN_PREFIX, ESP_MN_CHINESE);
    // ESP_LOGI(TAG, "mn_name: %s", mn_name);
    // esp_mn_iface_t *multinet = esp_mn_handle_from_name(mn_name);
    // model_iface_data_t *model_data = multinet->create(mn_name, 3000);

    // esp_mn_commands_clear();
}
