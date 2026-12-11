#pragma once

#include <string>
#include <chrono>
#include <inttypes.h>
#include "OTypes.h"
#include "IOControl.h"
#include "IOController.h"


class OButton : public IOControl {
public:
    OButton(JACK_EVENT short_event, JACK_EVENT long_event) : m_short_event(short_event), m_long_event(long_event) {}
    OButton(JACK_EVENT event) : m_short_event(event), m_long_event(event) {}
    OButton(JACK_EVENT press_event, JACK_EVENT release_event, uint8_t bd, uint8_t bt) : m_short_event(press_event), m_long_event(release_event) {
        m_raw_buf.buf[0] = bd; 
        m_raw_buf.buf[1] = bt;
        m_raw_buf.buf[2] = 0x00;
        m_raw_buf.len = 3;

    }
    OButton(JACK_EVENT event, uint8_t *sink) : m_short_event(event), m_sink(sink) {}
    OButton(JACK_EVENT event, uint8_t bd, uint8_t bt) : m_short_event(event), m_long_event(event) {
        m_raw_buf.buf[0] = bd; 
        m_raw_buf.buf[1] = bt;
        m_raw_buf.buf[2] = 0x00;
        m_raw_buf.len = 3;
    }
        
    void Process(uint8_t *val, IOController* controller);
    void Show(uint8_t val, IOController* controller);

    void LedOn(IOController* controller);
    void LedOff(IOController* controller);
    void LedBlink(IOController* controller);

protected:
    JACK_EVENT m_short_event;
    JACK_EVENT m_long_event;
    ctl_command m_raw_buf;

private:
    uint8_t *m_sink = nullptr;
};
