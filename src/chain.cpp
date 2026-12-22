#include "chain.h"
#include "pwm.h"

#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(chain, LOG_LEVEL_INF);

Chain::Chain(Output pwm_a, Output pwm_b, MyMqtt *mymqtt, std::string name, uint8_t max_value, pin_t oc_i, Output oc_o) :
    _pwm_a(pwm_a),
    _pwm_b(pwm_b),
    _mqtt(mymqtt),
    _name(name),
    _value(0),
    _polarity(false),
    _max_value(max_value),
    _oc_i(oc_i),
    _oc_o(oc_o)
{

}

int Chain::update() {
    int ret = 0;

    bool oc;

    ret = gpio_read(_oc_i, &oc);
    HANDLE_EXIT(ret);

    /*
    if (_oc_i) {
        _oc_o.set(1);
    } else {
        _oc_o.set(0);
    }
        */

    if (_polarity == true) {
        _pwm_a.set(_value);
        _pwm_b.set(0);
        _polarity = false;

    } else {
        _pwm_a.set(0);
        _pwm_b.set(_value);
        _polarity = true;
    }

    _pwm_a.update();
    _pwm_b.update();
    //_oc_o.update();



    if (_mqtt != NULL) {
        if (delay == 0) {
            _publisher->publish(MqttMsg(_value));
        }
        
        delay++;
        if (delay == 1000) {
            delay = 0;
        }
    }

    return ret;
}

int Chain::init(int max_pwm) {
    int ret = 0;

    ret = _pwm_a.init(max_pwm);
    HANDLE_EXIT(ret);

    ret = _pwm_b.init(max_pwm);
    HANDLE_EXIT(ret);

    ret = _oc_o.init(100);
    HANDLE_EXIT(ret);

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

        LOG_INF("%s = %d", _name.c_str(), msg_value);

        return 0;
    });
        

    ret = gpio_init(_oc_i, INPUT);
    HANDLE_EXIT(ret);

    return ret;
}

int Chain::set(uint8_t value) {
    int ret = 0;
    if (value >= 0 && value <= _max_value) {
            _value = value;
    } else {
        ret = -1;
    }
    return ret;
}