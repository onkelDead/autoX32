#ifndef OCONTROLLER_H
#define OCONTROLLER_H

#include <map>
#include <memory>

#include "IOController.h"
#include "IOControl.h"
#include "IOJackHandler.h"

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

class OController : public IOController {
public:
    OController();

    void SetEventHandler(IOJackHandler* handler) override;
    int ProcessControllerEvent(uint8_t* data, size_t size) override;
    OQueue<ctl_command*>& GetOutputQueue() override;
    void Notify(JACK_EVENT event) override;

    void Reset() override;
    void ControllerShowPlayState(E_TRANSPORT_STATE val) override;
    void ControllerShowPlay(uint8_t val) override;
    void ControllerShowStop(uint8_t val) override;
    void ControllerShowDrop(bool val) override;
    void ControllerShowTeach(bool val) override;
    void ControllerShowTeachMode(uint8_t val) override;
    void ControllerShowSelect(uint8_t val) override;
    void ControllerShowMaster(bool val) override;
    void ControllerShowMute(int val) override;
    void ControllerShowRec(bool val) override;
    void ControllerShowStepMode(int val) override;
    void ControllerShowLCDName(std::string name, int color) override;
    void ControllerShowLevel(float val) override;
    void ControllerShowBpmTime(uint8_t val) override;
    void ControllerClearMtc() override;
    void ControlerShowMtcComplete(uint8_t start, const uint8_t* digits) override;
    void ControlerShowMtcQuarter(uint8_t val) override;
    void ControllerShowScrub() override;
    void ControllerShowWheelMode(bool val) override;
    void ControllerShowActive(bool val) override;
    void ControllerCustom(uint8_t command, uint8_t a, uint8_t b) override;
    void ControllerShowMarker(uint8_t val) override;
    void ControllerShowCycle(bool val) override;

    uint8_t GetFaderValue() const override;
    bool GetFaderTouched() const override;
    void SetFaderTouched(bool val) override;
    bool GetScrub() const override;
    void SetScrub(bool val) override;
    bool GetDropMode() const override;
    void SetDropMode(bool val) override;
    bool GetTimeMode() const override;
    void SetTimeMode(bool val) override;

private:
    void Init();

    std::map<int, std::unique_ptr<IOControl>> m_controls;
    OQueue<ctl_command*> m_ctl_out;
    IOJackHandler* m_event_handler = nullptr;

    uint8_t m_fader_val = 0;
    bool m_fader_touched = false;
    bool m_scrub = false;
    int m_shuffle_speed = 0;
    bool m_drop_mode = false;
    bool m_time_mode = false;
    bool m_drop_button_down = false;
    bool m_f4_button_down = false;
};

#endif /* OCONTROLLER_H */
