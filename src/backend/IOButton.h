#pragma once


class IOBackend;

class IOButton {
public:
        virtual void Process(uint8_t *val, IOBackend* backend) = 0;
};
