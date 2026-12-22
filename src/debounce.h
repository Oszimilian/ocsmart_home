#ifndef _DEBOUNCE_H_
#define _DEBOUNCE_H_

#include <inttypes.h>

#define MAX_PARALLEL_DEBOUNCE 4
#define DEBOUNCE_TIME_MS 20

typedef uint16_t pin_t;

struct Pin {
    pin_t pin = 0;
    bool sampled = false;       // read at least once
    bool blocked = false;       // low since startup, ignored until released once
    bool raw = false;           // last sampled level
    bool held = false;          // debounced level
    bool press = false;         // unread press event
    bool release = false;       // unread release event
    int64_t changed_at = 0;     // time of the last raw level change
};

class Debounce {
    public:
        Debounce();
        int add(pin_t pin);
        int update();

        // true once per press
        int get(pin_t pin, bool *value);
        // true once per release
        int get_release(pin_t pin, bool *value);
        // true as long as the button is held down
        int get_held(pin_t pin, bool *value);

    private:
        int get_pin(pin_t pin, uint8_t *pos);

        struct Pin _pins[MAX_PARALLEL_DEBOUNCE];
        uint8_t _pos = 0;
};


#endif
