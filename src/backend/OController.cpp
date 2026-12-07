#include <algorithm>
#include <cstring>
#include <unistd.h>

#include "OSegmentDisplay.h"
#include "OController.h"
#include "OButton.h"
#include "OTimedButton.h"
#include "OTouchButton.h"
#include "OWheel.h"

namespace {

ctl_command s_level = {
    3,
    {0xB0, 0, 0}
};

ctl_command s_lcd_1 = {
    23,
    {0, }
};

ctl_command s_lcd_2 = {
    15,
    {0, }
};

ctl_command s_mtc_full[8] = {
    {3, {0, }},
    {3, {0, }},
    {3, {0, }},
    {3, {0, }},
    {3, {0, }},
    {3, {0, }},
    {3, {0, }},
    {3, {0, }},
};

ctl_command s_mtc_quarter = {
    3, {0, }
};

ctl_command s_marker = {
    3, {0x90, CTL_BUTTON_MARKER, 0x00}
};

}

OController::OController() {
    Init();
}

void OController::Init() {
    m_controls[CTL_BUTTON_KNOB] = std::make_unique<OButton>(CTL_KNOB);
    m_controls[CTL_BUTTON_F6] = std::make_unique<OTimedButton>(CTL_SAVE, CTL_SHUTDOWN, CTL_BUTTON_F6);
    m_controls[CTL_BUTTON_PLAY] = std::make_unique<OButton>(CTL_PLAY, CTL_DOMAIN_BTN, CTL_BUTTON_PLAY);
    m_controls[CTL_BUTTON_STOP] = std::make_unique<OButton>(CTL_STOP, CTL_DOMAIN_BTN, CTL_BUTTON_STOP);
    m_controls[CTL_BUTTON_F1] = std::make_unique<OButton>(CTL_TEACH_MODE, CTL_DOMAIN_BTN, CTL_BUTTON_F1);
    m_controls[CTL_BUTTON_F2] = std::make_unique<OButton>(CTL_STEP_MODE, CTL_DOMAIN_BTN, CTL_BUTTON_F2);
    m_controls[CTL_BUTTON_F3] = std::make_unique<OButton>(CTL_CENTER_THIN);
    m_controls[CTL_BUTTON_F4] = std::make_unique<OTimedButton>(CTL_RANGE_F4, CTL_RANGE_STORE, CTL_BUTTON_F4);
    m_controls[CTL_BUTTON_FADER_PREV] = std::make_unique<OButton>(CTL_FADER_PREV);
    m_controls[CTL_BUTTON_FADER_NEXT] = std::make_unique<OButton>(CTL_FADER_NEXT);
    m_controls[CTL_CURSOR_UP] = std::make_unique<OButton>(CTL_PREV_TRACK);
    m_controls[CTL_CURSOR_DOWN] = std::make_unique<OButton>(CTL_NEXT_TRACK);
    m_controls[CTL_BUTTON_LEFT] = std::make_unique<OButton>(CTL_RANGE_PREV);
    m_controls[CTL_BUTTON_RIGHT] = std::make_unique<OButton>(CTL_RANGE_NEXT);
    m_controls[CTL_BUTTON_TEACH] = std::make_unique<OTouchButton>(CTL_TEACH_PRESS, CTL_TEACH_RELEASE, CTL_DOMAIN_BTN, CTL_BUTTON_TEACH);
    m_controls[CTL_BUTTON_MARKER] = std::make_unique<OTimedButton>(CTL_MARKER_PRESS, CTL_MARKER_STORE, CTL_BUTTON_MARKER);
    m_controls[CTL_BUTTON_SCRUB] = std::make_unique<OTouchButton>(CTL_SCRUB_ON, CTL_SCRUB_OFF, CTL_DOMAIN_BTN, CTL_BUTTON_SCRUB);
    m_controls[CTL_BUTTON_CLICK] = std::make_unique<OButton>(CTL_CLICK);
    m_controls[CTL_BUTTON_CENTER] = std::make_unique<OButton>(CTL_WHEEL_MODE, CTL_DOMAIN_BTN, CTL_BUTTON_CENTER);
    m_controls[CTL_BUTTON_START] = std::make_unique<OButton>(CTL_HOME);
    m_controls[CTL_BUTTON_END] = std::make_unique<OButton>(CTL_END);
    m_controls[CTL_BUTTON_CYCLE] = std::make_unique<OButton>(CTL_LOOP, CTL_DOMAIN_BTN, CTL_BUTTON_CYCLE);
    m_controls[CTL_BUTTON_MASTER] = std::make_unique<OButton>(CTL_TOGGLE_MASTER, CTL_DOMAIN_BTN, CTL_BUTTON_MASTER);
    m_controls[CTL_BUTTON_SELECT] = std::make_unique<OButton>(CTL_UNSELECT, CTL_DOMAIN_BTN, CTL_BUTTON_SELECT);
    m_controls[CTL_BUTTON_MUTE] = std::make_unique<OButton>(CTL_TOGGLE_MUTE, CTL_DOMAIN_BTN, CTL_BUTTON_MUTE);
    m_controls[CTL_BUTTON_REC] = std::make_unique<OButton>(CTL_TOGGLE_REC, CTL_DOMAIN_BTN, CTL_BUTTON_REC);
    m_controls[CTL_BUTTON_DROP] = std::make_unique<OButton>(CTL_DROP_TRACK, CTL_DOMAIN_BTN, CTL_BUTTON_DROP);
    m_controls[CTL_GAIN] = std::make_unique<OWheel>(CTL_PREV_TRACK, CTL_NEXT_TRACK, CTL_GAIN);
    m_controls[CTL_WHEEL_LEFT_RIGHT] = std::make_unique<OWheel>(CTL_WHEEL_LEFT, CTL_WHEEL_RIGHT, CTL_WHEEL_LEFT_RIGHT);
    m_controls[CTL_FADER_TOUCHED] = std::make_unique<OButton>(CTL_TOUCH, CTL_TOUCH_RELEASE);
    m_controls[CTL_FADER_TOUCH] = std::make_unique<OButton>(CTL_FADER, &m_fader_val);
    m_controls[CTL_BUTTON_BPMTIME] = std::make_unique<OButton>(CTL_BPMTIME, CTL_DOMAIN_BTN, CTL_BUTTON_BPMTIME);
}

