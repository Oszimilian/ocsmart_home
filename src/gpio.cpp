#include "gpio.h"
#include "handle.h"

int gpio_get_pin_from_pinid(pin_t pin_id, uint32_t* pin) {
    int ret = 0;
    uint16_t pin_number = PINNO(pin_id);

    switch (pin_number) {
        case 0:  *pin = GPIO_PIN_0;  break;
        case 1:  *pin = GPIO_PIN_1;  break;
        case 2:  *pin = GPIO_PIN_2;  break;
        case 3:  *pin = GPIO_PIN_3;  break;
        case 4:  *pin = GPIO_PIN_4;  break;
        case 5:  *pin = GPIO_PIN_5;  break;
        case 6:  *pin = GPIO_PIN_6;  break;
        case 7:  *pin = GPIO_PIN_7;  break;
        case 8:  *pin = GPIO_PIN_8;  break;
        case 9:  *pin = GPIO_PIN_9;  break;
        case 10: *pin = GPIO_PIN_10; break;
        case 11: *pin = GPIO_PIN_11; break;
        case 12: *pin = GPIO_PIN_12; break;
        case 13: *pin = GPIO_PIN_13; break;
        case 14: *pin = GPIO_PIN_14; break;
        case 15: *pin = GPIO_PIN_15; break;
        default: ret = -1;           break;
    }

    return ret;
}



int gpio_get_bank_from_pinid(pin_t pin_id, uint32_t *bank)
{
    int ret = 0;
    uint16_t pin_bank = PINBANK(pin_id);

    switch (pin_bank) {
        case 0:  *bank = (uint32_t)GPIOA; break;
        case 1:  *bank = (uint32_t)GPIOB; break;
        case 2:  *bank = (uint32_t)GPIOC; break;
        case 3:  *bank = (uint32_t)GPIOD; break;
        case 4:  *bank = (uint32_t)GPIOE; break;
        case 5:  *bank = (uint32_t)GPIOF; break;
        case 6:  *bank = (uint32_t)GPIOG; break;
        case 7:  *bank = (uint32_t)GPIOH; break;
        case 8:  *bank = (uint32_t)GPIOI; break;
        case 9:  *bank = (uint32_t)GPIOJ; break;
        default: ret =  -1;
    }

    return ret;
}


int pwm_get_af_from_pinid(pin_t pin_id, uint32_t* af) {
    int ret = 0;

    switch(pin_id) {
        //case PIN('A', 2): Geht nicht weil Ethernet
        case PIN('A', 3): *af = GPIO_AF1_TIM2; break; //CH4
        case PIN('B', 3): *af = GPIO_AF1_TIM2; break; //CH2
        case PIN('B', 10): *af = GPIO_AF1_TIM2; break; //CH3
        case PIN('B', 4): *af = GPIO_AF2_TIM3; break; //CH1
        case PIN('C', 8): *af = GPIO_AF2_TIM3; break; //CH3
        case PIN('C', 9): *af = GPIO_AF2_TIM3; break; //CH4
        case PIN('C', 6): *af = GPIO_AF2_TIM3; break;
        case PIN('D', 12): *af = GPIO_AF2_TIM4; break; //CH1
        case PIN('D', 13): *af = GPIO_AF2_TIM4; break; //CH2
        case PIN('D', 14): *af = GPIO_AF2_TIM4; break; //CH3
        case PIN('D', 15): *af = GPIO_AF2_TIM4; break; //CH4
        case PIN('E', 9): *af = GPIO_AF1_TIM1; break; //CH1
        case PIN('E', 11): *af = GPIO_AF1_TIM1; break; //CH2
        case PIN('E', 13): *af = GPIO_AF1_TIM1; break; //CH3
        case PIN('E', 14): *af = GPIO_AF1_TIM1; break; //CH4
        case PIN('A', 5): *af = GPIO_AF1_TIM2; break;


        default:
            ret = -1;
            break;
    }

    return ret;
}

