#include "debounce.h"
#include "gpio.h"
#include "handle.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(debounce, LOG_LEVEL_INF);

Debounce::Debounce() {

}

int Debounce::add(pin_t pin) {
    int ret = 0;

    if (_pos < MAX_PARALLEL_DEBOUNCE) {
        _pins[_pos] = Pin();
        _pins[_pos].pin = pin;
        _pos++;
    } else {
        ret = -1;
    }

    return ret;
}

int Debounce::get(pin_t pin, bool *value) {
    uint8_t pos = 0;
    int ret = get_pin(pin, &pos);
    HANDLE_EXIT(ret);

    *value = _pins[pos].press;
    _pins[pos].press = false;

    return ret;
}

int Debounce::get_release(pin_t pin, bool *value) {
    uint8_t pos = 0;
    int ret = get_pin(pin, &pos);
    HANDLE_EXIT(ret);

    *value = _pins[pos].release;
    _pins[pos].release = false;

    return ret;
}

int Debounce::get_held(pin_t pin, bool *value) {
    uint8_t pos = 0;
    int ret = get_pin(pin, &pos);
    HANDLE_EXIT(ret);

    *value = _pins[pos].held;

    return ret;
}

int Debounce::update() {
    int ret = 0;
    int64_t now = k_uptime_get();

    for (int i = 0; i < _pos; i++) {
        struct Pin *pin = &_pins[i];

        bool value = false;
        ret = gpio_read(pin->pin, &value);
        HANDLE_EXIT(ret);

        // A button that is already low at startup is most likely stuck or shorted
        if (!pin->sampled) {
            pin->sampled = true;
            pin->blocked = value;
            if (pin->blocked) {
                LOG_WRN("Button P%c%d is low at startup, ignored until released",
                        'A' + PINBANK(pin->pin), PINNO(pin->pin));
            }
        }
        if (pin->blocked) {
            pin->blocked = value;
            continue;
        }

        if (value != pin->raw) {
            pin->raw = value;
            pin->changed_at = now;
        }

        // Take over the new level once it was stable long enough
        if (pin->raw != pin->held && now - pin->changed_at >= DEBOUNCE_TIME_MS) {
            pin->held = pin->raw;
            if (pin->held) {
                pin->press = true;
                LOG_INF("Button P%c%d pressed", 'A' + PINBANK(pin->pin), PINNO(pin->pin));
            } else {
                pin->release = true;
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
