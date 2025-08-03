#include "board.h"
#include <esp_random.h>

Board::Board()
{
}

int Board::GetRandom()
{
    uint32_t random_value = esp_random();
    return 100000 + (random_value % 900000);  // 100000 ~ 999999
}