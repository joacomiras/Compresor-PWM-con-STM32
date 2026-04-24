#include "pwm_compre.h"
#include "math.h"
volatile float ratio = 1.0f; 
const int THRESHOLD = 800; // Umbral (sobre el nivel de silencio de 2048)
int ratio_buttons[4]={12,13,14,15};

int main(void){
    pwm_audio_init();
    adc_init();
    sampling_timer();
    while(1){
        for(int i=0;i<4;i++){
            if (!(GPIOB->IDR & (1<<ratio_buttons[i]))) ratio = pow(2,(i+1));  
        }
    }
    return 0;
}

void TIM3_IRQHandler(void) {
    if (TIM3->SR & TIM_SR_UIF) {
        TIM3->SR &= ~TIM_SR_UIF;

        // leo adc
        ADC1->CR2 |= ADC_CR2_ADON; 
        while(!(ADC1->SR & ADC_SR_EOC));
        uint16_t adc_raw = ADC1->DR;

        // convierto a audio con +/-
        // pico positivo +2047 ; negativo -2048
        int32_t sample = (int32_t)adc_raw - 2048;

        // detecto el valor absoluto (envolvente instantánea)
        int32_t abs_sample;
        if (sample < 0) abs_sample = -sample; // Si es negativo, lo invertimos para hacerlo positivo
         else abs_sample = sample;  // Si ya es positivo o cero, lo dejamos igual

        // LOGICA DE COMPRESIÓN
        if (abs_sample > THRESHOLD) {
            int32_t exceso = abs_sample - THRESHOLD;
            // reduzco el exceso según el ratio
            int32_t exceso_comprimido = (int32_t)(exceso / ratio);
            int32_t nueva_amplitud = THRESHOLD + exceso_comprimido;

            // mantengo el signo original de la muestra
            if (sample < 0) sample = -nueva_amplitud;
            else sample = nueva_amplitud;
        }

        // Recentro y convierto a 8b
        // (sample + 2048)  devuelve al rango 0-4095, >> 4 nos da 0-255
        TIM2->CCR1 = (uint8_t)((sample + 2048) >> 4);
    }
}