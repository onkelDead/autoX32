/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */

/* 
 * File:   OEngine.cpp
 * Author: onkel
 * 
 * Created on June 11, 2022, 12:25 PM
 */

#include <regex>

#include <string.h>

#include "OProject.h"
#include "OEngine.h"
#include "OX32.h"
#include "OJack.h"

OEngine::OEngine() {
    m_mixer = new OX32();
    m_project = new OProject();
    m_daw = new ODAW();
    m_backend = new OJack(&m_config);

    m_project->SetMixer(m_mixer);
 
}

OEngine::OEngine(const OEngine& orig) {
}

OEngine::~OEngine() {
    if (m_backend) {
        if (m_jackTimer.isRunning()) {
            StopEngine();
        }
        m_backend->Disconnect();
        delete m_backend;
        m_backend = nullptr;
    }
    if (m_daw) {
        m_daw->Disconnect();
        delete m_daw;
        m_daw = nullptr;
    }
    if (m_mixer) {
        m_mixer->Disconnect();
        delete m_mixer;
        m_mixer = nullptr;
    }
    if (m_project) {
        m_project->Close();
        delete m_project;
        m_project = nullptr;
    }
}

int OEngine::InitDaw(IODawHandler* dawHandler) {
    std::cout << "Initialize DAW..." << std::endl;
    
    std::string ardourOscHost = m_config.get_string(SETTINGS_DAW_HOST);
    std::string ardourOscPort = m_config.get_string(SETTINGS_DAW_PORT);
    std::string ardourResponsePort = m_config.get_string(SETTINGS_DAW__REPLAY_PORT);
    
    if (m_daw->Connect(
            ardourOscHost.c_str(), 
            ardourOscPort.c_str(), 
            ardourResponsePort.c_str(), 
            dawHandler)) {
        std::cerr << 
                "autoX32_service ERROR: unable to connect to mixer at address " << 
                m_config.get_string(SETTINGS_MIXER_HOST) << std::endl;
        delete m_daw;
        return 1;
    }    
    std::cout << "DAW initialized." << std::endl;
    return 0;
}

int OEngine::InitMixer(IOMessageHandler* msgHandler) {
    std::cout << "Initialize Mixer..." << std::endl;

    if (m_mixer->Connect(m_config.get_string(SETTINGS_MIXER_HOST))) {
        std::cerr << "autoX32_service ERROR: unable to connect to mixer at address " << m_config.get_string(SETTINGS_MIXER_HOST) << std::endl;
        delete m_mixer;
        m_mixer = nullptr;
        return 1;
    }
    m_mixer->SetMessageHandler(this);
    
    std::cout << "Mixer initialized" << std::endl;
    return 0;
}

int OEngine::InitBackend(IOJackHandler* jackHandler) {
    std::cout << "Initialize Backend..." << std::endl;

    if (m_backend->Connect(jackHandler)) {
        std::cerr << "autoX32_service ERROR: unable to initialize jack client" << std::endl;
        delete m_backend;
        m_backend = 0;
        return 1;
    }

    m_backend->ControllerReset();
    m_backend->ControllerShowPlayState(E_TRANSPORT_STATE::STOP);
    
    std::cout << "Backend initialized" << std::endl;
    return 0;
}

void OEngine::StartEngine(IOTimerEvent* handler) {
    
    m_backend->ReconnectPorts();
    
    m_daw->StartSessionMonitor();

    m_mixer->Start();

    

    m_jackTimer.setInterval(3000);
    m_jackTimer.SetUserData(&m_jackTimer);
    m_jackTimer.setFunc(handler);
    m_jackTimer.start();    
}

void OEngine::StopEngine() {
    while (!m_jackqueue.empty());
    m_jackTimer.stop();    
    m_daw->StopSessionMonitor();
    
}

void OEngine::OnTimer(void* user_data)  {
    //m_backend->ReconnectPorts();
    OnMixerEvent();
    OnJackEvent();
}

