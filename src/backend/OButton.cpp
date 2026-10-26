#include "OButton.h"

void OButton::Process(uint8_t *val, IOBackend *backend)
{
        if (val[2])
                backend->Notify(m_short_event);
}

void OButton::Show(uint8_t val, IOBackend* backend) 
{
        switch (val) {
                case 0:
                        LedOff(backend);
                        break;
                case 1:
                        LedOn(backend);
                        break;
                case 2:
                        LedBlink(backend);
                        break;
        }
}

void OButton::LedOff(IOBackend* backend) 
{
        m_raw_buf.buf[2] = 0x00;
        backend->ctl_out.push(&m_raw_buf);
}

void OButton::LedOn(IOBackend* backend) 
{
        m_raw_buf.buf[2] = 0x41;
        backend->ctl_out.push(&m_raw_buf);
}

void OButton::LedBlink(IOBackend* backend) 
{
        m_raw_buf.buf[2] = 0x40;
        backend->ctl_out.push(&m_raw_buf);
}

