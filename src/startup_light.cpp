#include "gpio.h"

#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(startup_light, LOG_LEVEL_INF);

#define STEP_TIME_MS 120

struct FrontLed {
    pin_t pin;
    const char *name;
};

// All LEDs on the front, sorted by their position from left to right
// PF2, PG0 and PG15 do not exist on the STM32H755ZI (LQFP144 with SMPS), so
// V74, V73 and V79 stay dark until these signals are wired to other pins
static const FrontLed leds[] = {
    {PIN('C', 10), "V77 Status duo"},
    {PIN('C', 12), "V64 Q2"},
    {PIN('D', 2),  "V66 Q4"},
    {PIN('F', 6),  "V76 Chain"},
    {PIN('F', 7),  "V75 Overcurrent"},
    {PIN('A', 15), "V72 Q10"},
    {PIN('A', 4),  "V71 Q9"},
    {PIN('E', 2),  "V70 Q8"},
    {PIN('E', 3),  "V68 Q6"},
    {PIN('E', 4),  "V69 Q7"},
    {PIN('E', 5),  "V67 Q5"},
    {PIN('F', 2),  "V74 Q12"},
    {PIN('F', 8),  "V65 Q3"},
    {PIN('D', 1),  "V62 Status 2"},
    {PIN('F', 9),  "V63 Q1"},
    {PIN('D', 0),  "V61 Status 1"},
    {PIN('G', 0),  "V73 Q11"},
    {PIN('G', 15), "V79 Debug"},
};

static const int led_count = sizeof(leds) / sizeof(leds[0]);

// The second side of the two-color LED V77
static const pin_t duo_other_side = PIN('C', 11);

// gpio_read() is made for buttons and returns true for a low level
static bool is_high(pin_t pin) {
    bool low = true;
    gpio_read(pin, &low);
    return !low;
}

static void show(int pos, bool check) {
    gpio_write(leds[pos].pin, GPIO_ON);
    k_msleep(STEP_TIME_MS);

    // Exactly this one pin has to be high, otherwise there is a short
    for (int i = 0; check && i < led_count; i++) {
        bool high = is_high(leds[i].pin);
        if (i == pos && !high) {
            LOG_ERR("%s: pin stays low", leds[i].name);
        }
        else if (i != pos && high) {
            LOG_ERR("%s: pin is high together with %s", leds[i].name, leds[pos].name);
        }
    }

    gpio_write(leds[pos].pin, GPIO_OFF);
}

/**
 * Runs once from left to right and back before anything else starts.
 * It is no part of main(), because main() waits for the network link.
 */
static int startup_light(void) {
    for (int i = 0; i < led_count; i++) {
        gpio_init(leds[i].pin, OUTPUT);
        gpio_write(leds[i].pin, GPIO_OFF);
    }
    gpio_init(duo_other_side, OUTPUT);
    gpio_write(duo_other_side, GPIO_OFF);

    for (int i = 0; i < led_count; i++) {
        show(i, true);
    }
    for (int i = led_count - 2; i >= 0; i--) {
        show(i, false);
    }

    LOG_INF("Startup light finished, %d LEDs", led_count);
    return 0;
}

SYS_INIT(startup_light, APPLICATION, 0);
