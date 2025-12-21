#ifndef _OUTPUT_H_
#define _OUTPUT_H_




#include "MyMqtt.h"
#include <string>
#include <inttypes.h>

typedef uint16_t pin_t;



class Output {
    public:
        Output(pin_t output, pin_t signal, MyMqtt *mqtt, std::string name);
        int set(uint16_t value);
        void select();
        void deselct();
        void toggle();
        int init();
        void update();

    private:
        pin_t _output;
        pin_t _signal;
        std::string _name;
        MyMqtt *_mqtt;
        MyMqttPublish *_publisher;
        uint8_t _value;

};


#endif