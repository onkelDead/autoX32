#pragma once

class IOBackend;

class IOControl {
public:
        virtual void Process(uint8_t *val, IOBackend* backend) = 0;
        virtual void Show(uint8_t val, IOBackend* backend) = 0;
        virtual void LedOn(IOBackend* backend) = 0;
        virtual void LedOff(IOBackend* backend) = 0;
        virtual void LedBlink(IOBackend* backend) = 0;
};
