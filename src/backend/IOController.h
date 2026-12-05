#ifndef IOCONTROLLER_H
#define IOCONTROLLER_H

#include "OTypes.h"
#include "OQueue.h"

class IOJackHandler;

constexpr uint8_t CTL_LCD_COLOR_WHITE = 0x0f;

class IOController {
public:
    virtual ~IOController() = default;

    virtual void SetEventHandler(IOJackHandler*) = 0;
    virtual int ProcessControllerEvent(uint8_t* data, size_t size) = 0;
    virtual OQueue<ctl_command*>& GetOutputQueue() = 0;
    virtual void Notify(JACK_EVENT event) = 0;

    virtual void Reset() = 0;
    virtual void ControllerShowPlayState(E_TRANSPORT_STATE val) = 0;
    virtual void ControllerShowPlay(uint8_t val) = 0;
    virtual void ControllerShowStop(uint8_t val) = 0;
    virtual void ControllerShowDrop(bool val) = 0;
    virtual void ControllerShowTeach(bool val) = 0;
    virtual void ControllerShowTeachMode(uint8_t val) = 0;
    virtual void ControllerShowSelect(uint8_t val) = 0;
    virtual void ControllerShowMaster(bool val) = 0;
    virtual void ControllerShowMute(int val) = 0;
    virtual void ControllerShowRec(bool val) = 0;
    virtual void ControllerShowStepMode(int val) = 0;
    virtual void ControllerShowLCDName(std::string name, int color) = 0;
    virtual void ControllerShowLevel(float val) = 0;
    virtual void ControllerShowBpmTime(uint8_t val) = 0;
    virtual void ControllerClearMtc() = 0;
    virtual void ControlerShowMtcComplete(uint8_t start, const uint8_t* digits) = 0;
    virtual void ControlerShowMtcQuarter(uint8_t val) = 0;
    virtual void ControllerShowScrub() = 0;
    virtual void ControllerShowWheelMode(bool val) = 0;
    virtual void ControllerShowActive(bool val) = 0;
    virtual void ControllerCustom(uint8_t command, uint8_t a, uint8_t b) = 0;
    virtual void ControllerShowMarker(uint8_t val) = 0;
    virtual void ControllerShowCycle(bool val) = 0;

    virtual uint8_t GetFaderValue() const = 0;
    virtual bool GetFaderTouched() const = 0;
    virtual void SetFaderTouched(bool val) = 0;
    virtual bool GetScrub() const = 0;
    virtual void SetScrub(bool val) = 0;
    virtual bool GetDropMode() const = 0;
    virtual void SetDropMode(bool val) = 0;
    virtual bool GetTimeMode() const = 0;
    virtual void SetTimeMode(bool val) = 0;
};

#endif /* IOCONTROLLER_H */