void OController::SetEventHandler(IOJackHandler* handler) {
    m_event_handler = handler;
}

int OController::ProcessControllerEvent(uint8_t* data, size_t size) {
    if (size != 3) {
        return 0;
    }

    if (data[1] == CTL_BUTTON_DROP) {
        if (data[2]) {
            if (!m_drop_button_down) {
                m_drop_button_down = true;
            }
        } else if (m_drop_button_down) {
            m_drop_button_down = false;
            Notify(CTL_DROP_TRACK);
        }
        return 1;
    }

    if (data[1] == CTL_BUTTON_F4) {
        if (data[2]) {
            if (!m_f4_button_down) {
                m_f4_button_down = true;
            }
        } else if (m_f4_button_down) {
            m_controls[data[1]]->Process(data, this);
            m_f4_button_down = false;
            return 1;
        }
    }

    const auto control = m_controls.find(data[1]);
    if (control != m_controls.end()) {
        control->second->Process(data, this);
        return 1;
    }

    return 0;
}

OQueue<ctl_command*>& OController::GetOutputQueue() {
    return m_ctl_out;
}

void OController::Notify(JACK_EVENT event) {
    m_event_handler->notify_jack(event);
}

void OController::Reset() {
    ControllerShowBpmTime(false);
    ControllerClearMtc();
    ControllerShowPlayState(E_TRANSPORT_STATE::OFF);
    ControllerShowTeach(false);
    ControllerShowRec(false);
    ControllerShowTeachMode(false);
    ControllerShowStepMode(0);
    ControllerShowWheelMode(false);
    ControllerShowCycle(false);
    ControllerShowMarker(false);
    ControllerShowSelect(0);
    ControllerShowScrub();
    ControllerShowLCDName("", 0);
    ControllerShowDrop(false);
    ControllerShowLevel(0.0);
    ControllerShowActive(false);

    while (!m_ctl_out.empty()) {
        usleep(20);
    }
}

void OController::ControllerShowPlayState(E_TRANSPORT_STATE val) {
    switch (val) {
        case E_TRANSPORT_STATE::PLAY:
            ControllerShowPlay(1);
            ControllerShowStop(0);
            break;
        case E_TRANSPORT_STATE::STOP:
            ControllerShowPlay(0);
            ControllerShowStop(1);
            break;
        default:
            ControllerShowPlay(0);
            ControllerShowStop(0);
            break;
    }
}

void OController::ControllerShowPlay(uint8_t val) {
    m_controls[CTL_BUTTON_PLAY]->Show(val, this);
}

void OController::ControllerShowStop(uint8_t val) {
    m_controls[CTL_BUTTON_STOP]->Show(val, this);
}

void OController::ControllerShowDrop(bool val) {
    m_controls[CTL_BUTTON_DROP]->Show(val ? 2 : 0, this);
}

void OController::ControllerShowBpmTime(uint8_t val) {
    m_controls[CTL_BUTTON_BPMTIME]->Show(val, this);
}

void OController::ControllerShowTeach(bool val) {
    m_controls[CTL_BUTTON_TEACH]->Show(val ? 1 : 0, this);
}

void OController::ControllerShowMarker(uint8_t val) {
    switch (val) {
        case 0:
            m_controls[CTL_BUTTON_MARKER]->LedOff(this);
            break;
        case 1:
            m_controls[CTL_BUTTON_MARKER]->LedOn(this);
            break;
        case 2:
            m_controls[CTL_BUTTON_MARKER]->LedBlink(this);
            break;
    }
}

