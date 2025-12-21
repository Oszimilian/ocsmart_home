#ifndef _PWM_H_
#define _PWM_H_

int pwm_init(pin_t pin_id, uint32_t frequency);

int pwm_write(pin_t pin_id, uint16_t value);

#endif