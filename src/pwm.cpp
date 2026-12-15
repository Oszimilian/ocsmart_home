#include "gpio.h"
#include "handle.h"

int pwm_rcc_init_from_pinid(pin_t pin_id) {
    int ret = 0;

    switch (pin_id) {
        case PIN('A', 3):
        case PIN('B', 3):
        case PIN('B', 10):
        case PIN('A', 5):
            __HAL_RCC_TIM2_CLK_ENABLE();
            break;

        case PIN('B', 4):
        case PIN('C', 8):
        case PIN('C', 9):
        case PIN('C', 6):
            __HAL_RCC_TIM3_CLK_ENABLE();
            break;

        case PIN('D', 12):
        case PIN('D', 13):
        case PIN('D', 14):
        case PIN('D', 15):
            __HAL_RCC_TIM4_CLK_ENABLE();
            break;

        case PIN('E', 9):
        case PIN('E', 11):
        case PIN('E', 13):
        case PIN('E', 14):
            __HAL_RCC_TIM1_CLK_ENABLE();
            break;

        default: 
            ret = -1;
            break;

    }

    return ret;
}

int pwm_get_tim_from_pinid(pin_t pin_id, uint32_t *tim) {
    int ret = 0;

    switch(pin_id) {

        case PIN('A', 3): *tim = (uint32_t)TIM2; break; //CH4
        case PIN('B', 3): *tim = (uint32_t)TIM2; break; //CH2
        case PIN('B', 10): *tim = (uint32_t)TIM2; break; //CH3
        case PIN('B', 4): *tim = (uint32_t)TIM3; break; //CH1
        case PIN('C', 8): *tim = (uint32_t)TIM3; break; //CH3
        case PIN('C', 9): *tim = (uint32_t)TIM3; break; //CH4
        case PIN('C', 6): *tim = (uint32_t)TIM3; break; //CH1
        case PIN('D', 12): *tim = (uint32_t)TIM4; break; //CH1
        case PIN('D', 13): *tim = (uint32_t)TIM4; break; //CH2
        case PIN('D', 14): *tim = (uint32_t)TIM4; break; //CH3
        case PIN('D', 15): *tim = (uint32_t)TIM4; break; //CH4
        case PIN('E', 9): *tim = (uint32_t)TIM1; break; //CH1
        case PIN('E', 11): *tim = (uint32_t)TIM1; break; //CH2
        case PIN('E', 13): *tim = (uint32_t)TIM1; break; //CH3
        case PIN('E', 14): *tim = (uint32_t)TIM1; break; //CH4
        case PIN('A', 5): *tim = (uint32_t)TIM2; break;

        default:
            ret = -1;
            break;
    }

    return ret;

} 


int pwm_get_channel_from_pinid(pin_t pin_id, uint32_t *channel) {
    int ret = 0;

    switch(pin_id) {
        case PIN('B', 4):
        case PIN('D', 12):
        case PIN('E', 9):
        case PIN('C', 6):
        case PIN('A', 5):
            *channel = (uint32_t)TIM_CHANNEL_1; 
            break;

        case PIN('A', 3):
        case PIN('C', 9):
        case PIN('D', 15):
        case PIN('E', 14):
            *channel = (uint32_t)TIM_CHANNEL_4; 
            break;

        case PIN('B', 3):
        case PIN('D', 13):
        case PIN('E', 11):
            *channel = (uint32_t)TIM_CHANNEL_2; 
            break;
        
        case PIN('B', 10):
        case PIN('C', 8):
        case PIN('D', 14):
        case PIN('E', 13):
            *channel = (uint32_t)TIM_CHANNEL_3; 
            break;
        

        default:
            ret = -1;
            break;
    }

    return ret;
} 

int pwm_init(pin_t pin_id, uint32_t frequency) {
    int ret = 0;

    TIM_OC_InitTypeDef pwm = {0};
    static TIM_HandleTypeDef timer = {0};
    uint32_t channel;
    uint32_t tim;

    ret = gpio_init(pin_id, PWM);
    HANDLE_EXIT(ret);

    /* INIT TIMER */
    ret = pwm_rcc_init_from_pinid(pin_id);
    HANDLE_EXIT(ret);

    ret = pwm_get_tim_from_pinid(pin_id, &tim);
    HANDLE_EXIT(ret);

    timer.Instance = (TIM_TypeDef*)tim;
    timer.Init.Prescaler = 60 - 1;     // 84 MHz / 84 = 1 MHz
    timer.Init.CounterMode = TIM_COUNTERMODE_UP;
    timer.Init.Period = 1001 - 1;      // 1 MHz / 1000 = 1 kHz PWM
    timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    
    ret = HAL_TIM_PWM_Init(&timer);
    HANDLE_EXIT(ret);


    /* INIT OC */
    pwm.OCMode = TIM_OCMODE_PWM1;
    pwm.Pulse = 500;
    pwm.OCPolarity = TIM_OCPOLARITY_HIGH;
    pwm.OCFastMode = TIM_OCFAST_DISABLE;

    ret = pwm_get_channel_from_pinid(pin_id, &channel);
    HANDLE_EXIT(ret);

    ret = HAL_TIM_PWM_ConfigChannel(&timer, &pwm, channel);
    HANDLE_EXIT(ret);

    ret = HAL_TIM_PWM_Start(&timer, channel);
    HANDLE_EXIT(ret);


    return ret;
}

int pwm_write(pin_t pin_id, uint16_t value) {
    int ret = 0;

    uint32_t tim;
    uint32_t channel;

    ret = pwm_get_tim_from_pinid(pin_id, &tim);
    HANDLE_EXIT(ret);

    ret = pwm_get_channel_from_pinid(pin_id, &channel);
    HANDLE_EXIT(ret);

    if (value >= 0 && value <= 1000) {
        TIM_TypeDef* tmp = (TIM_TypeDef*)tim;
        switch(channel) {
            case TIM_CHANNEL_1: tmp->CCR1 = value; break;
            case TIM_CHANNEL_2: tmp->CCR2 = value; break;
            case TIM_CHANNEL_3: tmp->CCR3 = value; break;
            case TIM_CHANNEL_4: tmp->CCR4 = value; break;
        }
    } else {
        ret = -1;
    }

    return ret;
}
