#include "debounce.h"
#include "gpio.h"
#include "handle.h"
#include <stdio.h>

Debounce::Debounce() {

}

int Debounce::add(pin_t pin) {
    int ret = 0;

    if (_pos < MAX_PARALLEL_DEBOUNCE) {
        _pins[_pos].pin = pin;
        _pins[_pos].delay = 3;
        _pins[_pos].state = DebounceState::Idle;

        _pos++;
    } else {
        ret = -1;
    }

    return ret;
}

int Debounce::get(pin_t pin, bool *value) {
    int ret = 0;
    
    uint8_t pos = 0;

    ret = get_pin(pin, &pos);
    HANDLE_EXIT(ret);

    struct Pin *tmp = &_pins[pos];
    if (tmp->state == DebounceState::Active) {
        *value = true;
        tmp->state = DebounceState::WaitForFallingEdge;
    } else {
        *value = false;
    }

    return ret;
}

int Debounce::update() {
    int ret = 0;
    for (int i = 0; i < _pos; i++) {
        struct Pin *pin = &_pins[i];

        bool value = 0;
        gpio_read(pin->pin, &value);

        if (value == true) {
            if (pin->state == DebounceState::Idle) {
                pin->state= DebounceState::DetectEdgeWait;
            }
            else if (pin->state == DebounceState::DetectEdgeWait) {
                if (pin->delay > 0) {
                    pin->delay--;
                } else {
                    pin->state = DebounceState::Active;
                }
            }
        } else {
            if (pin->state == DebounceState::WaitForFallingEdge) {
                pin->state = DebounceState::Idle;
            }
        }
    }

    return ret;
}

int Debounce::get_pin(pin_t pin, uint8_t *pos) {
    int ret = -1;

    for (int i = 0; i < _pos; i++) {
        if (_pins[i].pin == pin) {
            ret = 0;
            *pos = i;
            break;
        }
    }

    return ret;
}