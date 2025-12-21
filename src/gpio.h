#ifndef _GPIO_H_
#define _GPIO_H_

#include <inttypes.h>
#include <soc.h>

typedef uint16_t pin_t;

enum pin_option_t {
    INPUT = GPIO_MODE_INPUT,
    OUTPUT = GPIO_MODE_OUTPUT_PP,
    PWM = GPIO_MODE_AF_PP
};

enum ouput_option_t {
    GPIO_ON,
    GPIO_OFF,
    GPIO_TOGGLE
};

#define BIT(x) (1UL << (x))
#define PIN(bank, num) ((((bank) - 'A') << 8) | (num))
#define PINNO(pin) (pin & 0xFF)
#define PINBANK(pin) (pin >> 8)


int gpio_get_pin_from_pinid(pin_t pin_id, uint32_t* pin);
int gpio_get_bank_from_pinid(pin_t pin_id, uint32_t *bank);
int pwm_get_af_from_pinid(pin_t pin_id, uint32_t* af);
int gpio_write(pin_t pin_id, uint8_t value);
int gpio_init(pin_t pin_id, pin_option_t option);
int gpio_read(pin_t pin_id, bool *value);

#endif