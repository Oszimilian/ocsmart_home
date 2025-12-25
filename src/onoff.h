#ifndef _ON_OFF_H_
#define _ON_OFF_H_

#include "gpio.h"
#include "MyMqtt.h"
#include <functional>
#include "debounce.h"

class OnOff {
    public:
        OnOff(MyMqtt* mqtt, pin_t on, pin_t off, 
              std::function<void()> on_callback, 
              std::function<void()> off_callback);
        
        int init();
        int update();

    private:
        MyMqtt* _mqtt;
        pin_t _on;
        pin_t _off;
        std::function<void()> _on_callback;
        std::function<void()> _off_callback;
        Debounce _debounce;
};

#endif