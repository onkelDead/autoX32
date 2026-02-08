#include "OButton.h"

void OButton::Process(uint8_t *val, IOBackend *backend)
{

        switch (m_mode)
        {
        case FADER:
                *m_sink = val[2];
                backend->Notify(m_short_event);
                break;
        case TIMED:
                if (val[2])
                {
                        if (m_short_event == m_long_event)
                        {
                                backend->Notify(m_short_event);
                                return;
                        }
                        down_time = std::chrono::steady_clock::now();
                }
                else
                {
                        if (m_short_event == m_long_event)
                        {
                                //                backend->Notify(m_short_event);
                                return;
                        }
                        if (down_time + std::chrono::milliseconds(1000) < std::chrono::steady_clock::now())
                                backend->Notify(m_long_event);
                        else
                                backend->Notify(m_short_event);
                }
                break;
        case PRESS_RELEASE:
                if (val[2])
                {
                        backend->Notify(m_short_event);
                }
                else
                {
                        backend->Notify(m_long_event);
                }
                break;
        case KNOB:
                switch (val[2])
                {
                case 0x01:
                        backend->Notify(m_short_event);
                        break;
                case 0x41:
                        backend->Notify(m_long_event);
                        break;
                }
                break;
        case TOUCH:
                switch (val[0])
                {
                case 0x80:
                        backend->Notify(m_long_event);
                        break;
                case 0x90:
                        backend->Notify(m_short_event);
                        break;
                }
                break;
        }
}
