#ifndef _DEBOUNCE_H_
#define _DEBOUNCE_H_

#include <inttypes.h>

#define MAX_PARALLEL_DEBOUNCE 4

typedef uint16_t pin_t;

enum class DebounceState {
    Idle,
    DetectEdgeWait,
    Active,
    WaitForFallingEdge
};

struct Pin {
    pin_t pin = 0;
    uint8_t delay = 10;
    enum DebounceState state = DebounceState::Idle;
};

class Debounce {
    public:
        Debounce();
        int add(pin_t pin);
        int get(pin_t pin, bool *value);
        int update();

    private:
        int get_pin(pin_t pin, uint8_t *pos);

        struct Pin _pins[MAX_PARALLEL_DEBOUNCE];
        uint8_t _pos = 0;
};


#endif