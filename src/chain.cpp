#include "chain.h"
#include "pwm.h"

Chain::Chain(Output pwm_a, Output pwm_b, MyMqtt *mymqtt, std::string name) :
    _pwm_a(pwm_a),
    _pwm_b(pwm_b),
    _mqtt(mymqtt),
    _name(name),
    _value(0),
    _polarity(false)
{

}

int Chain::update() {
    int ret = 0;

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
        

    return ret;
}

int Chain::set(uint8_t value) {
    _value = value;
}