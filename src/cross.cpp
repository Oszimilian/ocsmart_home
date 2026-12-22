#include "cross.h"
#include "gpio.h"
#include "handle.h"

Cross::Cross(pin_t up, pin_t down, pin_t right, pin_t left, Channel *channels, int channel_size):
    _up(up),
    _down(down),
    _right(right),
    _left(left),
    _channels(channels),
    _channel_size(channel_size)
{

}

int Cross::init() {
    int ret = 0;

    k_msgq_init(&_keys, _keys_buffer, sizeof(CrossKey), sizeof(_keys_buffer) / sizeof(CrossKey));

    ret = gpio_init(_up, INPUT);
    HANDLE_EXIT(ret);

    ret = gpio_init(_down, INPUT);
    HANDLE_EXIT(ret);

    ret = gpio_init(_right, INPUT);
    HANDLE_EXIT(ret);

    ret = gpio_init(_left, INPUT);
    HANDLE_EXIT(ret);

    for (int i = 0; i < _channel_size; i++) {
        ret = gpio_init(_channels[i].led, OUTPUT);
        HANDLE_EXIT(ret);
    }

    ret = _debounce.add(_up);
    HANDLE_EXIT(ret);

    ret = _debounce.add(_down);
    HANDLE_EXIT(ret);

    ret = _debounce.add(_right);
    HANDLE_EXIT(ret);

    ret = _debounce.add(_left);
    HANDLE_EXIT(ret);

    return ret;
}

void Cross::sleep() {
    _state = State::Idle;
}

void Cross::press(CrossKey key) {
    k_msgq_put(&_keys, &key, K_NO_WAIT);
}

void Cross::move(int direction) {
    gpio_write(_channels[_pos].led, GPIO_OFF);
    _pos = (_pos + _channel_size + direction) % _channel_size;
}

void Cross::dim(int direction) {
    const Channel &channel = _channels[_pos];
    int value = channel.get() + 10 * direction;

    if (value < 0) {
        value = 0;
    }
    if (value > channel.max) {
        value = channel.max;
    }
    channel.set(value);
}

void Cross::handle_key(CrossKey key) {
    switch (key) {
        case CrossKey::Enter:
            if (_state != State::Selected) {
                _state = State::Selected;
                _blinky_delay = 0;
            }
            break;

        case CrossKey::Leave:
            _state = State::Choose;
            break;

        case CrossKey::Right:
        case CrossKey::Left:
            if (_state != State::Selected) {
                _state = State::Choose;
                move(key == CrossKey::Right ? 1 : -1);
            }
            break;

        case CrossKey::Up:
        case CrossKey::Down:
            if (_state == State::Selected) {
                dim(key == CrossKey::Up ? 1 : -1);
            }
            break;
    }
}

int Cross::update() {
    bool up_state, down_state, right_state, left_state;
    bool up_held, down_held;
    bool up_released, down_released;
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

    ret = _debounce.get_held(_up, &up_held);
    HANDLE_EXIT(ret);

    ret = _debounce.get_held(_down, &down_held);
    HANDLE_EXIT(ret);

    ret = _debounce.get_release(_up, &up_released);
    HANDLE_EXIT(ret);

    ret = _debounce.get_release(_down, &down_released);
    HANDLE_EXIT(ret);

    // The first press only shows the current output
    if (_state == State::Idle && (up_state || down_state || right_state || left_state)) {
        _state = State::Choose;
        right_state = false;
        left_state = false;
    }

    // Up and down held together: switch between choosing and dimming
    if (up_held && down_held && !_both) {
        _both = true;
        _blinky_delay = 0;
        _state = (_state == State::Selected) ? State::Choose : State::Selected;
    }

    CrossKey key;
    while (k_msgq_get(&_keys, &key, K_NO_WAIT) == 0) {
        handle_key(key);
    }

    if (_state == State::Idle) {
        gpio_write(_channels[_pos].led, GPIO_OFF);
    }
    else if (_state == State::Choose) {
        if (right_state && !left_state) {
            move(1);
        }
        else if (left_state && !right_state) {
            move(-1);
        }

        gpio_write(_channels[_pos].led, GPIO_ON);
    }
    else if (_state == State::Selected) {
        if (_blinky_delay == 0) {
            gpio_write(_channels[_pos].led, GPIO_TOGGLE);
            _blinky_delay = 10;
        }
        _blinky_delay--;

        // Dim on release, so that pressing both does not change the value
        if (!_both) {
            int direction = (up_released ? 1 : 0) - (down_released ? 1 : 0);
            if (direction != 0) {
                dim(direction);
            }
        }
    }

    if (!up_held && !down_held) {
        _both = false;
    }

    return ret;
}
