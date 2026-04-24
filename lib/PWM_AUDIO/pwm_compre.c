#include "pwm_compre.h"

void pwm_audio_init(void) {
    // clk para el TIM2 
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;

    // PA0 como AFIO Push-Pull @50MHz (output del TIM2_CH1)
    GPIOA->CRL &= ~(0xF<<0); 
    // MODE0 = 11 CNF0 = 10
    GPIOA->CRL |= (0xE<<0);

    //Configurar la base de tiempo del Timer PSC y ARR
    TIM2->PSC = 0;      // Prescaler = 1
    TIM2->ARR = 255;    // Resolución de 8 bits 

    //Configurar el modo PWM 
    TIM2->CCMR1 |= TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2; 
    TIM2->CCMR1 |= (0x6<<4); //PWM1 OC1M 110 -> CH1 como PWM1
    TIM2->CCMR1 |= (0x3); //habilito la precarga para aplicar cambios

    TIM2->CCER |= (0x1); //Habilito la salida del CH1
    TIM2->CR1 |= (0x1); //Habilito contador del timer

    TIM2->CR1 |= TIM_CR1_CEN; //Habilito contador del timer
}

// Función para escribir tu muestra de audio
void pwm_sample_w(uint8_t muestra) {
    
}

void adc_init(void) {
    // clk para el ADC1
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN | RCC_APB2ENR_IOPAEN;
    
    // prescaler para que quede en 12MHz
    RCC->CFGR |= RCC_CFGR_ADCPRE_DIV6;

    GPIOA->CRL &= ~(0xF<<1);
    GPIOA->CRL |= (0x0<<1); //entrada analógica

    ADC1->SQR3 = 1; // pongo el canal en la secuencia para leerlo (CH1)

    ADC1->CR2 |= ADC_CR2_ADON; // Prendo el adc
    
    // calibro
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    while(ADC1->CR2 & ADC_CR2_RSTCAL);
    ADC1->CR2 |= ADC_CR2_CAL;
    while(ADC1->CR2 & ADC_CR2_CAL);
}

void sampling_timer(void){
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    // Para una fm=44.1kHz con clk= 72MHz:
    // fm = 72MHz / ((PSC+1) * (ARR+1))
    // Si PSC = 0, ARR = 1632 -> ~44.09 KHz
    TIM3->PSC = 0;
    TIM3->ARR = 1632;

    TIM3->DIER |= TIM_DIER_UIE; // habilita la interrupcion por actualización
    NVIC_EnableIRQ(TIM3_IRQn);
    TIM3->CR1 |= TIM_CR1_CEN;

}
