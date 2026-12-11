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

#ifndef SRC_OJACK_H_
#define SRC_OJACK_H_

#include <jack/jack.h>
#include <jack/midiport.h>

#include "OTypes.h"
#include "IOBackend.h"
#include "IOJackHandler.h"
#include "OConfig.h"
#include "OController.h"
#include "OQueue.h"
#include "OJackInput.h"
#include "OJackOutput.h"

#include <memory>

class OJack : public IOBackend {
public:
    // OJack is a singlton
    static OJack* getInstance() {
        static OJack instance;
        return &instance;
    }

    virtual ~OJack() = default;

    int Connect(IOJackHandler* wnd);
    void Disconnect();
    void ReconnectPorts();
    IOController* GetController() override { return m_controller.get(); }
    void ProcessMmcInput(jack_nframes_t frame_count) {
        if (m_mmc_input) {
            m_mmc_input->Process(frame_count);
        }
    }
    void ProcessMtcInput(jack_nframes_t frame_count) {
        if (m_mtc_input) {
            m_mtc_input->Process(frame_count);
        }
    }
    void ProcessCtlInput(jack_nframes_t frame_count) {
        if (m_ctl_input) {
            m_ctl_input->Process(frame_count);
        }
    }

    int ProcessMMCEvent(const uint8_t* data, size_t len);
    int ProcessMTCEvent(const uint8_t* data, size_t len);
    
    void OnPortConnect(jack_port_id_t a, jack_port_id_t b, int connect);

    void Play(bool);
    void Stop(bool);
    void Locate(int);
    
    OMidiMtc* GetMidiMtc() { return m_midi_mtc.get(); }
    
    int GetFrame();
    void SetFrame(int);
    void QuarterFrame(uint8_t);
    
    std::string GetTimeCode();
    
    jack_client_t *m_jack_client = nullptr;
    OQueue<uint8_t> mmc_out;

    std::string m_timecode;

    void Notify(JACK_EVENT event);

    IOJackHandler* m_parent = nullptr;
    
    bool m_reconnect_mtc_out = true;
    bool m_reconnect_mmc_out = true;
    bool m_reconnect_mmc_in = true;
    bool m_reconnect_ctl_out = false;
    bool m_reconnect_ctl_in = false;

    void SetConfig(OConfig* config) {
        m_config = config;
    }
    OConfig *m_config;



    OJackOutput* GetMmcOutput() { return m_mmc_output.get(); }
    OJackOutput* GetCtlOutput() { return m_ctl_output.get(); }

private:
    //OJack(OConfig* config);

    std::unique_ptr<OMidiMtc> m_midi_mtc = std::make_unique<OMidiMtc>();
    std::unique_ptr<OController> m_controller = std::make_unique<OController>();
    std::unique_ptr<OJackInput> m_mmc_input;
    std::unique_ptr<OJackInput> m_mtc_input;
    std::unique_ptr<OJackInput> m_ctl_input;
    std::unique_ptr<OJackOutput> m_mmc_output;
    std::unique_ptr<OJackOutput> m_ctl_output;
    
};


#endif /* SRC_OJACK_H_ */