void OEngine::OnDawEvent() {
    while (!my_dawqueue.empty()) {
        DAW_PATH c;
        my_dawqueue.front_pop(&c);
        switch (c) {
            case DAW_PATH::reply:
                m_project->SetMaxFrames(m_daw->GetMaxFrames());
                m_project->GetTimeRange()->m_loopend = m_daw->GetMaxFrames();
                m_session = m_daw->GetSessionName();
                std::cout << "OService::OnDawEvent session name " << m_session << std::endl;
                OnDawReply();
                break;
            case DAW_PATH::samples:
                if (m_backend) {
                    m_backend->SetFrame(m_daw->GetSample() / 400);
                    EngineLocate(false);
                }
                break;
            case DAW_PATH::session:
                m_mixer->PauseCallbackHandler(true);
                std::cout << "OService: Load session " << m_daw->GetProjectFile() << std::endl;
                
                OnProjectClose();
                if (!m_project->Load(m_project->GetLocation())) {
                    std::map<std::string, IOTrackStore*> tracks = m_project->GetTracks();
                    for (std::map<std::string, IOTrackStore*>::iterator it = tracks.begin(); it != tracks.end(); ++it) {
                        IOTrackStore* ts = it->second;
                        ts->GetMessage()->SetTrackstore(ts);
                        ts->SetName(m_mixer->GetCachedMessage(ts->GetConfigRequestName())->GetVal(0)->GetString());
                        ts->SetColor_index(m_mixer->GetCachedMessage(ts->GetConfigRequestColor())->GetVal(0)->GetInteger());
                    }
                    m_daw->SetRange(m_project->GetTimeRange()->m_loopstart, m_project->GetTimeRange()->m_loopend);
                }
                else {
                    std::cout << "OService: no session " << m_daw->GetProjectFile() <<  ", -> created." << std::endl;
                    //m_daw->SetLocation("/home/onkel");
                    m_mixer->ReadAll();
                    m_project->Save();
                }
                m_mixer->PauseCallbackHandler(false);
                OnProjectLoad();
                break;
            default:
                break;
        }
    }
}

void OEngine::OnMixerEvent() {
    while (!my_messagequeue.empty()) {
        IOscMessage *msg;
        my_messagequeue.front_pop(&msg);

        IOTrackStore* trackstore = msg->GetTrackstore();
        if (trackstore) {
            
            if (m_project->GetTeachActive()) {
                trackstore->SetRecording(true);
            }
            
            int upd = 0;
            if ((upd = trackstore->ProcessMsg(msg, m_backend->GetFrame()))) {
                OnTrackUpdate(trackstore);
            }
        
            if (trackstore == m_project->GetTrackSelected()) {
                switch(upd) {
                    case 1:
                        if (trackstore->IsRecording())
                            m_backend->ControllerShowLevel(msg->GetVal(0)->GetFloat());
                        break;
                    case 2:
                    case 3:
                        m_backend->ControllerShowLCDName(trackstore->GetName(), trackstore->GetColor_index());
                        break;
                }
            }
        }
        else {
            if (m_project->GetTeachActive()) { // I'm configured for teach-in, so create new track and trackview v
                if (std::regex_match (msg->GetPath(), std::regex(m_config.get_string(SETTINGS_TRACK_FILTER)) )) {
                    std::cout << "OService::OnMessageEvent new track " << msg->GetPath() << std::endl;
                    IOTrackStore *trackstore = m_project->NewTrack(msg);
                    msg->SetTrackstore(trackstore);    
                    trackstore->SetPlaying(m_playing);
                    trackstore->SetRecording(m_record);
                    SelectTrack(msg->GetPath(), true);
                    OnTrackNew(trackstore);
                }
            }
        }
    }
}

int OEngine::NewMessageCallback(IOscMessage* msg) {
    my_messagequeue.push(msg);
    return 0;
}

int OEngine::UpdateMessageCallback(IOscMessage* msg) {
    my_messagequeue.push(msg);
    return 0;
}

void OEngine::ProcessSelectMessage(int idx) {
    char path[32];
    
    sprintf(path, "/ch/%02d/mix/fader", idx + 1);

    SelectTrack(path, true);
    return;
}

