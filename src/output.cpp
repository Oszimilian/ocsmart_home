#include "output.h"
#include "gpio.h"
#include "pwm.h"
#include "handle.h"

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
            for (int i = 0; i < len; i++) {
                if (payload[i] >= '0' && payload[i] <= '9') {
                    msg_value += pow(10, len - i - 1) * (uint8_t)(payload[i] - '0'); 
                    
                }
            }

            _value = msg_value;

            printf("Value: %d \n", msg_value);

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



void Output::inc() {
    set(_value + 10);
}

void Output::dec() {
    set(_value - 10);
}

int Output::set(uint16_t value) {
    int ret = 0;
    if (value <= _max_pwm && value >= 0) {
        _value = value;
    } else {
        ret = -1;
    }
    return ret;
}

void Output::update() {

    if (_output != PIN('Z', 0)) {
        pwm_write(_output, _value*10);
    }
    

    if (_mqtt != NULL) {
        if (_delay == 0) {
            _publisher->publish(MqttMsg(_value));
        }
        
        _delay++;
        if (_delay == 1000) {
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