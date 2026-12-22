 /*
 PIR, HC-SR04 ultrasonic sensor, LDR, and the 3 external LEDs.
 
 PD1 PIR digital input
 PD2 HC-SR04 TRIG output(10ms)
 PA1 HC-SR04 ECHO input 
    
 PC1 LDR ADC1 analog input
 PD8 lock LED (green) output
 PD9 light LED (yellow) output
 PD11 alarm LED (red) output
*/

#include "project.h"

#define LDR_INVERT 1
#define DARK_ON_LEVEL 250    // brightness below this = dark
#define DARK_OFF_LEVEL 350    // brightness above this = light on
#define ECHO_TIMEOUT_US 30000  // no echo within 30 ms = nothing in range
#define NO_ECHO_CM 999    // value returned when nothing is in range
#define OUTPUT_ACTIVE_LOW 0 //PD8 and PD9 are using active high

static uint16_t last_distance = NO_ECHO_CM; // most recent measurement
static uint32_t last_measure_ms = 0; // when it was taken as SR04 needs atleast 60ms b/w measurements. 
static uint8_t dark = 0; 
static uint8_t ultra_on = 1; 
static uint8_t ldr_on = 1;
uint16_t ldr_level = 0; // latest LDR reading 
uint16_t ldr_brightness = 0; 

volatile uint32_t pir_edges = 0; 

//for PDx pin
static void output_set(uint32_t pin, uint8_t on)
{
    if ((on ? 1 : 0) != OUTPUT_ACTIVE_LOW) {
        GPIOD->BSRR = (1UL << pin); //set high
    }
    else {
        GPIOD->BSRR = (1UL << (pin + 16)); //set low
    }
}

//PIR ISR
void EXTI1_IRQHandler(void)
{
    EXTI->PR = (1UL << 1); // clear pending flag 
    pir_edges++;
}

void sensors_init(void)
{
    //enable clock for GPIO A C D
    RCC->AHB1ENR |= (1UL << 0) | (1UL << 2) | (1UL << 3);

    if (OUTPUT_ACTIVE_LOW) { 
        GPIOD->OTYPER |=  ((1UL << 8) | (1UL << 9)); //open-drain
    }
    else {                   
        GPIOD->OTYPER &= ~((1UL << 8) | (1UL << 9)); //PD8, PD9 - push-pull
    }

    output_set(8, 0);
    output_set(9, 0);

    GPIOD->BSRR = (1UL << (2 + 16)); // TRIG low

    GPIOD->OTYPER &= ~(1UL << 11); //PD11 - push-pull
    GPIOD->BSRR = (1UL << (11 + 16)); //set


    //PD2=PD8=PD9=PD11=01 - output
    //PD1=00 - input
    GPIOD->MODER &= ~((3UL << (1 * 2)) | (3UL << (2 * 2)) | (3UL << (8 * 2)) | (3UL << (9 * 2)) | (3UL << (11 * 2)));
    GPIOD->MODER |=  ((1UL << (2 * 2)) | (1UL << (8 * 2)) | (1UL << (9 * 2)) | (1UL << (11 * 2)));

    //PD1 configured with 10 - pull down resistor
    GPIOD->PUPDR &= ~(3UL << (1 * 2));
    GPIOD->PUPDR |=  (2UL << (1 * 2));

    
    //this part is for setting PD1 rising edge interrupt
    RCC->APB2ENR |= (1UL << 14); // SYSCFG clock enable for PD1 interrupt
    SYSCFG->EXTICR[0] = (SYSCFG->EXTICR[0] & ~(0xFUL << 4)) | (3UL << 4);
    EXTI->RTSR |=  (1UL << 1); //enable rising edge interrupt
    EXTI->FTSR &= ~(1UL << 1); //disable falling edge interrupt
    EXTI->PR    =  (1UL << 1); //clear pending intterupt                                       
    EXTI->IMR  |=  (1UL << 1); //unmask EXTI1        
    NVIC->ISER[0] = (1UL << EXTI1_IRQn);    

    
    GPIOA->MODER &= ~(3UL << (1 * 2));
    GPIOA->MODER |=  (2UL << (1 * 2)); // PA1 = 10 - alternate function
    GPIOA->AFR[0] &= ~(0xFUL << (1 * 4));
    GPIOA->AFR[0] |=  (1UL << (1 * 4)); 

    //TIM2 config
    RCC->APB1ENR |= (1UL << 0); // TIM2 clock enable
    TIM2->PSC = 83; //1us
    TIM2->ARR = 0xFFFFFFFF; //count till max value, then start from 0
    TIM2->CCMR1 &= ~(3UL << 8);
    TIM2->CCMR1 |=  (1UL << 8);              
    TIM2->CCER  |= (1UL << 4) | (1UL << 5) | (1UL << 7); 
    TIM2->EGR = 1; 
    TIM2->CR1 |= 1;

    //config ADC1
    GPIOC->MODER |= (3UL << (1 * 2)); // PC1 = 11 - analog 
    RCC->APB2ENR |= (1UL << 8); //ADC1 clock enable 
    ADC->CCR &= ~(3UL << 16);
    ADC->CCR |=  (1UL << 16); //84MHz / 4 = 21MHz
    ADC1->SMPR1 &= ~(7UL << 3);
    ADC1->SMPR1 |=  (4UL << 3);    
    ADC1->SQR3 = 11;                         
    ADC1->CR2 |= 1;                       
}

