#include "cross.h"
#include "output.h"
#include "gpio.h"
#include "handle.h"


Cross::Cross(pin_t up, pin_t down, pin_t right, pin_t left, Output *ouputs, int output_size):
    _up(up),
    _down(down),
    _right(right),
    _left(left),
    _outputs(ouputs),
    _output_size(output_size)
{

}

int Cross::init() {
    int ret = 0;

    ret = gpio_init(_up, INPUT);
    HANDLE_EXIT(ret);

    ret = gpio_init(_down, INPUT);
    HANDLE_EXIT(ret);

    ret = gpio_init(_right, INPUT);
    HANDLE_EXIT(ret);

    ret = gpio_init(_left, INPUT);
    HANDLE_EXIT(ret);

    ret = _debounce.add(_up);
    HANDLE_EXIT(ret);

    ret = _debounce.add(_down);
    HANDLE_EXIT(ret);

    ret = _debounce.add(_right);
    HANDLE_EXIT(ret);

    ret = _debounce.add(_left);
    HANDLE_EXIT(ret);

}

void Cross::sleep() {
    _state = State::Idle;
}

int Cross::update() {
    bool up_state, down_state, right_state, left_state;
    int ret = 0;

    ret = _debounce.update();
    HANDLE_EXIT(ret);

    ret = _debounce.get(_up, &up_state);
    HANDLE_EXIT(ret);

    ret = _debounce.get(_down, &down_state);
    HANDLE_EXIT(ret);

    ret = _debounce.get(_right, &right_state);
    HANDLE_EXIT(ret);

    ret = _debounce.get(_left, &left_state);
    HANDLE_EXIT(ret);

    /*
    printf("UP: %d \n", up_state);
    printf("DOWN: %d \n", down_state);
    printf("RIGHT: %d \n", right_state);
    printf("LEFT: %d \n", left_state);
    printf("POS: %d \n", _pos);
    printf("State: %d \n", _state);
    printf("----------------------------- \n");
    */
    if (_state == State::Idle) {
        if (up_state || down_state || right_state || left_state) {
            _state = State::Choose;
        }
    }

    if (_state == State::Idle) {
        _outputs[_pos].deselct();
    }

    if (_state == State::Choose) {
        _outputs[_pos].select();
        
    }

    if (_state == State::Selected) {
        if (_blinky_delay == 0) {
            _outputs[_pos].toggle();
            _blinky_delay = 10;
        }

        _blinky_delay--;

    }

    if (_state == State::Choose) {
        if (up_state && down_state && !right_state && !left_state) {
            _state = State::Selected;
            return ret;
        }
        else if (!up_state && !down_state && right_state && !left_state) {
            _outputs[_pos].deselct();
            _pos++;
            if (_pos == _output_size) {
                _pos = 0;
            }
        }
        else if (!up_state && !down_state && !right_state && left_state) {
            _outputs[_pos].deselct();
            _pos--;
            if (_pos == -1) {
                _pos = _output_size - 1;
            }
        }
    }

    if (_state == State::Selected) {
        if (up_state && down_state && !right_state && !left_state) {
            _state = State::Choose;
        }
        else if (!up_state && down_state && !right_state && !left_state) {
            _outputs[_pos].dec();
        }
        else if (up_state && !down_state && !right_state && !left_state) {
            _outputs[_pos].inc();
        }
    }

    

    return ret;
}