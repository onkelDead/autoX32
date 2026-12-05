/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   IOBackend.h
 * Author: onkel
 *
 * Created on December 12, 2021, 9:23 AM
 */

#ifndef IOBACKEND_H
#define IOBACKEND_H

#include <map>
#include <queue>
#include <stdlib.h>
#include "IOJackHandler.h"
#include "OMidiMtc.h"
#include "OQueue.h"
#include "IOControl.h"

#define ONKEL_C_IN_PORT "Onkel Controller in"
#define ONKEL_C_IN_PORT_NAME "autoX32:Onkel Controller in"
#define ONKEL_C_OUT_PORT "Onkel Controller out"
#define ONKEL_C_OUT_PORT_NAME "autoX32:Onkel Controller out"

#define ONKEL_D_MMC_IN_PORT "Ardour MMC in"
#define ONKEL_D_MMC_IN_PORT_NAME "autoX32:Ardour MMC in"
#define ONKEL_D_MMC_OUT_PORT "Ardour MMC out"
#define ONKEL_D_MMC_OUT_PORT_NAME "autoX32:Ardour MMC out"
#define ONKEL_D_MTC_IN_PORT "Ardour MTC in"
#define ONKEL_D_MTC_IN_PORT_NAME "autoX32:Ardour MTC in"

#define CTL_COMMAND(a, b, c) ((a) << 16) + ((b) << 8) + (c)

// Used X-Touch buttons
#define CTL_BUTTON_KNOB         0x00
#define CTL_BUTTON_BPMTIME      0x01
#define CTL_BUTTON_MASTER       0x02
#define CTL_BUTTON_SELECT       0x03
#define CTL_BUTTON_MUTE         0x04
#define CTL_BUTTON_REC          0x06
#define CTL_BUTTON_F1           0x07
#define CTL_BUTTON_F2           0x08
#define CTL_BUTTON_F3           0x09
#define CTL_BUTTON_F4           0x0a
#define CTL_BUTTON_F5           0x0b
#define CTL_BUTTON_F6           0x0c
#define CTL_BUTTON_MARKER       0x0d
#define CTL_BUTTON_CYCLE        0x0f
#define CTL_BUTTON_DROP         0x10
#define CTL_BUTTON_CLICK        0x12

#define CTL_LCD_COLOR_WHITE     0x0f
#define CTL_BUTTON_START        0x14
#define CTL_BUTTON_END          0x15
#define CTL_BUTTON_STOP         0x16
#define CTL_BUTTON_PLAY         0x17
#define CTL_BUTTON_TEACH        0x18
#define CTL_BUTTON_FADER_PREV   0x19
#define CTL_BUTTON_FADER_NEXT   0x1a
#define CTL_BUTTON_SCRUB        0x1d
#define CTL_CURSOR_UP           0x1e
#define CTL_BUTTON_LEFT         0x1f
#define CTL_BUTTON_CENTER       0x20
#define CTL_BUTTON_RIGHT        0x21
#define CTL_CURSOR_DOWN         0x22
#define CTL_FADER_TOUCH         0x46
#define CTL_WHEEL_LEFT_RIGHT    0x58
#define CTL_GAIN                0x50
#define CTL_FADER_TOUCHED       0x6e

#define CTL_DOMAIN_BTN          0xb0

class IOBackend {
public:
    virtual ~IOBackend(){}

    virtual void SetConfig(OConfig*) = 0;

    virtual int Connect(IOJackHandler* wnd) = 0;
    virtual void Disconnect() = 0;
    
    virtual void ReconnectPorts() = 0;
    
    virtual OMidiMtc* GetMidiMtc() = 0; 
    virtual std::string GetTimeCode() = 0;
    virtual int GetFrame() = 0;


    virtual int ProcessMMCEvent(uint8_t* data, size_t len) = 0;
    virtual int ProcessMTCEvent(uint8_t* data) = 0;
    virtual int ProcessControllerEvent(uint8_t* data, size_t len) = 0;

    virtual void Notify(JACK_EVENT event) = 0;

    virtual void ControllerReset() = 0;
    
    virtual void ControllerShowPlayState(E_TRANSPORT_STATE val) = 0;
    virtual void ControllerShowPlay(uint8_t val) = 0;
    virtual void ControllerShowStop(uint8_t val) = 0;
    virtual void ControllerShowDrop(bool val) = 0;
    virtual void ControllerShowTeach(bool val) = 0;
    virtual void ControllerShowTeachMode(uint8_t) = 0;
    virtual void ControllerShowSelect(uint8_t) = 0;
    virtual void ControllerShowMaster(bool) = 0;
    virtual void ControllerShowMute(int) = 0;
    virtual void ControllerShowRec(bool) = 0;
    virtual void ControllerShowStepMode(int val) = 0;
    
    virtual void ControllerShowLCDName(std::string name, int color) = 0;
    virtual void ControllerShowLevel(float) = 0;
    
    virtual void ControllerShowBpmTime(uint8_t) = 0;
    
    virtual void ControllerClearMtc() = 0;
    virtual void ControlerShowMtcComplete(uint8_t) = 0;
    virtual void ControlerShowMtcQuarter(uint8_t) = 0;
    
    virtual void ControllerShowScrub() = 0;
    
    virtual void ControllerShowWheelMode(bool) = 0;
    virtual void ControllerShowActive(bool) = 0;
    virtual void ControllerCustom(uint8_t, uint8_t, uint8_t) = 0;
    
    virtual void ControllerShowMarker(uint8_t) = 0;
    virtual void ControllerShowCycle(bool) = 0;
    
    virtual void Play(bool) = 0;
    virtual void Stop(bool) = 0;
    
    virtual void Locate(int) = 0;

    virtual void SetFrame(int) = 0;

    virtual void QuarterFrame(uint8_t) = 0;
    
    virtual void LoopStart() = 0;
    virtual void LoopEnd() = 0;
    virtual bool GetLoopState() = 0;
    virtual void SetLoopState(bool) = 0;
    
    virtual void SetTimeMode(bool val) = 0;
    virtual bool GetTimeMode() = 0;
    
    OQueue<ctl_command*> ctl_out;

    OQueue<uint8_t> mmc_out;    
    
    uint8_t m_fader_val = 0;
    bool m_fader_touched = false;
    bool m_scrub = false;
    int m_shuffle_speed = 0;
    bool m_drop_mode = false;

    bool m_time_mode = false;
    
    virtual bool GetScrub() = 0;
    
    std::map<int, IOControl*> m_controls;

protected: 

};


#endif /* IOBACKEND_H */