//for PIR
uint8_t presence_detected(void)
{
    return (GPIOD->IDR & (1UL << 1)) ? 1 : 0;
}

//for ultrasonic
uint16_t distance_cm(void)
{
    uint32_t t0;
    uint32_t rise;
    uint32_t fall;

    if (!ultra_on) {
        return NO_ECHO_CM;
    }

    if ((millis() - last_measure_ms) < 60) {
        return last_distance;
    }
    last_measure_ms = millis();

    (void)TIM2->CCR2;
    TIM2->SR &= ~((1UL << 2) | (1UL << 10));

    //PD2 = trig set high
    GPIOD->BSRR = (1UL << 2);
    t0 = TIM2->CNT;
    while ((TIM2->CNT - t0) < 10); // sending trig for 10us
    GPIOD->BSRR = (1UL << (2 + 16)); // then reset PD2 = trig to low

    
    //time at echo rising edge
    t0 = TIM2->CNT; 
    while (!(TIM2->SR & (1UL << 2))) {
        if ((TIM2->CNT - t0) > ECHO_TIMEOUT_US) {
            last_distance = NO_ECHO_CM;
            return last_distance;
        }
    }
    rise = TIM2->CCR2;                 

    //time at echo falling edge
    while (!(TIM2->SR & (1UL << 2))) {
        if ((TIM2->CNT - t0) > ECHO_TIMEOUT_US) {
            last_distance = NO_ECHO_CM;
            return last_distance;
        }
    }
    fall = TIM2->CCR2;

    //v = 343m/s and fall - rise = 2t
    last_distance = (uint16_t)((fall - rise) / 58);
    return last_distance;
}

//gievs a 12 bit digital result 
static uint16_t read_ldr(void)
{
    ADC1->CR2 |= (1UL << 30); //start ADC1 conversion
    while (!(ADC1->SR & (1UL << 1))); //wait for end of conversion
    return (uint16_t)ADC1->DR; 
}

//config of LDR
uint8_t is_dark(void)
{
    uint16_t level;

    if (!ldr_on) {
        return 0; //if ldr off - keep led off
    }
    level = read_ldr(); // read ADC output

    ldr_level = level;
    if (LDR_INVERT) {
        level = 4095 - level; 
    }
    ldr_brightness = level;

    if (!dark && level < DARK_ON_LEVEL) {
        dark = 1;
    } else if (dark && level > DARK_OFF_LEVEL) {
        dark = 0;
    }
    return dark;
}


void ultrasonic_power(uint8_t on)
{
    if (on) {
        RCC->APB1ENR |= (1UL << 0); //TIM2 clock on
        TIM2->CR1 |= 1; // reset timer count
        last_distance = NO_ECHO_CM; //reset distance to 999
        last_measure_ms = millis() - 100; // so ultrasonic measures freshly
        ultra_on = 1;
    } else {
        ultra_on = 0;
        GPIOD->BSRR = (1UL << (2 + 16)); // TRIG low
        TIM2->CR1 &= ~1UL; // stop the counter
        RCC->APB1ENR &= ~(1UL << 0); // TIM2 clock off
    }
}


void ldr_power(uint8_t on)
{
    volatile uint32_t w;

    if (on) {
        RCC->APB2ENR |= (1UL << 8);// ADC1 clock on
        ADC1->CR2 |= 1;// ADC1 ON
        for (w = 0; w < 1000; w++);// ADC needs a few us to stabilise after turning ON
        ldr_on = 1;
    } else {
        ldr_on = 0; 
        ADC1->CR2 &= ~1UL; //ADC off
        RCC->APB2ENR &= ~(1UL << 8); //ADC1 clock off
        dark = 0;
    }
}

//green led
void lock_led(uint8_t on)
{
    output_set(8, on);
}

//yellow led 
void light_led(uint8_t on)
{
    output_set(9, on);
}

//red led
void alarm_led(uint8_t on)
{
    if (on) {
        GPIOD->BSRR = (1UL << 11); //set PD11 high
    }
    else {
        GPIOD->BSRR = (1UL << (11 + 16)); //set low
    }
}