void OEngine::OnJackEvent() {
    if (m_jackqueue.empty()) return;
    
#ifdef PERF_ONJACKEVENT    
    auto start = std::chrono::steady_clock::now();
#endif    
    IOTrackStore* pSelectedTrack = m_project->GetTrackSelected();
    JACK_EVENT event;
    while (!m_jackqueue.empty()) {
        m_jackqueue.front_pop(&event);
        switch (event) {
            case CTL_SHUTDOWN:
                m_active = false;
                break;
            case CTL_SAVE:
                m_project->Save();
                break;
            case MTC_QUARTER_FRAME:
            case MTC_COMPLETE:
                EngineLocate(event);
                break;
            case MMC_PLAY:
                EnginePlay(false);
                break;
            case CTL_BPMTIME:
                EngineBpmTime();
                break;
            case CTL_PLAY:
                if (m_playing) {
                    EngineStop(true);
                }
                else {
                    EnginePlay(true);
                }
                break;
            case CTL_STOP:
                EngineStop(true);
                break;
            case MMC_STOP:
                EngineStop(false);
                break;
            case MMC_RESET:
                m_daw->ShortMessage("/refresh");
                m_daw->ShortMessage("/strip/list");
                break;
            case CTL_TEACH_PRESS:
                EngineTeach(true);
                break;
            case CTL_TEACH_RELEASE:
                EngineTeach(false);
                break;
            case CTL_FADER:
                EngineFader();
                break;
            case CTL_TOUCH:
                m_backend->m_fader_touched = true;
                break;
            case CTL_TOUCH_RELEASE:
                m_backend->m_fader_touched = false;
                if (pSelectedTrack != nullptr && pSelectedTrack->IsRecording()) {
//                    pSelectedTrack->SetRecording(false);
//                    m_backend->ControllerShowRec(false);
                    EngineToggleTrackRecord();
                }
                break;
            case CTL_TEACH_MODE:
                EngineTeachMode();
                break;
            case CTL_HOME:
                EngineHome();
                break;
            case CTL_END:
                EngineEnd();
                break;
            case CTL_NEXT_TRACK:
                EngineSelectNextTrack();
                break;
            case CTL_PREV_TRACK:
                EngineSelectPrevTrack();
                break;
            case CTL_UNSELECT:
                EngineUnselectTrack();
                break;
            case CTL_DROP_TRACK:
                EngineDropMode();
                break;
            case CTL_KNOB:
                EngineDropTrack();
                break;
            case CTL_TOGGLE_MASTER:
                EngineToggleMaster();
                break;
            case CTL_TOGGLE_MUTE:
                EngineToggleTrackMute();
                break;
            case CTL_TOGGLE_REC:
                EngineToggleTrackRecord();
                break;
            case CTL_SCRUB_ON:
                m_backend->m_scrub = true;
                m_backend->ControllerShowScrub();
                break;
            case CTL_SCRUB_OFF:
                m_backend->m_scrub = false;
                m_backend->ControllerShowScrub();
                break;
            case CTL_STEP_MODE:
                EngineStepMode();
                break;
            case CTL_WHEEL_LEFT:
                EngineWheelLeft();
                break;
            case CTL_WHEEL_RIGHT:
                EngineWheelRight();
                break;
            case CTL_WHEEL_MODE:
                EngineWheelMode();
                break;
            case CTL_MARKER_PRESS:
                EngineMarker(true);
                break;
            case CTL_MARKER_STORE:
                //EngineMarkerStore();
                break;
            case CTL_CLICK:
                EngineClick();
                break;
            case CTL_LOOP_START:
                std::cout << "SetRange start " << m_project->GetTimeRange()->m_loopstart << std::endl;
                break;
            case CTL_LOOP_END:
          
                std::cout << "SetRange end " << m_project->GetTimeRange()->m_loopend << std::endl;
                break;
                
            case CTL_LOOP:
                EngineCycle();
                break;
            default:
                std::cout << "uncaught jack event id:" << event << std::endl;
                break;
            case CTL_CENTER_THIN:
                EngineCenterThin();
                break;
            case CTL_FADER_NEXT:
                EngineFaderNext();
                break;
            case CTL_FADER_PREV:
                EngineFaderPrev();
                break;
        }
    }
#ifdef PERF_ONJACKEVENT    
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    std::cout << "OEngine::OnJackEvent::Time " << event << " difference = " << duration << "[µs]" << std::endl;        
#endif
}

