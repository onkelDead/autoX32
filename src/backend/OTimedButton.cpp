#include "OTimedButton.h"

OTimedButton::OTimedButton(JACK_EVENT short_event, JACK_EVENT long_event, uint8_t bt) : OButton(short_event, long_event, 0xb0, bt) 
{

}

void OTimedButton::Process(uint8_t* val, IOController* controller)
{
        if (val[2])
        {
                if (m_short_event == m_long_event)
                {
                        controller->Notify(m_short_event);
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
                        controller->Notify(m_long_event);
                else
                        controller->Notify(m_short_event);
        }
}