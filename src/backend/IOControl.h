#pragma once

#include "OTypes.h"

class IOController;

class IOControl {
public:
        virtual ~IOControl() = default;
        virtual void Process(uint8_t *val, IOController* controller) = 0;
        virtual void Show(uint8_t val, IOController* controller) = 0;
        virtual void LedOn(IOController* controller) = 0;
        virtual void LedOff(IOController* controller) = 0;
        virtual void LedBlink(IOController* controller) = 0;
};
