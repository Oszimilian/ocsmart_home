#include "twice.h"
#include "handle.h"
#include <math.h>
#include "stdio.h"

Twice::Twice(pin_t button_a, pin_t button_b, int cut_off) :
    _button_a(button_a),
    _button_b(button_b),
    _cut_off(cut_off)
{

}

int Twice::init() {
    int ret = 0;

    ret = _debounce.add(_button_a);
    HANDLE_EXIT(ret);

    ret = _debounce.add(_button_b);
    HANDLE_EXIT(ret);

    return ret;
}

bool Twice::get() {
    int ret = 0;
    bool a, b;

    ret = _debounce.update();
    HANDLE_EXIT(ret);

    ret = _debounce.get(_button_a, &a);
    HANDLE_EXIT(ret);

    ret = _debounce.get(_button_b, &b);
    HANDLE_EXIT(ret);

    

    if (_state == TwiceState::Idle) {
        printf("State: IDLE a: %d b: %d\n", a, b);

        _diff = 0;

        if (a && b) {
            _pressed_twice = true;
            _state = TwiceState::Idle;
        }
        else if (a && !b) {
            _state = TwiceState::WaitForB;
            _pressed_twice = false;
        }
        else if (!a && b) {
            _state = TwiceState::WaitForA;
            _pressed_twice = false;
        }
        else {
            _pressed_twice = false;
        }
    }
    else if (_state == TwiceState::WaitForB) {
        printf("State: WaitForB a: %d b: %d\n", a, b);

        if (fabs(_diff) < _cut_off) {
            if (b) {
                _pressed_twice = true;
                _state = TwiceState::Idle;
            } else {
                _diff++;
            }
        } else {
            _pressed_twice = false;
            _state = TwiceState::Idle;
        }
    }
    else if (_state == TwiceState::WaitForA) {
        printf("State: WaitForA a: %d b: %d\n", a, b);

        if (fabs(_diff) < _cut_off) {
            if (a) {
                _pressed_twice = true;
                _state = TwiceState::Idle;
            } else {
                _diff++;
            }
        } else {
            _pressed_twice = false;
            _state = TwiceState::Idle;
        }
    }

    printf("TWICE: %d \n", _pressed_twice);

    return _pressed_twice;
}