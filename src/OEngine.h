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

#include <chrono>
#include <mutex>
#include <optional>
#include <queue>

#include "IOEngine.h"
#include "IOProject.h"
#include "ODAW.h"
#include "IOMixer.h"
#include "IOBackend.h"
#include "IOController.h"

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
    virtual void OnStepMode(int) {};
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
    virtual void OnRangeDialogUpdate(const range_dialog_update&) {}

    void RequestRangeSelection(int start, int end);
    void RequestRangeRename(int start, int end, std::string id);
    void RequestRangeDelete(int start, int end);
    void RequestRangeSort();
    void RequestRangeDialogOpen();
    
protected:
    OConfig m_config;

    IOProject* m_project = nullptr;
    ODAW* m_daw = nullptr;
    IOMixer* m_mixer = nullptr;
    IOBackend* m_backend = nullptr;
    IOController* m_controller = nullptr;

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
    void EngineRangeStore();
    void EngineRangePrev();
    void EngineRangeNext();
    void EngineRangeF4();
    void EngineRangeDelete();
    void ApplyRangeSelection(time_range* selected, bool showDialog, bool resetTimeout);
    void PublishRangeDialogUpdate(bool showDialog, bool resetTimeout);
    void UpdateRangeDisplay();
    void ProcessRangeDialogRequests();
    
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
    struct RangeDialogRequest {
        enum class Type {
            open,
            select,
            rename,
            remove,
            sort
        };

        Type type;
        int start;
        int end;
        std::string id;
    };

    OTimer m_jackTimer;
    std::optional<std::chrono::steady_clock::time_point> m_rangeDisplayDeadline;
    std::optional<std::chrono::steady_clock::time_point> m_rangeSelectionDeadline;
    std::mutex m_rangeDialogRequestsMutex;
    std::queue<RangeDialogRequest> m_rangeDialogRequests;
    
};

#endif /* OENGINE_H */

