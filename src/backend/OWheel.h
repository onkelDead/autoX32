#pragma once

#include "IOController.h"
#include "IOControl.h"

class OWheel : public IOControl 
{
public:
        OWheel(JACK_EVENT left_event, JACK_EVENT right_event, uint8_t bt);

        void Process(uint8_t *val, IOController* controller);
        void Show(uint8_t val, IOController* controller) {};
        virtual void LedOn(IOController* controller) {};
        virtual void LedOff(IOController* controller) {};
        virtual void LedBlink(IOController* controller) {};

private:
        JACK_EVENT m_left_event;
        JACK_EVENT m_right_event;
        ctl_command m_raw_buf;

};
