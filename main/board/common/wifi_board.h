#pragma once
#include "board/board.h"

class WifiBoard : public Board {
public:
    WifiBoard();
    virtual ~WifiBoard();

    virtual void StartNetwork() override;
    virtual void StopNetwork() override;

    virtual WebSocket* GetWebSocket() override;

protected:
    bool wifi_config_mode_ = false; 
    void EnterWifiConfigMode();
};