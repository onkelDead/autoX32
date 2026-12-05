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

#include "IOJackHandler.h"
#include "OMidiMtc.h"
#include "IOController.h"

class IOBackend {
public:
    virtual ~IOBackend(){}

    virtual void SetConfig(OConfig*) = 0;

    virtual int Connect(IOJackHandler* wnd) = 0;
    virtual void Disconnect() = 0;
    
    virtual void ReconnectPorts() = 0;
    virtual IOController* GetController() = 0;
    
    virtual OMidiMtc* GetMidiMtc() = 0; 
    virtual std::string GetTimeCode() = 0;
    virtual int GetFrame() = 0;


    virtual int ProcessMMCEvent(uint8_t* data, size_t len) = 0;
    virtual int ProcessMTCEvent(uint8_t* data) = 0;

    virtual void Notify(JACK_EVENT event) = 0;
    
    virtual void Play(bool) = 0;
    virtual void Stop(bool) = 0;
    
    virtual void Locate(int) = 0;

    virtual void SetFrame(int) = 0;

    virtual void QuarterFrame(uint8_t) = 0;
    
    virtual void LoopStart() = 0;
    virtual void LoopEnd() = 0;
    virtual bool GetLoopState() = 0;
    virtual void SetLoopState(bool) = 0;
    
protected: 

};


#endif /* IOBACKEND_H */

