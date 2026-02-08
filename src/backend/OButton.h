#pragma ponce

#include <string>
#include <chrono>
#include <inttypes.h>
#include "OTypes.h"
#include "IOButton.h"
#include "IOBackend.h"

typedef enum button_mode {
    TIMED,
    PRESS_RELEASE,
    KNOB,
    TOUCH,
    FADER
} button_mode;

class OButton : public IOButton {
public:
    OButton(JACK_EVENT short_event, JACK_EVENT long_event) : m_short_event(short_event), m_long_event(long_event), m_mode(TIMED) {}
    OButton(JACK_EVENT event) : m_short_event(event), m_long_event(event), m_mode(TIMED) {}
    OButton(JACK_EVENT press_event, JACK_EVENT release_event, button_mode mode) : m_short_event(press_event), m_long_event(release_event), m_mode(mode) {}
    OButton(JACK_EVENT event, uint8_t *sink) : m_short_event(event), m_sink(sink), m_mode(FADER) {}


    void Process(uint8_t *val, IOBackend* backend);
private:
    uint8_t *m_sink;
    button_mode m_mode;
    JACK_EVENT m_short_event;
    JACK_EVENT m_long_event;
    std::chrono::_V2::steady_clock::time_point down_time;
};
