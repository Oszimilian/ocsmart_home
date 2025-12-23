#ifndef _CHAIN_H_
#define _CHAIN_H_

#include "gpio.h"
#include "handle.h"
#include "output.h"
#include "MyMqtt.h"
#include <string>

class Chain {
    public:
        Chain(Output pwm_a, Output pwm_b, MyMqtt *mymqtt, std::string name);

        int init(int max_pwm);

        int update();
        int set(uint8_t value);

    private:
        Output _pwm_a;
        Output _pwm_b;
        MyMqtt* _mqtt;
        std::string _name;

        uint8_t _value;
        MyMqttPublish *_publisher;
    
        bool _polarity;
        uint16_t delay = 0;
};

#endif