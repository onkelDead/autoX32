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

#include "OJack.h"
#include <queue>
#include <iostream>

namespace {

constexpr char ONKEL_C_IN_PORT[] = "Onkel Controller in";
constexpr char ONKEL_C_IN_PORT_NAME[] = "autoX32:Onkel Controller in";
constexpr char ONKEL_C_OUT_PORT[] = "Onkel Controller out";
constexpr char ONKEL_C_OUT_PORT_NAME[] = "autoX32:Onkel Controller out";

constexpr char ONKEL_D_MMC_IN_PORT[] = "Ardour MMC in";
constexpr char ONKEL_D_MMC_IN_PORT_NAME[] = "autoX32:Ardour MMC in";
constexpr char ONKEL_D_MMC_OUT_PORT[] = "Ardour MMC out";
constexpr char ONKEL_D_MMC_OUT_PORT_NAME[] = "autoX32:Ardour MMC out";
constexpr char ONKEL_D_MTC_IN_PORT[] = "Ardour MTC in";
constexpr char ONKEL_D_MTC_IN_PORT_NAME[] = "autoX32:Ardour MTC in";

}

jack_port_t *mmc_in_port;
jack_port_t *mmc_out_port;
jack_port_t *mtc_port;
jack_port_t *ctl_in_port;
jack_port_t *ctl_out_port;


static bool doLocate = false;
static bool locatePending = false;
static bool mtcComplete = false;
static jack_midi_data_t locate[] = {0xf0, 0x7f, 0x7f, 0x06, 0x44, 0x06, 0x01, 0, 0, 0, 0, 0, 0xf7};


static int process(jack_nframes_t nframes, void *arg) {

    OJack* jack = (OJack*) arg;
    IOController* controller = jack->GetController();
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
    else 
    {
        mmc_out_port_buf = jack_port_get_buffer(mmc_out_port, nframes);
        jack_midi_clear_buffer(mmc_out_port_buf);        
    }


    if (locatePending) {
        locatePending = false;

        mmc_out_port_buf = jack_port_get_buffer(mmc_out_port, nframes);
        jack_midi_clear_buffer(mmc_out_port_buf);
    }

    if (doLocate) {
        mmc_out_port_buf = jack_port_get_buffer(mmc_out_port, nframes);
        jack_midi_clear_buffer(mmc_out_port_buf);

        unsigned char *buffer = jack_midi_event_reserve(mmc_out_port_buf, 0, sizeof (locate));
        memcpy(buffer, locate, sizeof (locate));
        doLocate = false;
        locatePending = true;
    }

    ctl_out_port_buf = jack_port_get_buffer(ctl_out_port, nframes);
    jack_midi_clear_buffer(ctl_out_port_buf);
    OQueue<ctl_command*>& controller_output = controller->GetOutputQueue();
    while (!controller_output.empty()) {
        ctl_command* c;
        controller_output.front_pop(&c);

        unsigned char *buffer = jack_midi_event_reserve(ctl_out_port_buf, 0, c->len);
        for (int i = 0; i < c->len; i++) {
            buffer[i] = c->buf[i];
        }
    }

    ctl_in_port_buf = jack_port_get_buffer(ctl_in_port, nframes);
    event_count = jack_midi_get_event_count(ctl_in_port_buf);
    for (i = 0; i < event_count; i++) {
        jack_midi_event_get(&in_event, ctl_in_port_buf, i);
        controller->ProcessControllerEvent(in_event.buffer, in_event.size);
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

int OJack::Connect(IOJackHandler* wnd) {
    int errcode;
    
    m_parent = wnd;
    m_controller->SetEventHandler(wnd);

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
        if (locatePending) {
            mtcComplete = true;
            locatePending = false;
        }
    }
    return 1;
}

void OJack::Play(bool mmc) {
    if (mmc)
        mmc_out.push(0x03);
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
    m_controller->ControlerShowMtcComplete(s, m_midi_mtc.diggit);
}

void OJack::Notify(JACK_EVENT event) {
    m_parent->notify_jack(event);
}

std::string OJack::GetTimeCode() {
    return m_midi_mtc.GetTimeCode();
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
