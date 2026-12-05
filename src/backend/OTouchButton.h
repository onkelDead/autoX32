#pragma once

#include <string>
#include <chrono>
#include <inttypes.h>
#include "OTypes.h"
#include "OButton.h"

class IOController;

class OTouchButton : public OButton {
public:    
    OTouchButton(JACK_EVENT press_event, JACK_EVENT release_event, uint8_t bd, uint8_t bt);

    void Process(uint8_t* val, IOController* controller) override;

private:

    std::chrono::_V2::steady_clock::time_point down_time;
    ctl_command m_raw_buf;
};