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
#include "OTouchButton.h"
#include "OTimedButton.h"
#include "OWheel.h"

#include <map>

class OJack : public IOBackend {
public:
    // OJack is a singlton
    static OJack* getInstance() {
        static OJack instance;
        return &instance;
    }

    virtual ~OJack() {};

    void Init();

    int Connect(IOJackHandler* wnd);
    void Disconnect();
    void ReconnectPorts();

    jack_port_t* RegisterPort(const char *port_name,
                                    const char *port_type,
                                    unsigned long flags,
                                    unsigned long buffer_size);

    int ProcessMMCEvent(uint8_t* data, size_t len);
    int ProcessMTCEvent(uint8_t* data);
    int ProcessControllerEvent(uint8_t* data, size_t size);
    
    void OnPortConnect(jack_port_id_t a, jack_port_id_t b, int connect);

    void Play(bool);
    void Stop(bool);
    void Locate(int);
    
    void ControllerReset();
    
    void ControllerShowPlayState(E_TRANSPORT_STATE val);
    void ControllerShowPlay(uint8_t val);
    void ControllerShowStop(uint8_t val);
    void ControllerShowDrop(bool val);
    void ControllerShowMaster(bool);
    void ControllerShowMute(int);
    void ControllerShowRec(bool);
    void ControllerShowTeach(bool val);
    void ControllerShowSelect(uint8_t val);        
    void ControllerShowTeachMode(uint8_t);
    void ControllerShowLCDName(std::string, int color);
    void ControllerShowLevel(float);
    void ControllerShowStepMode(int val);
    
    void ControllerClearMtc();
    void ControlerShowMtcComplete(uint8_t);
    void ControlerShowMtcQuarter(uint8_t);
    void ControllerShowScrub();
    void ControllerShowMarker(uint8_t);
    void ControllerShowCycle(bool val);
    
    void ControllerShowWheelMode(bool);
    
    void ControllerCustom(uint8_t c, uint8_t a, uint8_t b);
    void ControllerShowActive(bool);
    
    void ControllerShowBpmTime(uint8_t val);
    
    OMidiMtc* GetMidiMtc() { return &m_midi_mtc; }
    
    int GetFrame();
    void SetFrame(int);
    void QuarterFrame(uint8_t);
    
    std::string GetTimeCode();
    uint8_t* GetTimeDiggits();
    
    void LoopStart();
    void LoopEnd();
    bool GetLoopState();
    void SetLoopState(bool);
    
    void SetTimeMode(bool val);
    bool GetTimeMode();
    
    bool GetScrub() { return m_scrub; }

    jack_client_t *m_jack_client = nullptr;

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
        Init();
    }
    OConfig *m_config;


private:
    //OJack(OConfig* config);

    bool m_loop_state = false;
    bool m_drop_button_down = false;
    bool m_drop_range_chord = false;
    bool m_f4_button_down = false;
    bool m_f4_started_while_drop_down = false;

    OMidiMtc m_midi_mtc;

    
};


#endif /* SRC_OJACK_H_ */
