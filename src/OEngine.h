/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   OEngine.h
 * Author: onkel
 *
 * Created on June 11, 2022, 12:25 PM
 */

#ifndef OENGINE_H
#define OENGINE_H

#include "IOEngine.h"
#include "IOProject.h"
#include "ODAW.h"
#include "IOMixer.h"
#include "IOBackend.h"

class OEngine : public IOEngine, public IOTimerEvent, public IODawHandler, public IOMessageHandler, public IOJackHandler {
public:
    OEngine();
    OEngine(const OEngine& orig);
    virtual ~OEngine();
    
    int InitDaw(IODawHandler*);
    int InitMixer(IOMessageHandler*);
    int InitBackend(IOJackHandler*);

    int LoadProject(std::string location) {
        m_newLocation = location;
        return 0;
    }

    std::string m_newLocation;

    void OnTimer(void*);
    
    void OnDawEvent();
    void notify_daw(DAW_PATH path) {
        my_dawqueue.push(path);
        OnDawEvent();
    };        
    void OnMixerEvent();
    
    void OnJackEvent();

    virtual void notify_jack(JACK_EVENT jack_event) {
        m_jackqueue.push(jack_event);
    }    
    
    int NewMessageCallback(IOscMessage*);
    int UpdateMessageCallback(IOscMessage*);
    void ProcessSelectMessage(int);    
    
    virtual void OnDawReply() {};
    virtual void OnProjectLoad() {};
    virtual void OnProjectClose() {};
    virtual void OnTrackUpdate(IOTrackStore*) {}
    virtual void OnTrackNew(IOTrackStore*) {}
    virtual void OnLocate(bool) {}
    virtual void OnPlay() {}
    virtual void OnStop() {}
    virtual void OnTeach(bool) {}
    virtual void OnUnselectTrack() {}
    virtual void OnSelectTrack() {}
    virtual void OnTrackRec() {}
    virtual void OnMarkerStart() {}
    virtual void OnMarkerEnd() {}
    virtual void OnDropTrack() {}
    virtual void OnCenterThin() {}
    virtual void OnZoomIn() {};
    virtual void OnZoomOut() {};
    virtual void OnZoomLeft() {};
    virtual void OnZoomRight() {};
    
protected:
    OConfig m_config;

    IOProject* m_project = nullptr;
    ODAW* m_daw = nullptr;
    IOMixer* m_mixer = nullptr;
    IOBackend* m_backend = nullptr;

    OQueue<JACK_EVENT> m_jackqueue;
    OQueue<IOscMessage*> my_messagequeue;
    
    void StartEngine(IOTimerEvent*);
    void StopEngine();
    
    void SelectTrack(std::string, bool);
    void UnselectTrack(); 
    
    void EngineBpmTime();
    
    bool UpdatePos(int current_time, bool seek);
    bool PlayTrackEntry(IOTrackStore* trackstore, track_entry* entry);

    void EngineLocate(bool complete);
    void EnginePlay(bool mmc);
    void EngineStop(bool mmc);
    void EngineCycle();
    void EngineHome();
    void EngineEnd();
    void EngineTeach(bool);
    void EngineTeachMode();
    void EngineToggleMute();
    void EngineToggleMaster();
    void EngineToggleTrackMute();
    void EngineToggleTrackRecord();
    
    void EngineMarker(bool);
    
    void EngineFader();
    
    void EngineFaderNext();
    void EngineFaderPrev();

    void EngineSelectNextTrack();
    void EngineSelectPrevTrack();    
    void EngineUnselectTrack();
    
    void EngineDropMode();
    bool EngineDropTrack();
    
    void EngineClick();
    
    void EngineStepMode();
    void EngineWheelLeft();
    void EngineWheelRight();
    void EngineWheelMode();
    
    void EngineCenterThin();
    
    void EngineZoomIn();
    void EngineZoomOut();
    void EngineZoomLeft();
    void EngineZoomRight();
    
    
protected:
    bool m_playing = false;
    
    bool m_cycle = false;
    bool m_marker = false;
    bool m_record = false;
    bool m_master = false;
    bool m_mute = false;
    bool m_forceUpdate = false;

    std::string m_session;

    OQueue<DAW_PATH> my_dawqueue;
    
    std::atomic<bool> m_active = false;
    
    
private:
    OTimer m_jackTimer;
    
};

#endif /* OENGINE_H */

