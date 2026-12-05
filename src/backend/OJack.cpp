/*
  Copyright 2021 Detlef Urban <onkel@paraair.de>

  Permission to use, copy, modify, and/or distribute this software for any
  purpose with or without fee is hereby granted, provided that the above
  copyright notice and this permission notice appear in all copies.

  THIS SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
  WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
  MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
  ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
  WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
  ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
  OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include <jack/jack.h>
#include <jack/midiport.h>

#include "OSegmentDisplay.h"

#include "OJack.h"
#include <queue>
#include <iostream>

jack_port_t *mmc_in_port;
jack_port_t *mmc_out_port;
jack_port_t *mtc_port;
jack_port_t *ctl_in_port;
jack_port_t *ctl_out_port;


static bool doLocate = false;
static jack_midi_data_t locate[] = {0xf0, 0x7f, 0x7f, 0x06, 0x44, 0x06, 0x01, 0, 0, 0, 0, 0, 0xf7};


static ctl_command s_level = {
    3, 
    { 0xB0, 0, 0}
};

static ctl_command s_lcd_1 = {
    23,
    {0, }
};

static ctl_command s_lcd_2 = {
    15,
    {0, }
};

static ctl_command s_mtc_full[8] = {
    { 3, {0, } },
    { 3, {0, } },
    { 3, {0, } },
    { 3, {0, } },
    { 3, {0, } },
    { 3, {0, } },
    { 3, {0, } },
    { 3, {0, } },
};

static ctl_command s_mtc_quarter = {
    3, {0, }
};

static ctl_command s_marker = {
    3, {0xb0, CTL_BUTTON_MARKER, 0x00 }
};


static int process(jack_nframes_t nframes, void *arg) {

    OJack* jack = (OJack*) arg;
    jack_midi_event_t in_event;
    jack_nframes_t event_count;

    unsigned int i;
    void *mmc_in_port_buf;
    void *mmc_out_port_buf;
    void *mtc_in_port_buf;

    void *ctl_in_port_buf;
    void *ctl_out_port_buf;

    mmc_in_port_buf = jack_port_get_buffer(mmc_in_port, nframes);
    event_count = jack_midi_get_event_count(mmc_in_port_buf);
    for (i = 0; i < event_count; i++) {
        jack_midi_event_get(&in_event, mmc_in_port_buf, i);
        jack->ProcessMMCEvent(in_event.buffer, in_event.size);
    }

    mtc_in_port_buf = jack_port_get_buffer(mtc_port, nframes);
    event_count = jack_midi_get_event_count(mtc_in_port_buf);
    for (i = 0; i < event_count; i++) {
        jack_midi_event_get(&in_event, mtc_in_port_buf, i);
        jack->ProcessMTCEvent(in_event.buffer);
    }


    if (!jack->mmc_out.empty()) {
        uint8_t c;
        
        jack_midi_data_t midi_playstop[] = {0xf0, 0x7f, 0x00, 0x06, 0x03, 0xf7};

        jack->mmc_out.front_pop(&c);

        mmc_out_port_buf = jack_port_get_buffer(mmc_out_port, nframes);
        jack_midi_clear_buffer(mmc_out_port_buf);

        unsigned char *buffer = jack_midi_event_reserve(mmc_out_port_buf, 0, sizeof (midi_playstop));
        memcpy(buffer, midi_playstop, sizeof (midi_playstop));
        buffer[4] = c;
    }

    if (doLocate) {
        mmc_out_port_buf = jack_port_get_buffer(mmc_out_port, nframes);
        jack_midi_clear_buffer(mmc_out_port_buf);

        unsigned char *buffer = jack_midi_event_reserve(mmc_out_port_buf, 0, sizeof (locate));
        memcpy(buffer, locate, sizeof (locate));
        doLocate = false;
    }

    ctl_out_port_buf = jack_port_get_buffer(ctl_out_port, nframes);
    jack_midi_clear_buffer(ctl_out_port_buf);
    while (!jack->ctl_out.empty()) {
        ctl_command* c;
        jack->ctl_out.front_pop(&c);

        unsigned char *buffer = jack_midi_event_reserve(ctl_out_port_buf, 0, c->len);
        for (int i = 0; i < c->len; i++) {
            buffer[i] = c->buf[i];
        }
    }

    ctl_in_port_buf = jack_port_get_buffer(ctl_in_port, nframes);
    event_count = jack_midi_get_event_count(ctl_in_port_buf);
    for (i = 0; i < event_count; i++) {
        jack_midi_event_get(&in_event, ctl_in_port_buf, i);
        jack->ProcessControllerEvent(in_event.buffer, in_event.size);
    }
    return 0;
}

static void jack_shutdown(void *arg) {
    // TODO: fix me, what to do if jack server stops
    exit(1);
}

static void on_port_connect(jack_port_id_t a, jack_port_id_t b, int connect, void* arg) {
    ((OJack*)arg)->OnPortConnect(a, b, connect);
}

void OJack::OnPortConnect(jack_port_id_t a, jack_port_id_t b, int connect) {

    const char* port_name_a = jack_port_name(jack_port_by_id(m_jack_client, a));
    const char* port_name_b = jack_port_name(jack_port_by_id(m_jack_client, b));

    if (connect) {
        if (strcmp(port_name_b, ONKEL_C_IN_PORT_NAME) == 0) {
            m_config->set_string("controller_in_port", port_name_a);
        }
        if (strcmp(port_name_a, ONKEL_C_OUT_PORT_NAME) == 0) {
            m_config->set_string("controller_out_port", port_name_b);
        }
        if (strcmp(port_name_a, ONKEL_D_MMC_OUT_PORT_NAME) == 0) {
            m_config->set_string("mmc_out_port", port_name_b);
        }
        if (strcmp(port_name_b, ONKEL_D_MMC_IN_PORT_NAME) == 0) {
            m_config->set_string("mmc_in_port", port_name_a);
        }
        if (strcmp(port_name_b, ONKEL_D_MTC_IN_PORT_NAME) == 0) {
            m_config->set_string("mtc_in_port", port_name_a);
        }
        
    }
    if (connect)
        std::cout << "Connect ";
    else
        std::cout << "Disconnect ";
    std::cout << "'" << port_name_a << "' to '" << port_name_b << '"' << std::endl;
}

void on_register_client(const char* name, int reg, void *arg) {
#ifdef SHOW_JACK_PORT_REGISTRATION
    if (reg)
        printf("Register ");
    else
        printf("Unregister ");
    printf("Client '%s'\n", name);
#endif
    return;
}

void on_register_port(jack_port_id_t port, int reg, void *arg) {
    OJack* jack = (OJack*) arg;

    const char* port_name = jack_port_name(jack_port_by_id(jack->m_jack_client, port));

#ifdef SHOW_JACK_PORT_REGISTRATION
    if (reg)
        printf("Register ");
    else
        printf("Unregister ");
    printf(" Port '%s'\n", port_name);
#endif
    if (reg) {
        if (strcmp("ardour:MTC out", port_name) == 0)
            jack->m_reconnect_mtc_out = true;
        if (strcmp("ardour:MMC out", port_name) == 0)
            jack->m_reconnect_mmc_out = true;
        if (strcmp("ardour:MMC in", port_name) == 0)
            jack->m_reconnect_mmc_in = true;
        if (strcmp("OSerialBridge:out", port_name) == 0)
            jack->m_reconnect_ctl_out = true;
        if (strcmp("OSerialBridge:in", port_name) == 0)
            jack->m_reconnect_ctl_in = true;

    }
}

void OJack::Init() {

    m_controls[CTL_BUTTON_KNOB] = new OButton(CTL_KNOB);
    m_controls[CTL_BUTTON_F6] = new OTimedButton(CTL_SAVE, CTL_SHUTDOWN, CTL_BUTTON_F6);
    m_controls[CTL_BUTTON_PLAY] = new OButton(CTL_PLAY, CTL_DOMAIN_BTN, CTL_BUTTON_PLAY);
    m_controls[CTL_BUTTON_STOP] = new OButton(CTL_STOP, CTL_DOMAIN_BTN, CTL_BUTTON_STOP);
    m_controls[CTL_BUTTON_F1] = new OButton(CTL_TEACH_MODE, CTL_DOMAIN_BTN, CTL_BUTTON_F1);
    m_controls[CTL_BUTTON_F2] = new OButton(CTL_STEP_MODE, CTL_DOMAIN_BTN, CTL_BUTTON_F2);
    m_controls[CTL_BUTTON_F3] = new OButton(CTL_CENTER_THIN);
    m_controls[CTL_BUTTON_F4] = new OTimedButton(CTL_RANGE_F4, CTL_RANGE_STORE, CTL_BUTTON_F4);
    m_controls[CTL_BUTTON_FADER_PREV] = new OButton(CTL_FADER_PREV);
    m_controls[CTL_BUTTON_FADER_NEXT] = new OButton(CTL_FADER_NEXT);
    m_controls[CTL_CURSOR_UP] = new OButton(CTL_PREV_TRACK);
    m_controls[CTL_CURSOR_DOWN] = new OButton(CTL_NEXT_TRACK);
    m_controls[CTL_BUTTON_LEFT] = new OButton(CTL_RANGE_PREV);
    m_controls[CTL_BUTTON_RIGHT] = new OButton(CTL_RANGE_NEXT);
    m_controls[CTL_BUTTON_TEACH] = new OTouchButton(CTL_TEACH_PRESS, CTL_TEACH_RELEASE, CTL_DOMAIN_BTN, CTL_BUTTON_TEACH);
    m_controls[CTL_BUTTON_MARKER] = new OTimedButton(CTL_MARKER_PRESS, CTL_MARKER_STORE, CTL_BUTTON_MARKER);
    m_controls[CTL_BUTTON_SCRUB] = new OTouchButton(CTL_SCRUB_ON, CTL_SCRUB_OFF, CTL_DOMAIN_BTN, CTL_BUTTON_SCRUB);
    m_controls[CTL_BUTTON_CLICK] = new OButton(CTL_CLICK);
    m_controls[CTL_BUTTON_CENTER] = new OButton(CTL_WHEEL_MODE, CTL_DOMAIN_BTN, CTL_BUTTON_CENTER);
    m_controls[CTL_BUTTON_START] = new OButton(CTL_HOME);
    m_controls[CTL_BUTTON_END] = new OButton(CTL_END);
    m_controls[CTL_BUTTON_CYCLE] = new OButton(CTL_LOOP, CTL_DOMAIN_BTN, CTL_BUTTON_CYCLE);
    m_controls[CTL_BUTTON_MASTER] = new OButton(CTL_TOGGLE_MASTER);
    m_controls[CTL_BUTTON_SELECT] = new OButton(CTL_UNSELECT, CTL_DOMAIN_BTN, CTL_BUTTON_SELECT);
    m_controls[CTL_BUTTON_MUTE] = new OButton(CTL_TOGGLE_MUTE, CTL_DOMAIN_BTN, CTL_BUTTON_MUTE);
    m_controls[CTL_BUTTON_REC] = new OButton(CTL_TOGGLE_REC, CTL_DOMAIN_BTN, CTL_BUTTON_REC);
    m_controls[CTL_BUTTON_DROP] = new OButton(CTL_DROP_TRACK, CTL_DOMAIN_BTN, CTL_BUTTON_DROP);
    m_controls[CTL_GAIN] = new OWheel(CTL_PREV_TRACK, CTL_NEXT_TRACK, CTL_GAIN);
    m_controls[CTL_WHEEL_LEFT_RIGHT] = new OWheel(CTL_WHEEL_LEFT, CTL_WHEEL_RIGHT, CTL_WHEEL_LEFT_RIGHT);

    m_controls[CTL_FADER_TOUCHED] = new OButton(CTL_TOUCH, CTL_TOUCH_RELEASE);

    m_controls[CTL_FADER_TOUCH] = new OButton(CTL_FADER, &m_fader_val);

    m_controls[CTL_BUTTON_BPMTIME] = new OButton(CTL_BPMTIME, CTL_DOMAIN_BTN, CTL_BUTTON_BPMTIME);
}

int OJack::Connect(IOJackHandler* wnd) {
    int errcode;
    
    m_parent = wnd;

    if ((m_jack_client = jack_client_open("autoX32", JackNullOption, NULL)) == 0) {
        fprintf(stderr, "jack server not running?\n");
        return 1;
    }
    std::cout << "Jack: client created." << std::endl;

    jack_set_client_registration_callback(m_jack_client, on_register_client, this);
    jack_set_port_registration_callback(m_jack_client, on_register_port, this);
    jack_set_port_connect_callback(m_jack_client, on_port_connect, this);

    jack_set_process_callback(m_jack_client, process, this);

    jack_on_shutdown(m_jack_client, jack_shutdown, 0);

    mmc_in_port = jack_port_register(m_jack_client, ONKEL_D_MMC_IN_PORT, JACK_DEFAULT_MIDI_TYPE, JackPortIsInput, 0);
    mmc_out_port = jack_port_register(m_jack_client, ONKEL_D_MMC_OUT_PORT, JACK_DEFAULT_MIDI_TYPE, JackPortIsOutput, 0);
    mtc_port = jack_port_register(m_jack_client, ONKEL_D_MTC_IN_PORT, JACK_DEFAULT_MIDI_TYPE, JackPortIsInput, 0);
    ctl_in_port = RegisterPort(ONKEL_C_IN_PORT, JACK_DEFAULT_MIDI_TYPE, JackPortIsInput, 0);
    ctl_out_port = jack_port_register(m_jack_client, ONKEL_C_OUT_PORT, JACK_DEFAULT_MIDI_TYPE, JackPortIsOutput, 0);

    if (jack_activate(m_jack_client)) {
        std::cerr << "cannot activate client: errorcode " << errcode << std::endl;
        return 1;
    }

    std::string ctrl_in_port = m_config->get_string("controller_in_port");
    std::cout << "Jack: connect '" << ONKEL_C_IN_PORT_NAME << "' to '" << ctrl_in_port << std::endl;
    if ((errcode = jack_connect(m_jack_client, ctrl_in_port.c_str(), ONKEL_C_IN_PORT_NAME)) != 0) {
        std::cerr << "ERROR: OJack::Connect() on " << ONKEL_C_IN_PORT_NAME << " failed with error code " << errcode << std::endl;
    }
    
    std::string ctrl_out_port = m_config->get_string("controller_out_port");
    std::cout << "Jack: connect '" << ONKEL_C_OUT_PORT_NAME << "' to '" << ctrl_out_port << std::endl;
    if ((errcode = jack_connect(m_jack_client, ONKEL_C_OUT_PORT_NAME, ctrl_out_port.c_str())) != 0) {
        std::cerr << "ERROR: OJack::Connect() on " << ONKEL_C_OUT_PORT_NAME << " failed with error code " << errcode << std::endl;
    }

    std::string mmc_in_port = m_config->get_string("mmc_in_port");
    std::cout << "Jack: connect '" << ONKEL_D_MMC_IN_PORT_NAME << "' to '" << mmc_in_port << std::endl;
    if ((errcode = jack_connect(m_jack_client, mmc_in_port.c_str(), ONKEL_D_MMC_IN_PORT_NAME)) != 0) {
        std::cerr << "ERROR: OJack::Connect() on " << ONKEL_D_MMC_IN_PORT_NAME << " failed with error code " << errcode << std::endl;
    }

    std::string mtc_in_port = m_config->get_string("mtc_in_port");
    std::cout << "Jack: connect '" << ONKEL_D_MTC_IN_PORT_NAME << "' to '" << mtc_in_port << std::endl;
    if ((errcode = jack_connect(m_jack_client, mtc_in_port.c_str(), ONKEL_D_MTC_IN_PORT_NAME)) != 0) {
        std::cerr << "ERROR: OJack::Connect() on " << ONKEL_D_MTC_IN_PORT_NAME << " failed with error code " << errcode << std::endl;
    }
    
    std::string mmc_out_port = m_config->get_string("mmc_out_port");
    std::cout << "Jack: connect '" << ONKEL_D_MMC_OUT_PORT_NAME << "' to '" << mmc_out_port << std::endl;
    if ((errcode = jack_connect(m_jack_client, ONKEL_D_MMC_OUT_PORT_NAME, mmc_out_port.c_str())) != 0) {
        std::cerr << "ERROR: OJack::Connect() on " << ONKEL_D_MMC_OUT_PORT_NAME << " failed with error code " << errcode << std::endl;
    }
    
    return 0;
}

jack_port_t* OJack::RegisterPort(const char *port_name,
                                 const char *port_type,
                                 unsigned long flags,
                                 unsigned long buffer_size)
                                  {
                                    return jack_port_register(m_jack_client, port_name, port_type, flags, buffer_size);
                                  }

void OJack::ControllerReset() {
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
    
    while (!ctl_out.empty()) {
        usleep(20);
    }
}

void OJack::Disconnect() {
    jack_deactivate(m_jack_client);
    jack_client_close(m_jack_client);
}

int OJack::ProcessMMCEvent(uint8_t* data, size_t len) {

    if (len > 4) {
        switch (data[4]) {
            case 1:
                Notify(MMC_STOP);
                break;
            case 2:
            case 3:
                Notify(MMC_PLAY);
                break;
        }
        return 1;
    }
    return 0;
}

int OJack::ProcessMTCEvent(uint8_t* data) {

    if (data[0] == 0xf1) {
        QuarterFrame(data[1]);
        Notify(MTC_QUARTER_FRAME);
    } else if (data[0] == 0xf0) {
        GetMidiMtc()->FullFrame(data);
        Notify(MTC_COMPLETE);
    }
    return 1;
}

int OJack::ProcessControllerEvent(uint8_t* data, size_t size)
{
    if (size == 3) {
#ifdef LOG_CTRL_EVENTS        
        std::ios_base::fmtflags f( cout.flags() );  // save flags state
        cout << "process_ctl_event: c:" << hex << (int)data[0] << " b:" << hex << (int)data[1] << " v:" << hex << (int)data[2] << endl;
        cout.flags( f );  // restore flags state
#endif
        if (data[1] == CTL_BUTTON_DROP) {
            if (data[2]) {
                if (!m_drop_button_down) {
                    m_drop_button_down = true;
                    m_drop_range_chord = false;
                }
            } else if (m_drop_button_down) {
                m_drop_button_down = false;
                if (!m_drop_range_chord) {
                    Notify(CTL_DROP_TRACK);
                }
                m_drop_range_chord = false;
            }
            return 1;
        }

        if (data[1] == CTL_BUTTON_F4) {
            if (data[2]) {
                if (!m_f4_button_down) {
                    m_f4_button_down = true;
                    m_f4_started_while_drop_down = m_drop_button_down;
                }
            } else if (m_f4_button_down) {
                m_controls[data[1]]->Process(data, this);
                m_f4_button_down = false;
                m_f4_started_while_drop_down = false;
                return 1;
            }
        }

        if (m_controls.contains(data[1]))
        {
            m_controls[data[1]]->Process(data, this);
            return 1;
        }            

        printf("uncaught 0x%02x 0x%02x 0x%02x\n", data[0], data[1], data[2]);
    }
    return 0;    
}

void OJack::Play(bool mmc) {
    if (mmc)
        mmc_out.push(0x03);
    ControllerShowPlayState(E_TRANSPORT_STATE::PLAY);
}

void OJack::ReconnectPorts() {
    if (m_reconnect_mtc_out) {
        m_reconnect_mtc_out = false;
        jack_connect(m_jack_client, "ardour:MTC out", "autoX32:Ardour MTC in");
    }

    if (m_reconnect_mmc_out) {
        m_reconnect_mmc_out = false;
        jack_connect(m_jack_client, "ardour:MMC out", "autoX32:Ardour MMC in");
    }

    if (m_reconnect_mmc_in) {
        m_reconnect_mmc_in = false;
        if (!jack_connect(m_jack_client, "autoX32:Ardour MMC out", "ardour:MMC in"))
            Notify(MMC_RESET);
    }

    if (m_reconnect_ctl_in) {
        jack_connect(m_jack_client, "OSerialBridge:out", "autoX32:Onkel Controller in");
        m_reconnect_ctl_in = false;
    }
    if (m_reconnect_ctl_out) {
        jack_connect(m_jack_client, "autoX32:Onkel Controller out", "OSerialBridge:in");
        m_reconnect_ctl_out = false;
    }
}

void OJack::Stop(bool mmc) {
    if (mmc)
        mmc_out.push(0x01);
    ControllerShowPlayState(E_TRANSPORT_STATE::STOP);
}

void OJack::Locate(int frame) {
    int mm = (frame / 4) % 30;
    int sec = (frame / 120) % 60;
    int min = (frame / 7200) % 60;
    int hour = (frame / 432000);
    locate[7] = hour;
    locate[8] = min;
    locate[9] = sec;
    locate[10] = mm;
    doLocate = true;
}

int OJack::GetFrame() {
    return m_midi_mtc.GetFrame();
}

void OJack::SetFrame(int frame) {
    m_midi_mtc.SetFrame(frame);
}

void OJack::QuarterFrame(uint8_t q) {
    int s = m_midi_mtc.QuarterFrame(q);
    ControlerShowMtcComplete(s);
}

void OJack::Notify(JACK_EVENT event) {
    if (event == CTL_RANGE_F4 && m_drop_button_down && m_f4_started_while_drop_down) {
        m_drop_range_chord = true;
        event = CTL_RANGE_DELETE;
    }
    m_parent->notify_jack(event);
}

std::string OJack::GetTimeCode() {
    return m_midi_mtc.GetTimeCode();
}

uint8_t* OJack::GetTimeDiggits() {
    return m_midi_mtc.diggit;
}

void OJack::ControllerShowPlayState(E_TRANSPORT_STATE val) {
    switch(val) {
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

void OJack::ControllerShowPlay(uint8_t val) {
    m_controls[CTL_BUTTON_PLAY]->Show(val, this);
}

void OJack::ControllerShowStop(uint8_t val) {
    m_controls[CTL_BUTTON_STOP]->Show(val, this);
}

void OJack::ControllerShowDrop(bool val) {
    m_controls[CTL_BUTTON_DROP]->Show(val ? 2 : 0, this);
}

void OJack::ControllerShowBpmTime(uint8_t val) {
    m_controls[CTL_BUTTON_BPMTIME]->Show(val, this);
}

void OJack::ControllerShowTeach(bool val) {
    m_controls[CTL_BUTTON_TEACH]->Show(val ? 1 : 0, this);
}

void OJack::ControllerShowMarker(uint8_t val) {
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

void OJack::ControllerShowCycle(bool val) {
    if (val) {
        m_controls[CTL_BUTTON_CYCLE]->LedOn(this);
        ControllerShowPlayState(E_TRANSPORT_STATE::PLAY);
        return;
    }
    m_controls[CTL_BUTTON_CYCLE]->LedOff(this);
    ControllerShowPlayState(E_TRANSPORT_STATE::STOP);

    m_controls[CTL_BUTTON_CYCLE]->Show(val ? 1 : 0, this);
}

void OJack::ControllerShowTeachMode(uint8_t val) {
        m_controls[CTL_BUTTON_F1]->Show(val, this);
}

void OJack::ControllerShowSelect(uint8_t val) {
    m_controls[CTL_BUTTON_SELECT]->Show(val, this);
}

void OJack::ControllerShowActive(bool val) {
    m_controls[CTL_BUTTON_F6]->Show(val ? 0x40 : 0x00, this);
}

void OJack::ControllerShowMaster(bool val) {
    m_controls[CTL_BUTTON_MASTER]->Show(val ? 1 : 0, this);
}

void OJack::ControllerShowMute(int val) {
    m_controls[CTL_BUTTON_MUTE]->Show(val , this);
}

void OJack::ControllerShowRec(bool val) {
    m_controls[CTL_BUTTON_REC]->Show(val ? 1 : 0, this);
}

void OJack::ControllerShowLCDName(std::string name, int color) {
    const char* s = name.c_str();

    uint8_t syext[] = {0xF0, 0x00, 0x20, 0x32, 0x41, 0x4C, 0x00, 0x04, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0xF7};

    ctl_command* c = &s_lcd_1;
    memcpy(syext + 8, s, std::min((size_t)14, strlen(s)));
    syext[7] = color;
    c->len = sizeof (syext);
    memcpy(c->buf, syext, 23);

    ctl_out.push(c);
}

void OJack::ControllerShowLevel(float f) {
    if (!m_fader_touched) {
        ctl_command* c = &s_level;
        c->buf[1] = 0x46;
        c->buf[2] = (127 * f);
        ctl_out.push(c);
    }
}

void OJack::ControllerClearMtc() {

    int i;
    ctl_command* sysex = &s_7seg;    
    for (i = 8; i >= 0; i--) {
        sysex->buf[16 - i] = 0;
    }
    ctl_out.push(sysex);    
}

void OJack::ControlerShowMtcComplete(uint8_t s) {

    int i;
    ctl_command* sysex = &s_7seg;
    
    uint8_t* tc = GetTimeDiggits();
    uint8_t highest = 0;
    for (int i = s; i < 8; i++) {
        uint8_t d = tc[i / 2];
        uint8_t e = (i & 1) ? d / 10 : d % 10;
        
        sysex->buf[16 - i] = Nibble2Seven[e];
        if (e) 
            highest = i;
    }
    for (i = 8; i > highest; i--) {
        sysex->buf[16 - i] = 0;
    }

    ctl_out.push(sysex);
}

void OJack::ControlerShowMtcQuarter(uint8_t q) {
    ctl_command* c0 = &s_mtc_quarter;
    c0->len = 2;
    c0->buf[0] = 0xd0;
    c0->buf[1] = q;
}

void OJack::ControllerShowScrub() {
    m_controls[CTL_BUTTON_SCRUB]->Show(m_scrub ? 1 : 0, this);
}

void OJack::ControllerShowWheelMode(bool val) {
    m_controls[CTL_BUTTON_CENTER]->Show(val ? 0x40 : 0x00, this);
}

void OJack::ControllerShowStepMode(int val) {
    switch(val) {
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

void OJack::ControllerCustom(uint8_t com, uint8_t a, uint8_t b) {
    
    
    
}

void OJack::LoopStart() {
    m_loop_state = true;
}

void OJack::LoopEnd() {
    m_loop_state = false;
}

bool OJack::GetLoopState() {
    return m_loop_state;
}

void OJack::SetLoopState(bool state) {
    m_loop_state = state;
}

void OJack::SetTimeMode(bool val) {
    m_time_mode = val;
}

bool OJack::GetTimeMode() {
    return m_time_mode;
}