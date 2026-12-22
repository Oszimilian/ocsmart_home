#ifndef _TUI_H_
#define _TUI_H_

#include "cross.h"
#include "MyMqtt.h"
#include <functional>

struct TuiConfig {
    Cross *cross;
    MyMqtt *mqtt;
    std::function<void()> all_on;
    std::function<void()> all_off;
};

/**
 * Starts the terminal UI on the serial console (115200 baud, 80x24).
 * It uses the same selection as the buttons, so the LEDs follow the TUI.
 */
int tui_start(const TuiConfig &config);

#endif
