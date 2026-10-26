#include "OWheel.h"

OWheel::OWheel(JACK_EVENT left_event, JACK_EVENT right_event, uint8_t bt) :  m_left_event(left_event),  m_right_event(right_event)
{
        m_raw_buf.buf[0] = 0xb0;
        m_raw_buf.buf[1] = bt;
        m_raw_buf.buf[2] = 0x00;
        m_raw_buf.len = 3;
}

void OWheel::Process(uint8_t* val, IOBackend* backend) 
{
        if(val[2] == 0x01)
                backend->Notify(m_left_event);
        else
                backend->Notify(m_right_event);

}