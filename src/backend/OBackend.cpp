/*
 Copyright 2020 Detlef Urban <onkel@paraair.de>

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

#include <iostream>
#include <time.h>
#include "IOBackend.h"

using namespace std;
static auto time_f6 = std::chrono::steady_clock::now();


#if false
int process_ctl_event(uint8_t* data, size_t len, IOBackend* backend) {
    if (len == 3) {
#ifdef LOG_CTRL_EVENTS        
        std::ios_base::fmtflags f( cout.flags() );  // save flags state
        cout << "process_ctl_event: c:" << hex << (int)data[0] << " b:" << hex << (int)data[1] << " v:" << hex << (int)data[2] << endl;
        cout.flags( f );  // restore flags state
#endif
        auto b = backend->m_buttons.find(data[1]);
        if (b != backend->m_buttons.end()) {

            b->second->Process(data, backend);

            return 1;
        }
        printf("uncaught 0x%02x 0x%02x 0x%02x\n", data[0], data[1], data[2]);
        return 0;
        if (data[0] == 0xb0) {
            switch (data[1]) {
                case CTL_BUTTON_BPMTIME:
                    if (data[2])
                        backend->Notify(CTL_BPMTIME);
                    break;
                // case CTL_BUTTON_PLAY: // PLAY
                //     if (data[2] == 0x7f) {
                //         backend->Notify(CTL_PLAY);
                //     }
                //     break;
                case CTL_BUTTON_STOP: // STOP
                    // if (data[2] == 0x7f) {
                    //     backend->Notify(CTL_STOP);
                    // }
                    // break;

                case CTL_BUTTON_TEACH: // Toggle teach
                    if (data[2] == 0x7f)
                        backend->Notify(CTL_TEACH_PRESS);
                    else
                        backend->Notify(CTL_TEACH_RELEASE);
                    break;
                case CTL_BUTTON_F1:
                    if (data[2]) {
                        backend->Notify(CTL_TEACH_MODE);
                    }
                    break;
                case CTL_BUTTON_F2:
                    if (data[2]) {
                        backend->Notify(CTL_STEP_MODE);
                    }
                    break;
                case CTL_BUTTON_F3:
                    if (data[2]) {
                        backend->Notify(CTL_CENTER_THIN);
                    }
                    break;
                case CTL_BUTTON_F4:
                    
                    break;
                case CTL_FADER_TOUCH:
                    if (backend->m_fader_touched) {
                        backend->m_fader_val = data[2];
                        backend->Notify(CTL_FADER);
                    }
                    break;
                // case CTL_BUTTON_F6:
                    // if (data[2]) {
                    //     time_f6 = std::chrono::steady_clock::now();
                    // }
                    // if (!data[2]) {
                    //     if (time_f6 + std::chrono::milliseconds(1000) < std::chrono::steady_clock::now())
                    //         backend->Notify(CTL_SHUTDOWN);
                    //     else
                    //         backend->Notify(CTL_SAVE);
                    // }
                    // break;
                case CTL_BUTTON_MARKER: //Marker
                    if (data[2])
                        backend->Notify(CTL_MARKER_PRESS);
                    else
                        backend->Notify(CTL_MARKER_RELEASE);
                    break;
                case CTL_BUTTON_CLICK:
                    if (data[2])
                        backend->Notify(CTL_CLICK);
                    break;
                case CTL_BUTTON_FADER_PREV:
                    if (data[2])
                        backend->Notify(CTL_FADER_PREV);
                    break;
                case CTL_BUTTON_FADER_NEXT:
                    if (data[2])
                        backend->Notify(CTL_FADER_NEXT);
                    break;
                case CTL_CURSOR_UP:
                    if (data[2])
                        backend->Notify(CTL_PREV_TRACK);
                    break;
                case CTL_CURSOR_DOWN:
                    if (data[2])
                        backend->Notify(CTL_NEXT_TRACK);
                    break;
                case CTL_BUTTON_CENTER:
                    if (data[2]) {
                        backend->Notify(CTL_WHEEL_MODE);
                    }
                    break;
                case CTL_BUTTON_START:
                    if (data[2]) {
                        backend->Notify(CTL_HOME);
                    }
                    break;
                case CTL_BUTTON_END:
                    if (data[2]) {
                        backend->Notify(CTL_END);
                    }
                    break;
                case CTL_BUTTON_CYCLE:
                    if (data[2]) {
                        backend->Notify(CTL_LOOP);
                    }
                    break;
                case CTL_BUTTON_MASTER:
                    if (data[2]) {
                        backend->Notify(CTL_TOGGLE_MASTER);
                    }
                    break;
                case CTL_BUTTON_SELECT:
                    if (data[2]) {
                        backend->Notify(CTL_UNSELECT);
                    }
                    break;
                case CTL_BUTTON_MUTE:
                    if (data[2] == 0x7f) {
                        backend->Notify(CTL_TOGGLE_MUTE);
                    }
                    break;
                case CTL_BUTTON_REC:
                    if (data[2] == 0x7f) {
                        backend->Notify(CTL_TOGGLE_REC);
                    }
                    break;
                case CTL_WHEEL_LEFT_RIGHT:
                    if (data[2] == 0x01) {
                        backend->Notify(CTL_WHEEL_LEFT);
                    }
                    if (data[2] == 0x41) {
                        backend->Notify(CTL_WHEEL_RIGHT);
                    }
                    break;
                case CTL_BUTTON_DROP:
                    if (data[2] == 0x7f) {
                        backend->Notify(CTL_DROP_TRACK);
                    }
                    break;
                case CTL_BUTTON_KNOB:
                    switch (data[2]) {
                        case 0x7f:
                            backend->Notify(CTL_KNOB);
                            break;
                    }
                case CTL_GAIN:
                    switch(data[2]) {
                        case 0x01:
                            backend->Notify(CTL_PREV_TRACK);
                            break;
                        case 0x41:
                            backend->Notify(CTL_NEXT_TRACK);
                            break;
                    }                            
                    break;
                case CTL_BUTTON_SCRUB:
                    backend->Notify(data[2] == 0 ? CTL_SCRUB_OFF : CTL_SCRUB_ON);
                    break;
                default:
                    printf("uncaught 0xb0 0x%02x 0x%02x\n", data[1], data[2]);
                    break;
            }
            return 1;
        }

        if (data[0] == 0x80) {
            switch (data[1]) {
                case 0x65:
                    backend->Notify(CTL_SCRUB_OFF);
                    break;
                case 0x5f:
                    backend->Notify(CTL_TEACH_RELEASE);
                    break;
                // case 0x6e:
                //     {
                //         backend->m_fader_touched = false;
                //         backend->Notify(CTL_TOUCH_RELEASE);                        
                //     }                    
                // break;
                default:
                    printf("uncaught 0x80 %02x\n", data[1]);
                    break;
            }
        }
        if (data[0] == 0x90) {
            switch(data[1]) {
                // case 0x6e:
                //     if (data[2]) {
                //         backend->m_fader_touched = true;
                //     }
                //     break;
                default:
                    printf("uncaught 0x90 %02x\n", data[1]);
                    break;                    
            }
        }
    }
    return 0;
}
#endif

