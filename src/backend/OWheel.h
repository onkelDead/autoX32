#pragma once

#include "IOBackend.h"
#include "IOControl.h"

class OWheel : public IOControl 
{
public:
        OWheel(JACK_EVENT left_event, JACK_EVENT right_event, uint8_t bt);

        void Process(uint8_t *val, IOBackend* backend);
        void Show(uint8_t val, IOBackend* backend) {};
        virtual void LedOn(IOBackend* backend) {};
        virtual void LedOff(IOBackend* backend) {};
        virtual void LedBlink(IOBackend* backend) {};

private:
        JACK_EVENT m_left_event;
        JACK_EVENT m_right_event;
        ctl_command m_raw_buf;

};
