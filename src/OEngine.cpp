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

#include <algorithm>
#include <string.h>
#include <utility>

#include "OProject.h"
#include "OEngine.h"
#include "OX32.h"
#include "OJack.h"

OEngine::OEngine() {
    m_mixer = new OX32();
    m_project = new OProject();
    m_daw = new ODAW();
    m_backend = OJack::getInstance();
    m_controller = m_backend->GetController();
    m_backend->SetConfig(&m_config);
    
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

    m_controller->Reset();
    m_controller->ControllerShowPlayState(E_TRANSPORT_STATE::STOP);
    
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
    m_rangeDisplayDeadline.reset();
    
}

void OEngine::OnTimer(void* user_data)  {
    OnMixerEvent();
    OnJackEvent();
    ProcessRangeDialogRequests();
    UpdateRangeDisplay();
}

void OEngine::RequestRangeSelection(int start, int end) {
    std::lock_guard<std::mutex> lock(m_rangeDialogRequestsMutex);
    m_rangeDialogRequests.push({RangeDialogRequest::Type::select, start, end, {}});
}

void OEngine::RequestRangeRename(int start, int end, std::string id) {
    std::lock_guard<std::mutex> lock(m_rangeDialogRequestsMutex);
    m_rangeDialogRequests.push({RangeDialogRequest::Type::rename, start, end, std::move(id)});
}

void OEngine::RequestRangeDelete(int start, int end) {
    std::lock_guard<std::mutex> lock(m_rangeDialogRequestsMutex);
    m_rangeDialogRequests.push({RangeDialogRequest::Type::remove, start, end, {}});
}

void OEngine::RequestRangeSort() {
    std::lock_guard<std::mutex> lock(m_rangeDialogRequestsMutex);
    m_rangeDialogRequests.push({RangeDialogRequest::Type::sort, 0, 0, {}});
}

void OEngine::RequestRangeDialogOpen() {
    std::lock_guard<std::mutex> lock(m_rangeDialogRequestsMutex);
    m_rangeDialogRequests.push({RangeDialogRequest::Type::open, 0, 0, {}});
}