void OEngine::SelectTrack(std::string path, bool selected) {
    UnselectTrack();
    if (selected) {
        IOTrackStore* sts = m_project->SelectTrack(path);
        if (sts) {
            std::cout << "Select track path '" << sts->GetPath() << "'" << std::endl;
            m_backend->ControllerShowLevel(sts->GetPlayhead()->val.f);
            m_backend->ControllerShowLCDName(sts->GetName(), sts->GetColor_index());
            m_backend->ControllerShowSelect(true);
            m_backend->ControllerShowMute(sts->IsMuted());
            m_backend->ControllerShowRec(sts->IsRecording());
            if (path.starts_with("/ch")) {
                char idx[4] = {0, };
                memcpy(idx, path.data()+4, 2);
                m_mixer->SendInt("/-stat/selidx", atoi (idx)-1);
            }
        }
        OnSelectTrack();
    } else {
        
        m_backend->ControllerShowLCDName("", 0);
        m_backend->ControllerShowSelect(false);
        m_backend->ControllerShowMute(m_mute ? 2 : 0);
        m_backend->ControllerShowRec(false);
        m_backend->ControllerShowLevel(0.0);
    }
}

void OEngine::UnselectTrack() {
    IOTrackStore* sts = m_project->GetTrackSelected();
    
    if (!sts) return;
    
    std::string path = sts->GetPath();
    m_project->UnselectTrack();
    m_backend->ControllerShowLCDName("", 0);
    m_backend->ControllerShowSelect(false);
    m_backend->ControllerShowMute(m_mute ? 2 : 0);
    m_backend->ControllerShowRec(false);
    m_backend->ControllerShowLevel(0.0);
    if (m_backend->m_drop_mode) {
        m_backend->ControllerShowDrop(false);
        m_backend->m_drop_mode = false;
    }
}

void OEngine::EngineBpmTime() {
    m_backend->SetTimeMode(!m_backend->GetTimeMode());
    m_backend->ControllerShowBpmTime(m_backend->GetTimeMode());
}

void OEngine::EngineLocate(bool partial) {
    bool sc = false;
    if (partial) {
        sc = UpdatePos(m_backend->GetFrame(), false);
    } else {
        sc = UpdatePos(m_backend->GetFrame(), true);
        m_backend->ControlerShowMtcComplete(0);
    }
    if (sc) {
        m_backend->ControllerShowLevel(m_project->GetTrackSelected()->GetPlayhead()->val.f);
    }    
    OnLocate(partial);
}

bool OEngine::UpdatePos(int current_time, bool seek) {
    bool ret = false;

#ifdef PERF_OProjectUpdatePos
    auto start = std::chrono::steady_clock::now();
#endif
    std::map<std::string, IOTrackStore*> tracks = m_project->GetTracks();
    for (std::map<std::string, IOTrackStore*>::iterator it = tracks.begin(); it != tracks.end(); ++it) {
        IOTrackStore* ts = it->second;
        ts->ForceUpdate(m_forceUpdate);
        track_entry* e = ts->UpdatePos(current_time, seek);
        if (e) {
            ret |= PlayTrackEntry(ts, e) && ts == m_project->GetTrackSelected();
        }
    }   
    
#ifdef PERF_OProjectUpdatePos
    auto end = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    std::cout << "OProject::UpdatePos::Time " << seek << " difference = " << duration << "[µs]" << std::endl;    
#endif
   
    return ret;
}

bool OEngine::PlayTrackEntry(IOTrackStore* trackstore, track_entry* entry) {
    if (m_mute || entry == nullptr || trackstore == nullptr || trackstore->IsMuted())
        return false;
    IOscMessage* cmd = trackstore->GetMessage();
    switch (cmd->GetTypes()[0]) {
        case 'f':
            m_mixer->SendFloat(cmd->GetPath(), entry->val.f);
            break;
        case 'i':
            m_mixer->SendInt(cmd->GetPath(), entry->val.i);
            break;
        case 's':
            m_mixer->SendString(cmd->GetPath(), &entry->val.s);
            break;            
    }
    return true;    
}

void OEngine::EnginePlay(bool mmc) {
    m_playing = true;
    m_backend->Play(mmc);
    m_project->SetPlaying(m_playing);
    OnPlay();
}

void OEngine::EngineStop(bool mmc) {
    m_playing = false;
    m_backend->Stop(mmc);
    m_project->SetPlaying(m_playing); 
    m_project->StopRecord();
   
    if (m_project->GetTrackSelected()) m_backend->ControllerShowRec(false);
    if (m_cycle) {
        m_cycle = false;
        m_backend->ControllerShowCycle(false);
    }
    OnStop();
}

