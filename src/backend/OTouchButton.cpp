#include "OTouchButton.h"

OTouchButton::OTouchButton(JACK_EVENT press_event, JACK_EVENT release_event, uint8_t bd, uint8_t bt) : OButton(press_event, release_event, bd, bt) {
        m_raw_buf.buf[0] = bd; 
        m_raw_buf.buf[1] = bt;
        m_raw_buf.buf[2] = 0x00;
        m_raw_buf.len = 3;
}

void OTouchButton::Process(uint8_t* val, IOController* controller) {
        if (val[2])
        {
                controller->Notify(m_short_event);
        }
        else
        {
                controller->Notify(m_long_event);
        }
}
