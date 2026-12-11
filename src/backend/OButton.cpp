#include "OButton.h"

void OButton::Process(uint8_t *val, IOController *controller)
{
        if (m_sink) {
                *m_sink = val[2];
                controller->Notify(m_short_event);
        }

        else if (val[2])
                controller->Notify(m_short_event);
}

void OButton::Show(uint8_t val, IOController* controller)
{
        switch (val) {
                case 0:
                        LedOff(controller);
                        break;
                case 1:
                        LedOn(controller);
                        break;
                case 2:
                        LedBlink(controller);
                        break;
        }
}

void OButton::LedOff(IOController* controller)
{
        m_raw_buf.buf[2] = 0x00;
        controller->GetOutputQueue().push(&m_raw_buf);
}

void OButton::LedOn(IOController* controller)
{
        m_raw_buf.buf[2] = 0x41;
        controller->GetOutputQueue().push(&m_raw_buf);
}

void OButton::LedBlink(IOController* controller)
{
        m_raw_buf.buf[2] = 0x40;
        controller->GetOutputQueue().push(&m_raw_buf);
}

