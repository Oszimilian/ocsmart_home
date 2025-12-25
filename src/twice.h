#ifndef _TWICE_H_
#define _TWICE_H_

#include "gpio.h"
#include <inttypes.h>
#include "debounce.h"

enum class TwiceState {
    Idle,
    WaitForB,
    WaitForA
};

class Twice {
    public:
        Twice(pin_t button_a, pin_t button_b, int cut_off);
        int init();
        bool get();


    private:
        int _diff = 0;
        bool _pressed_twice = false;
        int _cut_off;
        pin_t _button_a;
        pin_t _button_b;
        Debounce _debounce;
        TwiceState _state = TwiceState::Idle;
};

#endif