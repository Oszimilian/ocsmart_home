#include "onoff.h"
#include "handle.h"

OnOff::OnOff(MyMqtt* mqtt, pin_t on, pin_t off, 
             std::function<void()> on_callback, 
             std::function<void()> off_callback) :
    _mqtt(mqtt),
    _on(on),
    _off(off),
    _on_callback(on_callback),
    _off_callback(off_callback)
{
}

int OnOff::init() {
    int ret = 0;

    
    ret = gpio_init(_on, INPUT);
    HANDLE_EXIT(ret);

    ret = gpio_init(_off, INPUT);
    HANDLE_EXIT(ret);
    
    
	_mqtt->add_subscriber("on", [this](const MqttMsg& msg) {
        _on_callback();
		return 0;
	});

	_mqtt->add_subscriber("off", [this](const MqttMsg& msg) {
        _off_callback();
		return 0;
	});

    ret = _debounce.add(_on);
    HANDLE_EXIT(ret);

    ret = _debounce.add(_off);
    HANDLE_EXIT(ret);
    

    return ret;
}

int OnOff::update() {
    int ret = 0;

    bool on, off;
    
    _debounce.update();

    ret = _debounce.get(_on, &on);
    HANDLE_EXIT(ret);

    ret = _debounce.get(_off, &off);
    HANDLE_EXIT(ret);

    if (on && !off) {
        _on_callback();
    }
    else if (!on && off) {
        _off_callback();
    }

    return ret;

}