void OController::ControllerShowCycle(bool val) {
    if (val) {
        m_controls[CTL_BUTTON_CYCLE]->LedOn(this);
        ControllerShowPlayState(E_TRANSPORT_STATE::PLAY);
        return;
    }
    m_controls[CTL_BUTTON_CYCLE]->LedOff(this);
    ControllerShowPlayState(E_TRANSPORT_STATE::STOP);
    m_controls[CTL_BUTTON_CYCLE]->Show(0, this);
}

void OController::ControllerShowTeachMode(uint8_t val) {
    m_controls[CTL_BUTTON_F1]->Show(val, this);
}

void OController::ControllerShowSelect(uint8_t val) {
    m_controls[CTL_BUTTON_SELECT]->Show(val, this);
}

void OController::ControllerShowActive(bool val) {
    m_controls[CTL_BUTTON_F6]->Show(val ? 0x40 : 0x00, this);
}

void OController::ControllerShowMaster(bool val) {
    m_controls[CTL_BUTTON_MASTER]->Show(val ? 1 : 0, this);
}

void OController::ControllerShowMute(int val) {
    m_controls[CTL_BUTTON_MUTE]->Show(val, this);
}

void OController::ControllerShowRec(bool val) {
    m_controls[CTL_BUTTON_REC]->Show(val ? 1 : 0, this);
}

void OController::ControllerShowLCDName(std::string name, int color) {
    uint8_t syext[] = {
        0xF0, 0x00, 0x20, 0x32, 0x41, 0x4C, 0x00, 0x04, 0x20, 0x20, 0x20, 0x20,
        0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0xF7
    };

    ctl_command* command = &s_lcd_1;
    std::memcpy(syext + 8, name.c_str(), std::min(size_t{14}, name.size()));
    syext[7] = color;
    command->len = sizeof(syext);
    std::memcpy(command->buf, syext, sizeof(syext));
    m_ctl_out.push(command);
}

void OController::ControllerShowLevel(float val) {
    if (!m_fader_touched) {
        s_level.buf[1] = CTL_FADER_TOUCH;
        s_level.buf[2] = static_cast<uint8_t>(127 * val);
        m_ctl_out.push(&s_level);
    }
}

void OController::ControllerClearMtc() {
    for (int i = 8; i >= 0; --i) {
        s_7seg.buf[16 - i] = 0;
    }
    m_ctl_out.push(&s_7seg);
}

void OController::ControlerShowMtcComplete(uint8_t start, const uint8_t* digits) {
    uint8_t highest = 0;
    for (int i = start; i < 8; ++i) {
        uint8_t digit_pair = digits[i / 2];
        uint8_t digit = (i & 1) ? digit_pair / 10 : digit_pair % 10;

        s_7seg.buf[16 - i] = Nibble2Seven[digit];
        if (digit) {
            highest = i;
        }
    }
    for (int i = 8; i > highest; --i) {
        s_7seg.buf[16 - i] = 0;
    }
    m_ctl_out.push(&s_7seg);
}

void OController::ControlerShowMtcQuarter(uint8_t val) {
    s_mtc_quarter.len = 2;
    s_mtc_quarter.buf[0] = 0xd0;
    s_mtc_quarter.buf[1] = val;
}

void OController::ControllerShowScrub() {
    m_controls[CTL_BUTTON_SCRUB]->Show(m_scrub ? 1 : 0, this);
}

void OController::ControllerShowWheelMode(bool val) {
    m_controls[CTL_BUTTON_CENTER]->Show(val ? 0x40 : 0x00, this);
}

void OController::ControllerShowStepMode(int val) {
    switch (val) {
        case 0:
            m_controls[CTL_BUTTON_F2]->LedOff(this);
            break;
        case 1:
            m_controls[CTL_BUTTON_F2]->LedOn(this);
            break;
        case 2:
            m_controls[CTL_BUTTON_F2]->LedBlink(this);
            break;
    }
}

void OController::ControllerCustom(uint8_t, uint8_t, uint8_t) {
}

uint8_t OController::GetFaderValue() const {
    return m_fader_val;
}

bool OController::GetFaderTouched() const {
    return m_fader_touched;
}

void OController::SetFaderTouched(bool val) {
    m_fader_touched = val;
}

bool OController::GetScrub() const {
    return m_scrub;
}

void OController::SetScrub(bool val) {
    m_scrub = val;
}

bool OController::GetDropMode() const {
    return m_drop_mode;
}

void OController::SetDropMode(bool val) {
    m_drop_mode = val;
}

bool OController::GetTimeMode() const {
    return m_time_mode;
}

void OController::SetTimeMode(bool val) {
    m_time_mode = val;
}