void OEngine::EngineTeach(bool pressed) {
    if (pressed) {
        if (m_project->GetLockTeach()) {
            m_project->ToggleTeachActive();
        } else {
            m_project->SetTeachActive(true);
        }
    }
    else {
        if (!m_project->GetLockTeach()) {
            m_project->SetTeachActive(false);
        }
    }
    if (!m_project->GetTeachActive()) {
        m_project->StopRecord();
    }
    m_backend->ControllerShowTeach(m_project->GetTeachActive());
    OnTeach(m_project->GetLockTeach());
}

void OEngine::EngineTeachMode() {
    m_project->ToggleLockTeach();
    m_backend->ControllerShowTeachMode(m_project->GetLockTeach());
    if (!m_project->GetLockTeach()) {
        EngineTeach(true);
        m_project->SetTeachActive(false);
        m_project->StopRecord();
        m_backend->ControllerShowTeach(m_project->GetLockTeach());
    }    
}

void OEngine::EngineHome() {
    daw_range* range = m_project->GetTimeRange();

    if (!m_marker) {
        m_backend->Locate(range->m_loopstart);
    }
    else {

        range->m_loopstart = m_backend->GetFrame();
        // avoid negative range (start > end)
        if (range->m_loopstart > range->m_loopend) {
            range->m_loopend = range->m_loopstart;
        }
        range->m_dirty = true;    
        m_daw->SetRange(range->m_loopstart, range->m_loopend);          
        m_marker = false;
        m_backend->ControllerShowMarker(false);
        OnMarkerStart();
    }
}

void OEngine::EngineEnd() {
    daw_range* range = m_project->GetTimeRange();

    if (!m_marker)
        m_backend->Locate(range->m_loopend);
    else {
        range->m_loopend = m_backend->GetFrame();
        // avoid negative range (end < start)
        if (range->m_loopend < range->m_loopstart) {
            range->m_loopstart = range->m_loopend;
        }
        range->m_dirty = true;    
        m_daw->SetRange(range->m_loopstart, range->m_loopend);              
        m_marker = false;
        m_backend->ControllerShowMarker(false);
        OnMarkerEnd();
    }
}

void OEngine::EngineSelectNextTrack() {
    SelectTrack(m_project->GetNextTrackPath(), true);
}

void OEngine::EngineSelectPrevTrack() {
    SelectTrack(m_project->GetPrevTrackPath(), true);
}



void OEngine::EngineToggleMaster() {
    m_master =  !m_master;
    m_backend->ControllerShowMaster(m_master);
}

void OEngine::EngineToggleMute() {
    m_forceUpdate = m_mute;
    m_mute = !m_mute;
    m_backend->ControllerShowMute(m_mute ? 2 : 0);
}

void OEngine::EngineToggleTrackMute() {
    if (m_project->GetTrackSelected() == nullptr) {
        EngineToggleMute();
        return;
    }

    bool isMuted = m_project->GetTrackSelected()->IsMuted();
    m_project->GetTrackSelected()->SetMuted(!isMuted);
    m_backend->ControllerShowMute(!isMuted);
}

void OEngine::EngineToggleTrackRecord() {
    if (m_project->GetTrackSelected() == nullptr)
        return;
    
    bool isRec = m_project->GetTrackSelected()->IsRecording();
    m_project->GetTrackSelected()->SetRecording(!isRec);
    m_backend->ControllerShowRec(!isRec);
    OnTrackRec();
}

void OEngine::EngineUnselectTrack() {
    UnselectTrack();
    OnUnselectTrack();
}

void OEngine::EngineFader() {
    IOTrackStore* pSelectedTrack = m_project->GetTrackSelected();
    if (pSelectedTrack) {
        if (m_project->GetTeachActive() && !pSelectedTrack->IsRecording()) {
            pSelectedTrack->SetRecording(true);
        }                    
        IOscMessage* msg = pSelectedTrack->GetMessage();
        msg->GetVal(0)->SetFloat((float) m_backend->m_fader_val / 127.);
        if (pSelectedTrack->IsRecording()) {
            m_mixer->SendFloat(msg->GetPath(), msg->GetVal(0)->GetFloat());
            pSelectedTrack->ProcessMsg(msg, m_backend->GetFrame());
        }
        m_backend->ControllerShowLevel(msg->GetVal(0)->GetFloat());
        if (!m_project->GetPlaying())
            OnTrackUpdate(pSelectedTrack);
    }
}

