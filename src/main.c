#include "pwm_compre.h"
#include "math.h"
volatile float ratio = 1.0f; 
const int THRESHOLD = 800; // Umbral (sobre el nivel de silencio de 2048)
int ratio_buttons[4]={12,13,14,15};
const float ATTACK = 0.01f; 
const float RELEASE = 0.001f;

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
        // SEGUIDOR DE ENVOLVENTE
        if((float)abs_sample > envelope) evelope += ATTACK * ((float)abs_sample - evelope); //ATACK
        else evelope += RELEASE * ((float)abs_sample - evelope); //RELEASE
        // CALCULO GAIN REDUCTION
        float gain = 1.0f // GU

        if (envelope > THRESHOLD){
            float over_threshold = envelope - THRESHOLD; //calculo exceso del umbral
            float over3h_compress = over_threshold / ratio; //reducción segun ratio
            float envolvente_final = THRESHOLD + ever3h_compress; //calculo de envolvente final total
            gain = envolvente_final / envelope;
        }
        //Aplico el GR
        int32_t output_sample = (int32_t) ((float)sample*gain);
        // Recentro y convierto a 8b
        // (sample + 2048)  devuelve al rango 0-4095, >> 4 nos da 0-255
        TIM2->CCR1 = (uint8_t)((output_sample + 2048) >> 4);
    }
}