int gpio_rcc_init_from_pinid(pin_t pin_id) {
    int ret = 0;
    uint16_t pin_bank = PINBANK(pin_id);

    switch(pin_bank) {
        case 0: __HAL_RCC_GPIOA_CLK_ENABLE(); break;
        case 1: __HAL_RCC_GPIOB_CLK_ENABLE(); break;
        case 2: __HAL_RCC_GPIOC_CLK_ENABLE(); break;
        case 3: __HAL_RCC_GPIOD_CLK_ENABLE(); break;
        case 4: __HAL_RCC_GPIOE_CLK_ENABLE(); break;
        case 5: __HAL_RCC_GPIOF_CLK_ENABLE(); break;
        case 6: __HAL_RCC_GPIOG_CLK_ENABLE(); break;
        case 7: __HAL_RCC_GPIOH_CLK_ENABLE(); break;
        case 8: __HAL_RCC_GPIOI_CLK_ENABLE(); break;
        case 9: __HAL_RCC_GPIOJ_CLK_ENABLE(); break;
        default: ret = -1; break;
    }

    return ret;
}

int gpio_init(pin_t pin_id, pin_option_t option) {
    int ret = 0;
    uint32_t pin = 0;
    uint32_t bank = 0;
    uint32_t af = 0;
    GPIO_InitTypeDef gpio = {0};

    ret = gpio_rcc_init_from_pinid(pin_id);
    HANDLE_EXIT(ret);

    ret = gpio_get_pin_from_pinid(pin_id, &pin);
    HANDLE_EXIT(ret);

    ret = gpio_get_bank_from_pinid(pin_id, &bank);
    HANDLE_EXIT(ret);



    gpio.Pin = pin;

    
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;

    switch(option) {
        case PWM: 
            {
                ret = pwm_get_af_from_pinid(pin_id, &af);
                HANDLE_EXIT(ret);
                gpio.Mode = GPIO_MODE_AF_PP;
                gpio.Alternate = af;
            }
            break;

        case OUTPUT:
            gpio.Mode = GPIO_MODE_OUTPUT_PP;
            break;

        case INPUT:
            gpio.Pull = GPIO_PULLUP;
            gpio.Mode = GPIO_MODE_INPUT;
            break;

        default:
            ret = -1;
            break;
    }


    HAL_GPIO_Init((GPIO_TypeDef *)bank, &gpio);

    return ret;
}




int gpio_write(pin_t pin_id, uint8_t value) {
    int ret = 0;

    uint32_t pin = 0;
    uint32_t bank = 0;

    ret = gpio_get_pin_from_pinid(pin_id, &pin);
    HANDLE_EXIT(ret);

    ret = gpio_get_bank_from_pinid(pin_id, &bank);
    HANDLE_EXIT(ret);

    switch(value) {
        case GPIO_ON: HAL_GPIO_WritePin((GPIO_TypeDef *)bank, pin, GPIO_PIN_SET); break;
        case GPIO_OFF: HAL_GPIO_WritePin((GPIO_TypeDef *)bank, pin, GPIO_PIN_RESET); break;
        case GPIO_TOGGLE: HAL_GPIO_TogglePin((GPIO_TypeDef *)bank, pin); break;
        default: ret = -1; break;
    }

    return ret;
}

int gpio_read(pin_t pin_id, bool *value) {
    int ret = 0;

    uint32_t pin = 0;
    uint32_t bank = 0;

    ret = gpio_get_pin_from_pinid(pin_id, &pin);
    HANDLE_EXIT(ret);

    ret = gpio_get_bank_from_pinid(pin_id, &bank);
    HANDLE_EXIT(ret);

    if (HAL_GPIO_ReadPin((GPIO_TypeDef *)bank, pin) == GPIO_PIN_SET) {
        *value = false;
    } else {
        *value = true;
    }

    return ret;
}