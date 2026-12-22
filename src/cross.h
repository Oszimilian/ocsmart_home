#ifndef _CROSS_H_
#define _CROSS_H_

#include <inttypes.h>
#include "debounce.h"
#include <functional>
#include <zephyr/kernel.h>

typedef uint16_t pin_t;

// One position of the selection: its LED and the value it dims
struct Channel {
    pin_t led;
    const char *name;
    const char *led_name;
    int max;
    std::function<void(int value)> set;
    std::function<int()> get;
};

// Keys from outside, for example from the TUI
enum class CrossKey : uint8_t {
    Up,
    Down,
    Right,
    Left,
    Enter,      // start dimming the current position
    Leave       // back to choosing
};

enum State {
    Idle,
    Choose,
    Selected
};

class Cross {
    public:
        Cross(pin_t up, pin_t down, pin_t right, pin_t left, Channel channels[], int channel_size);

        int init();

        int update();
        void sleep();

        // Can be called from any thread, update() handles the key
        void press(CrossKey key);

        int position() const { return _pos; }
        enum State state() const { return _state; }
        int size() const { return _channel_size; }
        const Channel &channel(int pos) const { return _channels[pos]; }

    private:
        pin_t _up;
        pin_t _down;
        pin_t _right;
        pin_t _left;

        Channel *_channels;
        int _channel_size;

        enum State _state = State::Idle;
        
        int _pos = 0;

        uint8_t _blinky_delay = 0;

        Debounce _debounce;

        void move(int direction);
        void dim(int direction);
        void handle_key(CrossKey key);

        struct k_msgq _keys;
        char _keys_buffer[16];

        // Up and down were held together since the last time both were released
        bool _both = false;
};

#endif