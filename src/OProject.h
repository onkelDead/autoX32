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

#ifndef SRC_OPROJECT_H_
#define SRC_OPROJECT_H_

#include <libxml/encoding.h>
#include <libxml/xmlwriter.h>
#include <libxml/parser.h>
#include <libxml/xpath.h>
#include <map>
#include <optional>
#include <vector>

#include "IOTrackStore.h"
#include "IOProject.h"
#include "OTimer.h"

#include "IOMixer.h"
#include "OTypes.h"

class OProject : public IOProject{
public:
    OProject();
    virtual ~OProject();

    void Save(std::string location);
    void Save();
    int Load(std::string location);
    void Close();
    
    bool PlayTrackEntry(IOTrackStore* trackstore, track_entry* entry);
    void StopRecord();
    
    bool GetDirty();
    void SetDirty();

    bool GetPlaying();
    void SetPlaying(bool val);
    daw_range* GetTimeRange();
    int GetLoopStart();
    int GetLoopEnd();
    bool AddRange(int start, int end);
    std::vector<time_range>& GetRanges();
    time_range* GetNextRange();
    time_range* SelectRange(size_t index);
    std::optional<size_t> GetSelectedRangeIndex() const;
    bool SortRangesByStart();
    bool SetRangeId(size_t index, const std::string& id);
    bool RemoveRange(size_t index);
    bool RemoveSelectedRange();
    daw_time* GetDawTime();
    void SetMaxFrames(int max_frames);
    void SetBitRate(int);
    void LockPlayhead(bool);
    
    IOTrackStore *GetTrack(std::string);
    std::map<std::string, IOTrackStore*> GetTracks();
    
    IOTrackStore* GetTrackSelected() { return m_selectedTrack; }
    std::string GetNextTrackPath();
    std::string GetPrevTrackPath();
    IOTrackStore* SelectTrack(std::string path) {
        m_selectedTrack = GetTrack(path);
        return m_selectedTrack;
    }
    
    void UnselectTrack() { m_selectedTrack = nullptr; }
    
    void SetMixer(IOMixer*);
    
    IOTrackStore* NewTrack(IOscMessage*);    
    void RemoveTrack(std::string path);
    
    
    std::vector<std::string> m_recent_projects;

    bool GetLockTeach() { return m_lock_teach; }
    void SetLockTeach(bool val) { m_lock_teach = val; }
    void ToggleLockTeach() { m_lock_teach = !m_lock_teach; }
    
    bool GetTeachActive() { return m_teach_active; }
    void SetTeachActive(bool val) { m_teach_active = val; }
    void ToggleTeachActive() { m_teach_active = !m_teach_active; }
    
    int GetStepMode() { return m_step_mode; }
    void SetStepMode(int val) { m_step_mode = val; }
    void ToggleStepMode() { m_step_mode = (m_step_mode + 1) % 3; }
    
    bool GetWheelMode() { return m_wheel_mode; }
    void SetWheelMode(bool val) { m_wheel_mode = val; }
    void ToggleWheelMode() { m_wheel_mode = !m_wheel_mode; }    
    
    
    std::string GetLocation() const {
        return m_location;
    }

    void SetLocation(std::string location) {
        m_location = location;
    }


private:

    std::string m_location;

    bool m_dirty = false;
    bool m_playing = false;
    
    daw_range m_daw_range = { 0, -1, false};
    daw_time m_daw_time = {0, 1, 1., 0, -1};
    std::vector<time_range> m_ranges;
    std::optional<size_t> m_selectedRangeIndex;
    bool m_ranges_dirty = false;
    
    std::vector<int> m_markers;
    
    bool m_lock_playhead = false;

    bool m_lock_teach = false;    
    bool m_teach_active = false;
    int m_step_mode = false;
    bool m_wheel_mode = false;
    
    IOMixer* m_mixer = nullptr;
    
    std::map<std::string, IOTrackStore*> m_tracks;
    IOTrackStore* m_selectedTrack = nullptr;

    
    void SaveStates(xmlTextWriterPtr writer);
    void SaveRange(xmlTextWriterPtr writer);
    void SaveZoom(xmlTextWriterPtr writer);
    void SaveCache(std::string location);
    void SaveTracks(xmlTextWriterPtr writer, std::string location);
    void SaveRanges(std::string location);
    
    void LoadCache(std::string location);
    void LoadRanges(std::string location);
    
    int GetInteger(xmlNodePtr node, const char* name);
};

#endif /* SRC_OPROJECT_H_ */