void OEngine::ProcessRangeDialogRequests() {
    std::queue<RangeDialogRequest> requests;
    {
        std::lock_guard<std::mutex> lock(m_rangeDialogRequestsMutex);
        requests.swap(m_rangeDialogRequests);
    }

    while (!requests.empty()) {
        RangeDialogRequest request = std::move(requests.front());
        requests.pop();

        if (request.type == RangeDialogRequest::Type::open) {
            PublishRangeDialogUpdate(true, false);
            continue;
        }

        if (request.type == RangeDialogRequest::Type::sort) {
            if (m_project->SortRangesByStart()) {
                PublishRangeDialogUpdate(false, false);
            }
            continue;
        }

        const auto& ranges = m_project->GetRanges();
        const auto range = std::find_if(ranges.begin(), ranges.end(),
            [&request](const time_range& candidate) {
                return candidate.m_start == request.start && candidate.m_end == request.end;
            });
        if (range == ranges.end()) {
            std::cerr << "Range dialog request no longer matches a stored range." << std::endl;
            continue;
        }
        const size_t index = static_cast<size_t>(std::distance(ranges.begin(), range));

        if (request.type == RangeDialogRequest::Type::select) {
            time_range* selected = m_project->SelectRange(index);
            if (!selected) {
                std::cerr << "Range dialog selection could not be applied." << std::endl;
                continue;
            }
            ApplyRangeSelection(selected, false, false);
        } else if (request.type == RangeDialogRequest::Type::rename) {
            if (!m_project->SetRangeId(index, request.id)) {
                std::cerr << "Range dialog rename could not be applied." << std::endl;
                continue;
            }
            PublishRangeDialogUpdate(false, false);
        } else if (request.type == RangeDialogRequest::Type::remove) {
            if (!m_project->RemoveRange(index)) {
                std::cerr << "Range dialog delete could not be applied." << std::endl;
                continue;
            }
            PublishRangeDialogUpdate(false, false);
        }
    }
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
                m_rangeDisplayDeadline.reset();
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
                    if (m_mixer->ReadAll()) {
                        m_project->Save();
                    } else {
                        std::cerr << "Mixer cache read failed; project was not saved." << std::endl;
                    }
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
                            m_controller->ControllerShowLevel(msg->GetVal(0)->GetFloat());
                        break;
                    case 2:
                    case 3:
                        m_rangeDisplayDeadline.reset();
                        m_controller->ControllerShowLCDName(trackstore->GetName(), trackstore->GetColor_index());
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
                if (m_playing) {
                    EngineStop(true);
                }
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
                m_controller->SetFaderTouched(true);
                break;
            case CTL_TOUCH_RELEASE:
                m_controller->SetFaderTouched(false);
                if (pSelectedTrack != nullptr && pSelectedTrack->IsRecording()) {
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
                if (m_controller->GetDropMode()) {
                    EngineDropTrack();
                } else {
                    EngineUnselectTrack();
                }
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
                m_controller->SetScrub(true);
                m_controller->ControllerShowScrub();
                break;
            case CTL_SCRUB_OFF:
                m_controller->SetScrub(false);
                m_controller->ControllerShowScrub();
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
            case CTL_RANGE_STORE:
                if (m_controller->GetDropMode()) {
                    EngineRangeDelete();
                } else {
                    EngineRangeStore();
                }
                break;
            case CTL_RANGE_NEXT:
                EngineRangeNext();
                break;
            case CTL_RANGE_PREV:
                EngineRangePrev();
                break;
            case CTL_RANGE_F4:
                if (m_controller->GetDropMode()) {
                    EngineRangeDelete();
                } else {
                    EngineRangeF4();
                }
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
    m_rangeDisplayDeadline.reset();
    UnselectTrack();
    if (selected) {
        IOTrackStore* sts = m_project->SelectTrack(path);
        if (sts) {
            std::cout << "Select track path '" << sts->GetPath() << "'" << std::endl;
            m_controller->ControllerShowLevel(sts->GetPlayhead()->val.f);
            m_controller->ControllerShowLCDName(sts->GetName(), sts->GetColor_index());
            m_controller->ControllerShowSelect(true);
            m_controller->ControllerShowMute(sts->IsMuted());
            m_controller->ControllerShowRec(sts->IsRecording());
            if (path.starts_with("/ch")) {
                char idx[4] = {0, };
                memcpy(idx, path.data()+4, 2);
                m_mixer->SendInt("/-stat/selidx", atoi (idx)-1);
            }
        }
        OnSelectTrack();
    } else {
        
        m_controller->ControllerShowLCDName("", 0);
        m_controller->ControllerShowSelect(false);
        m_controller->ControllerShowMute(m_mute ? 2 : 0);
        m_controller->ControllerShowRec(false);
        m_controller->ControllerShowLevel(0.0);
    }
}

void OEngine::UnselectTrack() {
    m_rangeDisplayDeadline.reset();
    IOTrackStore* sts = m_project->GetTrackSelected();
    
    if (!sts) return;
    
    std::string path = sts->GetPath();
    m_project->UnselectTrack();
    m_controller->ControllerShowLCDName("", 0);
    m_controller->ControllerShowSelect(false);
    m_controller->ControllerShowMute(m_mute ? 2 : 0);
    m_controller->ControllerShowRec(false);
    m_controller->ControllerShowLevel(0.0);
    if (m_controller->GetDropMode()) {
        m_controller->ControllerShowDrop(false);
        m_controller->SetDropMode(false);
    }
}

void OEngine::EngineBpmTime() {
    m_controller->SetTimeMode(!m_controller->GetTimeMode());
    m_controller->ControllerShowBpmTime(m_controller->GetTimeMode() ? 2 : 0);
}

void OEngine::EngineLocate(bool partial) {
    bool sc = false;
    if (partial) {
        sc = UpdatePos(m_backend->GetFrame(), false);
    } else {
        sc = UpdatePos(m_backend->GetFrame(), true);
        m_controller->ControlerShowMtcComplete(0, m_backend->GetMidiMtc()->diggit);
    }
    if (sc) {
        m_controller->ControllerShowLevel(m_project->GetTrackSelected()->GetPlayhead()->val.f);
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
    m_controller->ControllerShowPlayState(E_TRANSPORT_STATE::PLAY);
    m_project->SetPlaying(m_playing);
    OnPlay();
}

void OEngine::EngineStop(bool mmc) {
    m_playing = false;
    m_backend->Stop(mmc);
    m_controller->ControllerShowPlayState(E_TRANSPORT_STATE::STOP);
    m_project->SetPlaying(m_playing); 
    m_project->StopRecord();
   
    if (m_project->GetTrackSelected()) m_controller->ControllerShowRec(false);
    if (m_cycle) {
        m_cycle = false;
        m_controller->ControllerShowCycle(false);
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
    m_controller->ControllerShowTeach(m_project->GetTeachActive());
    OnTeach(m_project->GetLockTeach());
}

void OEngine::EngineTeachMode() {
    m_project->ToggleLockTeach();
    m_controller->ControllerShowTeachMode(m_project->GetLockTeach());
    if (!m_project->GetLockTeach()) {
        EngineTeach(true);
        m_project->SetTeachActive(false);
        m_project->StopRecord();
        m_controller->ControllerShowTeach(m_project->GetLockTeach());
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
        m_controller->ControllerShowMarker(0);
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
        m_controller->ControllerShowMarker(0);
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
    m_controller->ControllerShowMaster(m_master);
}

void OEngine::EngineToggleMute() {
    m_forceUpdate = m_mute;
    m_mute = !m_mute;
    m_controller->ControllerShowMute(m_mute ? 2 : 0);
}

void OEngine::EngineToggleTrackMute() {
    if (m_project->GetTrackSelected() == nullptr) {
        EngineToggleMute();
        return;
    }

    bool isMuted = m_project->GetTrackSelected()->IsMuted();
    m_project->GetTrackSelected()->SetMuted(!isMuted);
    m_controller->ControllerShowMute(!isMuted);
}

void OEngine::EngineToggleTrackRecord() {
    if (m_project->GetTrackSelected() == nullptr)
        return;
    
    bool isRec = m_project->GetTrackSelected()->IsRecording();
    m_project->GetTrackSelected()->SetRecording(!isRec);
    m_controller->ControllerShowRec(!isRec);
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
        msg->GetVal(0)->SetFloat((float) m_controller->GetFaderValue() / 127.);
        if (pSelectedTrack->IsRecording()) {
            m_mixer->SendFloat(msg->GetPath(), msg->GetVal(0)->GetFloat());
            pSelectedTrack->ProcessMsg(msg, m_backend->GetFrame());
        }
        m_controller->ControllerShowLevel(msg->GetVal(0)->GetFloat());
        if (!m_project->GetPlaying())
            OnTrackUpdate(pSelectedTrack);
    }
}

void OEngine::EngineDropMode() {
    m_controller->SetDropMode(!m_controller->GetDropMode());
    m_controller->ControllerShowDrop(m_controller->GetDropMode());
}

bool OEngine::EngineDropTrack() {
    bool ret = false;
    if (m_controller->GetDropMode()) {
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
    if (m_controller->GetScrub()) {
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
    if (m_controller->GetScrub()) {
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
    const int step_mode = m_project->GetStepMode();
    m_controller->ControllerShowStepMode(step_mode);
    OnStepMode(step_mode);
}

void OEngine::EngineWheelMode() {
    m_project->ToggleWheelMode();
    m_controller->ControllerShowWheelMode(m_project->GetWheelMode());
}

void OEngine::EngineCycle() {
    m_cycle = !m_cycle;
    m_controller->ControllerShowCycle(m_cycle);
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
    m_controller->ControllerShowMarker(m_marker ? 2 : 0);
}

void OEngine::EngineCenterThin() {
    OnCenterThin();
}

void OEngine::EngineRangeStore() {
    daw_range* range = m_project->GetTimeRange();
    if (m_project->AddRange(range->m_loopstart, range->m_loopend)) {
        PublishRangeDialogUpdate(false, false);
    }
}

void OEngine::EngineRangePrev() {
    const std::vector<time_range>& ranges = m_project->GetRanges();
    if (ranges.empty()) {
        return;
    }

    const std::optional<size_t> selectedIndex = m_project->GetSelectedRangeIndex();
    const size_t previousIndex =
        selectedIndex && *selectedIndex < ranges.size()
            ? (*selectedIndex + ranges.size() - 1) % ranges.size()
            : ranges.size() - 1;
    time_range* selected = m_project->SelectRange(previousIndex);
    if (!selected) {
        return;
    }

    m_rangeSelectionDeadline.reset();
    ApplyRangeSelection(selected, true, true);
}

void OEngine::EngineRangeNext() {
    time_range* selected = m_project->GetNextRange();
    if (!selected) {
        return;
    }

    m_rangeSelectionDeadline.reset();
    ApplyRangeSelection(selected, true, true);
}

void OEngine::EngineRangeF4() {
    std::vector<time_range>& ranges = m_project->GetRanges();
    const std::optional<size_t> selectedIndex = m_project->GetSelectedRangeIndex();
    if (ranges.empty()) {
        return;
    }

    const auto now = std::chrono::steady_clock::now();
    const bool selectionWindowExpired =
        !m_rangeSelectionDeadline || now >= *m_rangeSelectionDeadline;
    if (selectionWindowExpired || !selectedIndex || *selectedIndex >= ranges.size()) {
        const size_t previewIndex =
            selectedIndex && *selectedIndex < ranges.size() ? *selectedIndex : 0;
        time_range* selected = m_project->SelectRange(previewIndex);
        if (!selected) {
            return;
        }
        m_rangeSelectionDeadline = now + std::chrono::seconds(2);
        m_controller->ControllerShowLCDName(selected->m_id, CTL_LCD_COLOR_WHITE);
        m_rangeDisplayDeadline = *m_rangeSelectionDeadline;
        PublishRangeDialogUpdate(true, true);
        return;
    }

    time_range* selected = m_project->GetNextRange();
    if (!selected) {
        return;
    }
    m_rangeSelectionDeadline = now + std::chrono::seconds(2);
    ApplyRangeSelection(selected, true, true);
}

void OEngine::ApplyRangeSelection(time_range* selected, bool showDialog, bool resetTimeout) {
    daw_range* activeRange = m_project->GetTimeRange();
    activeRange->m_loopstart = selected->m_start;
    activeRange->m_loopend = selected->m_end;
    activeRange->m_dirty = true;
    m_daw->SetRange(selected->m_start, selected->m_end);
    if (!m_playing) {
        m_backend->Locate(selected->m_start);
    }
    m_controller->ControllerShowLCDName(selected->m_id, CTL_LCD_COLOR_WHITE);
    m_rangeDisplayDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    PublishRangeDialogUpdate(showDialog, resetTimeout);
}

void OEngine::EngineRangeDelete() {
    if (m_project->RemoveSelectedRange()) {
        PublishRangeDialogUpdate(false, false);
    }
    if (m_controller->GetDropMode()) {
        EngineDropMode();
    }
}

void OEngine::PublishRangeDialogUpdate(bool showDialog, bool resetTimeout) {
    range_dialog_update update;
    update.ranges = m_project->GetRanges();
    update.selected_index = m_project->GetSelectedRangeIndex();
    update.show_dialog = showDialog;
    update.reset_timeout = resetTimeout;
    OnRangeDialogUpdate(update);
}

void OEngine::UpdateRangeDisplay() {
    if (!m_rangeDisplayDeadline || std::chrono::steady_clock::now() < *m_rangeDisplayDeadline) {
        return;
    }

    m_rangeDisplayDeadline.reset();
    IOTrackStore* selectedTrack = m_project->GetTrackSelected();
    if (selectedTrack) {
        m_controller->ControllerShowLCDName(selectedTrack->GetName(), selectedTrack->GetColor_index());
    } else {
        m_controller->ControllerShowLCDName("", 0);
    }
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
            int newval = pSelectedTrack->GetPlayhead()->next->time;
            m_backend->SetFrame(newval + 1);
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