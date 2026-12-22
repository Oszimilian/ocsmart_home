#ifndef _OUTPUT_H_
#define _OUTPUT_H_




#include "MyMqtt.h"
#include <string>
#include <inttypes.h>

typedef uint16_t pin_t;


enum class OutputState {
    Idle,
    Random
};

enum class RandomState {
    CreateRandValue,
    WaitDelay,
    SetNewValue,
    Finished
};

struct RandomBehave {
    uint16_t _delay;
    uint16_t _target_delay;
    uint8_t _value;
    RandomState _state;
};

class Output {
    public:
        Output(pin_t output, pin_t signal, MyMqtt *mqtt, std::string name);
        int set(uint16_t value);
        void select();
        void deselct();
        void toggle();
        void update();
        int init(uint8_t max_pwm);
        int get() const { return _value; }

    private:
        void update_random();

        pin_t _output;
        pin_t _signal;
        std::string _name;
        MyMqtt *_mqtt;
        MyMqttPublish *_publisher;
        uint8_t _value;
        uint8_t _max_pwm;

        uint8_t _delay = 100;

        OutputState _state = OutputState::Idle;
        struct RandomBehave _behave = {0};

};


#endif