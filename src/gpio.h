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

/*
pwm_pin_map_t pwm_pin_map[] = {


{ PIN('E', 9),  GPIO_AF1_TIM1, TIM1, TIM_CHANNEL_1 },
{ PIN('E',11),  GPIO_AF1_TIM1, TIM1, TIM_CHANNEL_2 },
{ PIN('E',13),  GPIO_AF1_TIM1, TIM1, TIM_CHANNEL_3 },
{ PIN('E',14),  GPIO_AF1_TIM1, TIM1, TIM_CHANNEL_4 },

{ PIN('A', 8),  GPIO_AF1_TIM1, TIM1, TIM_CHANNEL_1 },
{ PIN('A', 9),  GPIO_AF1_TIM1, TIM1, TIM_CHANNEL_2 },
{ PIN('A',10),  GPIO_AF1_TIM1, TIM1, TIM_CHANNEL_3 },
{ PIN('A',11),  GPIO_AF1_TIM1, TIM1, TIM_CHANNEL_4 },

{ PIN('A', 0),  GPIO_AF1_TIM2, TIM2, TIM_CHANNEL_1 },
{ PIN('A', 1),  GPIO_AF1_TIM2, TIM2, TIM_CHANNEL_2 },
{ PIN('A', 2),  GPIO_AF1_TIM2, TIM2, TIM_CHANNEL_3 },
{ PIN('A', 3),  GPIO_AF1_TIM2, TIM2, TIM_CHANNEL_4 },

{ PIN('A',15),  GPIO_AF1_TIM2, TIM2, TIM_CHANNEL_1 },
{ PIN('B', 3),  GPIO_AF1_TIM2, TIM2, TIM_CHANNEL_2 },
{ PIN('B',10),  GPIO_AF1_TIM2, TIM2, TIM_CHANNEL_3 },
{ PIN('B',11),  GPIO_AF1_TIM2, TIM2, TIM_CHANNEL_4 },

{ PIN('A', 6),  GPIO_AF2_TIM3, TIM3, TIM_CHANNEL_1 },
{ PIN('A', 7),  GPIO_AF2_TIM3, TIM3, TIM_CHANNEL_2 },
{ PIN('B', 0),  GPIO_AF2_TIM3, TIM3, TIM_CHANNEL_3 },
{ PIN('B', 1),  GPIO_AF2_TIM3, TIM3, TIM_CHANNEL_4 },

{ PIN('C', 6),  GPIO_AF2_TIM3, TIM3, TIM_CHANNEL_1 },
{ PIN('C', 7),  GPIO_AF2_TIM3, TIM3, TIM_CHANNEL_2 },
{ PIN('C', 8),  GPIO_AF2_TIM3, TIM3, TIM_CHANNEL_3 },
{ PIN('C', 9),  GPIO_AF2_TIM3, TIM3, TIM_CHANNEL_4 },

{ PIN('B', 6),  GPIO_AF2_TIM4, TIM4, TIM_CHANNEL_1 },
{ PIN('B', 7),  GPIO_AF2_TIM4, TIM4, TIM_CHANNEL_2 },
{ PIN('B', 8),  GPIO_AF2_TIM4, TIM4, TIM_CHANNEL_3 },
{ PIN('B', 9),  GPIO_AF2_TIM4, TIM4, TIM_CHANNEL_4 },

{ PIN('D',12),  GPIO_AF2_TIM4, TIM4, TIM_CHANNEL_1 },
{ PIN('D',13),  GPIO_AF2_TIM4, TIM4, TIM_CHANNEL_2 },
{ PIN('D',14),  GPIO_AF2_TIM4, TIM4, TIM_CHANNEL_3 },
{ PIN('D',15),  GPIO_AF2_TIM4, TIM4, TIM_CHANNEL_4 },


{ PIN('A', 0),  GPIO_AF2_TIM5, TIM5, TIM_CHANNEL_1 },
{ PIN('A', 1),  GPIO_AF2_TIM5, TIM5, TIM_CHANNEL_2 },
{ PIN('A', 2),  GPIO_AF2_TIM5, TIM5, TIM_CHANNEL_3 },
{ PIN('A', 3),  GPIO_AF2_TIM5, TIM5, TIM_CHANNEL_4 },


{ PIN('C', 6),  GPIO_AF3_TIM8, TIM8, TIM_CHANNEL_1 },
{ PIN('C', 7),  GPIO_AF3_TIM8, TIM8, TIM_CHANNEL_2 },
{ PIN('C', 8),  GPIO_AF3_TIM8, TIM8, TIM_CHANNEL_3 },
{ PIN('C', 9),  GPIO_AF3_TIM8, TIM8, TIM_CHANNEL_4 },


{ PIN('H', 6),  GPIO_AF9_TIM12, TIM12, TIM_CHANNEL_1 },
{ PIN('H', 9),  GPIO_AF9_TIM12, TIM12, TIM_CHANNEL_2 },


{ PIN('A', 6),  GPIO_AF9_TIM13, TIM13, TIM_CHANNEL_1 },
{ PIN('F', 8),  GPIO_AF9_TIM13, TIM13, TIM_CHANNEL_1 },


{ PIN('A', 7),  GPIO_AF9_TIM14, TIM14, TIM_CHANNEL_1 },
{ PIN('F', 9),  GPIO_AF9_TIM14, TIM14, TIM_CHANNEL_1 },


{ PIN('A', 2),  GPIO_AF4_TIM15, TIM15, TIM_CHANNEL_1 },
{ PIN('A', 3),  GPIO_AF4_TIM15, TIM15, TIM_CHANNEL_2 },


{ PIN('B', 8),  GPIO_AF4_TIM16, TIM16, TIM_CHANNEL_1 },


{ PIN('B', 9),  GPIO_AF4_TIM17, TIM17, TIM_CHANNEL_1 },

};
*/
#endif