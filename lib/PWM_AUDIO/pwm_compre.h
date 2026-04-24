#ifndef PWM_COMPRE_H
#define PWM_COMPRE_H

#include "stm32f103xb.h"

void pwm_audio_init(void);
void pwm_sample_w(uint8_t muestra);
void adc_init(void);
void sampling_timer(void);

#endif