#pragma once

#include "OButton.h"

class IOBackend;

class OTimedButton : public OButton 
{
public:
        OTimedButton(JACK_EVENT short_event, JACK_EVENT long_event, uint8_t bt);

        void Process(uint8_t* val, IOController* controller) override;
private:
        std::chrono::_V2::steady_clock::time_point down_time;
};