void OEngine::EngineDropMode() {
    if (m_project->GetTrackSelected()) {
        m_backend->m_drop_mode = !m_backend->m_drop_mode;
        m_backend->ControllerShowDrop(m_backend->m_drop_mode);
    }    
}

bool OEngine::EngineDropTrack() {
    bool ret = false;
    if (m_backend->m_drop_mode) {
        IOTrackStore* sts = m_project->GetTrackSelected();
        if (sts != nullptr) {
            UnselectTrack();
            m_project->RemoveTrack(sts->GetPath());
            ret = true;
            OnDropTrack();
        }
    }
    return ret;
}

void OEngine::EngineWheelLeft() {
    if (m_backend->GetScrub()) {
        EngineZoomOut();
    }
    else if (m_project->GetWheelMode()) {
        EngineZoomLeft();
    }
    else {
        int new_pos = m_backend->GetFrame();
        int sm = m_project->GetStepMode();
        new_pos -= sm == 0 ? (120 * 15) : (sm == 1 ? 120 : 4);
        if (new_pos < 0) new_pos = 0;
        m_backend->Locate(new_pos);
    }
}

void OEngine::EngineWheelRight() {
    if (m_backend->GetScrub()) {
        EngineZoomIn();
    }
    else if (m_project->GetWheelMode()) {
        EngineZoomRight();
    }    
    else {
        int new_pos = m_backend->GetFrame();
        int sm = m_project->GetStepMode();
        new_pos += sm == 0 ? (120 * 15) : (sm == 1 ? 120 : 4);
        m_backend->Locate(new_pos);
    }
}

void OEngine::EngineStepMode() {
    m_project->ToggleStepMode();
    m_backend->ControllerShowStepMode(m_project->GetStepMode());
}

void OEngine::EngineWheelMode() {
    m_project->ToggleWheelMode();
    m_backend->ControllerShowWheelMode(m_project->GetWheelMode());
}

void OEngine::EngineCycle() {
    m_cycle = !m_cycle;
    m_backend->ControllerShowCycle(m_cycle);
    if (!m_cycle) {
        EngineStop(true);
    }
    else {
        m_daw->ShortMessage("/loop_toggle");
    }
}

void OEngine::EngineClick() {
    IOTrackStore* pSelectedTrack = m_project->GetTrackSelected();
    if (pSelectedTrack) {
        pSelectedTrack->AddEntry();
    }
}

void OEngine::EngineMarker(bool val) {
    if (m_marker && val) {
        m_marker = false;
    }
    else if (!m_marker && val) {
        m_marker = true;
    }
    m_backend->ControllerShowMarker(m_marker);
}

void OEngine::EngineCenterThin() {
    OnCenterThin();
}

void OEngine::EngineZoomIn() {
    OnZoomIn();
    OnLocate(false);
}

void OEngine::EngineZoomOut() {
    OnZoomOut();
    OnLocate(false);
}

void OEngine::EngineZoomLeft() {
    OnZoomLeft();
    OnLocate(false);
}

void OEngine::EngineZoomRight() {
    OnZoomRight();
    OnLocate(false);
}

void OEngine::EngineFaderNext() {
    IOTrackStore* pSelectedTrack = m_project->GetTrackSelected();
    if (pSelectedTrack) {
        if (pSelectedTrack->GetPlayhead()->next) {
            int actval = pSelectedTrack->GetPlayhead()->time;
            std::cout << "Act val " << actval << std::endl;
            int newval = pSelectedTrack->GetPlayhead()->next->time;
            m_backend->SetFrame(newval + 1);
            std::cout << "New val " << newval << std::endl;
            EngineLocate(false);
        }
    }    
}

void OEngine::EngineFaderPrev() {
    IOTrackStore* pSelectedTrack = m_project->GetTrackSelected();
    if (pSelectedTrack) {
        if (pSelectedTrack->GetPlayhead()->prev) {
            m_backend->SetFrame(pSelectedTrack->GetPlayhead()->prev->time);
            EngineLocate(false);
        }
    }      
}