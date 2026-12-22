#include "output.h"
#include "gpio.h"
#include "pwm.h"
#include "handle.h"
#include "stdlib.h"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(output, LOG_LEVEL_INF);

Output::Output(pin_t output, pin_t signal, MyMqtt *mqtt, std::string name) : 
    _output(output), 
    _signal(signal),
    _mqtt(mqtt),
    _name(name),
    _value(0),
    _max_pwm(100)
{
}

int Output::init(uint8_t max_pwm) {
    int ret = 0;

    _max_pwm = max_pwm;

    srand(1000);

    
    if (_mqtt != NULL) {
        
        std::string publisher_name = _name;
        publisher_name += "/state";
        _publisher = _mqtt->add_publisher(publisher_name.c_str());
        
        
        std::string subscriber_name = _name;
        subscriber_name += "/set";
        _mqtt->add_subscriber(subscriber_name.c_str(), [this](const MqttMsg& msg) {
            int msg_value = 0;
            int len;
            char* payload;
            msg.get(&payload, &len);

            if (strcmp(payload, "-1") == 0) {
                this->_state = OutputState::Random;
                this->_behave._state = RandomState::CreateRandValue;
                LOG_INF("%s flickers", _name.c_str());
            } else {
                for (int i = 0; i < len; i++) {
                    if (payload[i] >= '0' && payload[i] <= '9') {
                        msg_value += pow(10, len - i - 1) * (uint8_t)(payload[i] - '0'); 
                        
                    }
                }
                this->_state = OutputState::Idle;
                _value = msg_value;
                LOG_INF("%s = %d", _name.c_str(), msg_value);
            }

            return 0;
        });
        

    }

    

    if (_signal != PIN('Z', 0)) {
        ret = gpio_init(_signal, OUTPUT);
        HANDLE_EXIT(ret);
    }


    if (_output != PIN('Z', 0)) {
        ret = pwm_init(_output, 1000);
        HANDLE_EXIT(ret);
    }



    return ret;
}



int Output::set(uint16_t value) {
    int ret = 0;
    if (value <= _max_pwm && value >= 0) {
        // A value set by hand ends the flickering
        _state = OutputState::Idle;
        _value = value;
    } else {
        ret = -1;
    }
    return ret;
}

void Output::update_random() {
    

    if (_behave._state == RandomState::CreateRandValue) {

        _behave._value = rand() % _max_pwm;
        _behave._target_delay = rand() % 5;
        _behave._delay = _behave._target_delay;
        _behave._state = RandomState::WaitDelay;
    }
    else if (_behave._state == RandomState::WaitDelay) {

        if (_behave._delay == 0) {
            _behave._state = RandomState::SetNewValue;
        } else {
            _behave._delay--;
            _behave._state = RandomState::WaitDelay;
        }
    }
    else if (_behave._state == RandomState::SetNewValue) {

        if (_behave._value == _value) {
            _behave._state = RandomState::Finished;
        } else {
            if (_behave._value > _value) {
                _value++;
                _behave._delay = _behave._target_delay;
                _behave._state = RandomState::WaitDelay;
            }
            else if (_behave._value < _value) {
                _value--;
                _behave._delay = _behave._target_delay;
                _behave._state = RandomState::WaitDelay;
            }
        }
    }
    else if (_behave._state == RandomState::Finished) {

        _behave._state = RandomState::CreateRandValue;
    }
}

void Output::update() {

    if (_state == OutputState::Random) {
        update_random();
    }


    if (_output != PIN('Z', 0)) {
        pwm_write(_output, _value*10);
    }
    

    if (_mqtt != NULL) {
        if (_delay == 0) {
            _publisher->publish(MqttMsg(_value));
        }
        
        _delay++;
        if (_delay == 2000) {
            _delay = 0;
        }
    }

}

void Output::select() {
    if (_signal != PIN('Z', 0)) {
        gpio_write(_signal, GPIO_ON);
    }
}

void Output::deselct() {
    if (_signal != PIN('Z', 0)) {
        gpio_write(_signal, GPIO_OFF);
    }
}

void Output::toggle() {
    if (_signal != PIN('Z', 0)) {
        gpio_write(_signal, GPIO_TOGGLE);
    }
}