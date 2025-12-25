#ifndef _CROSS_H_
#define _CROSS_H_

#include <inttypes.h>
#include "debounce.h"
#include "twice.h"

typedef uint16_t pin_t;

class Output;


enum State {
    Idle,
    Choose,
    Selected
};

class Cross {
    public:
        Cross(pin_t up, pin_t down, pin_t right, pin_t left, Output ouputs[], int output_size);

        int init();

        int update();
        void sleep();

    private:
        pin_t _up;
        pin_t _down;
        pin_t _right;
        pin_t _left;

        Output *_outputs;
        int _output_size;

        enum State _state = State::Idle;
        
        int _pos = 0;

        uint8_t _blinky_delay = 0;

        Debounce _debounce;
        Twice _twice;
};

#endif