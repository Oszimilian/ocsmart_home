#ifndef _CHAIN_H_
#define _CHAIN_H_

#include "gpio.h"
#include "handle.h"
#include "output.h"
#include "MyMqtt.h"
#include <string>
#include "debounce.h"

class Chain {
    public:
        Chain(Output pwm_a, Output pwm_b, MyMqtt *mymqtt, std::string name, pin_t up, pin_t down, uint8_t max_value, pin_t oc_i, Output oc_o);

        int init(int max_pwm);

        int update();
        int set(uint8_t value);

    private:
        MyMqtt* _mqtt;
        MyMqttPublish *_publisher;  
        std::string _name;


        Output _pwm_a;
        Output _pwm_b;
        

        pin_t _up;
        pin_t _down;
        Debounce _debounce;

        pin_t _oc_i;
        Output _oc_o;

        uint8_t _value;
        uint8_t _max_value;

        
    
        bool _polarity;
        uint16_t delay = 0;
};

#endif