#include "pwm_compre.h"

int ratio_buttons[4]={12,13,14,15};
//PARAMETROS DEL COMPRE
volatile int ratio = 1; 
const int THRESHOLD = 800; // Umbral (sobre el nivel de silencio de 2048)
volatile int envelope_raw = 0;
const int ATTACK = 7; 
const int RELEASE = 10;

//STM @72MHz
void SysClock_Config_72MHz(void) {
    
    // Habilitar el cristal externo (HSE)
    RCC->CR |= RCC_CR_HSEON; 
    
    while (!(RCC->CR & RCC_CR_HSERDY));

    // latencia de la memoria FLASH
    // (Necesario para > 48 MHz)
    FLASH->ACR |= FLASH_ACR_PRFTBE;       // Habilitar el prefetch buffer
    FLASH->ACR &= ~(FLASH_ACR_LATENCY);   // Limpiar los bits de latencia
    FLASH->ACR |= FLASH_ACR_LATENCY_2;    // Configurar 2 wait states (WS)

    // Configurar los divisores de los buses
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;
    // PCLK2  = HCLK / 1 = 72 MHz (Bus de USART1, SPI1, GPIOs)
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV1;
    // PCLK1 = HCLK / 2 = 36 MHz (Bus de USART2, I2C1)
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV2;

    RCC->CFGR &= ~(RCC_CFGR_PLLMULL | RCC_CFGR_PLLSRC); // Limpiar bits
    RCC->CFGR |= RCC_CFGR_PLLMULL9; // Multiplicador x9 (8 MHz * 9 = 72 MHz)
    RCC->CFGR |= RCC_CFGR_PLLSRC;   // Usar HSE (8 MHz) como fuente del PLL

    RCC->CR |= RCC_CR_PLLON;
    
    while (!(RCC->CR & RCC_CR_PLLRDY));

    // Cambiar clk del sistema (SYSCLK) al PLL que se configuró arriba para que sea mar rapido
    RCC->CFGR &= ~(RCC_CFGR_SW); // Limpiar bits
    RCC->CFGR |= RCC_CFGR_SW_PLL; // Seleccionar PLL
    
    // Esperar a que el cambio se complete
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}
volatile uint32_t msTicks = 0; // Variable global para el conteo

// Interrupción de SysTick (se llama cada 1ms)
void SysTick_Handler(void) {
    msTicks++;
}

int main(void){
    pwm_audio_init();
    adc_init();
    sampling_timer();
    while(1){
        for(int i=0;i<4;i++){
            if (!(GPIOB->IDR & (1<<ratio_buttons[i]))) ratio = (i+1);  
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
        if (sample < 0) (abs_sample = -sample); // Si es negativo, lo invertimos para hacerlo positivo
         else abs_sample = sample;  // Si ya es positivo o cero, lo dejamos igual
        
        // Detector de envolvente
        int32_t target = (abs_sample << 16); 
        if(target > envelope_raw) envelope_raw += ((target-envelope_raw)>>ATTACK); //divido por 128 (opt)
        else envelope_raw += ((target-envelope_raw)>>RELEASE); //divido por 1024
        int32_t envelope_se = (envelope_raw>>16);
        // GU =1024
        int32_t gain = 1024;

        if (envelope_se > THRESHOLD){
            int32_t over_threshold = envelope_se - THRESHOLD; //calculo exceso del umbral
            int32_t over3h_compress = over_threshold >> ratio; //reducción segun ratio
            int32_t envolvente_final = THRESHOLD + over3h_compress; //calculo de envolvente final total
            gain = ((envolvente_final << 10) / envelope_se);
        }
        //Aplico el GR
        int32_t output_sample = ((sample*gain)>>10);
        // Recentro y convierto a 8b
        // (sample + 2048)  devuelve al rango 0-4095, >> 4 nos da 0-255
        TIM2->CCR1 = (uint8_t)((output_sample + 2048) >> 4);
    }
}