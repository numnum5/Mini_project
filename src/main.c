#include "stm32f411xe.h"

#define LED_CONTROL_PIN_POS 13
#define BUTTON_CONTROL_PIN_POS 0

#define FAST_MODE_FREQ 2
#define SLOW_MODE_FREQ 1
#define DEBOUNCE_THRESHOLD 20

// mode 0 is slow, mode 1 is fast
volatile uint8_t mode = 0;

void led_init(void) {
    // Enable GPIO C on AHB bus 1
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;

    // Clear registers
    GPIOC->MODER &= ~(3U << (LED_CONTROL_PIN_POS * 2));

    // Set mode to output
    GPIOC->MODER |= (1U << (LED_CONTROL_PIN_POS * 2));

    // Set the LED (turn it off initally)
    GPIOC->BSRR = (1U << (LED_CONTROL_PIN_POS + 16U));
}


void button_init(void) {
    // Enable
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    // set mode to input
    GPIOA->MODER &= ~(3U << (BUTTON_CONTROL_PIN_POS * 2));

    // First clear any values
    GPIOA->PUPDR &= ~(3U << (BUTTON_CONTROL_PIN_POS) * 2);

    // Pull down, active row
    GPIOA->PUPDR |= (1U << (BUTTON_CONTROL_PIN_POS * 2));
}

void timers_init(void) {
    // f -update = 16MHz / (PSC + 1) (ARR + 1)

    // PSC = 0 fixed
    // ENable general purpose timer 2 and 3
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM5EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;


    TIM2->CR1 = 0;
    TIM3->CR1 = 0;
    TIM5->CR1 = 0;

    // TIM3->CR1 = 0;
    // only allow overflow/underflow to generate update requests
    // TIM2->CR1 |= TIM_CR1_URS;
    // TIM2->CR1 |= TIM_CR1_URS;
    
    TIM2->PSC = 0;
    TIM3->PSC = 0;
    TIM5->PSC = 0;

    TIM2->ARR = (15999999 / FAST_MODE_FREQ);
    TIM3->ARR = (15999); // 1ms
    TIM5->ARR = (15999999 / SLOW_MODE_FREQ);
    
    // Create update event via software to apply the configuration
    TIM2->EGR = TIM_EGR_UG;
    TIM3->EGR = TIM_EGR_UG;
    TIM5->EGR = TIM_EGR_UG;
    
    // clear
    TIM2->SR = 0;
    TIM3->SR = 0;
    TIM5->SR = 0;

    NVIC_SetPriority(TIM2_IRQn, 1);
    NVIC_EnableIRQ(TIM2_IRQn);

    NVIC_SetPriority(TIM3_IRQn, 1);
    NVIC_EnableIRQ(TIM3_IRQn);

    NVIC_SetPriority(TIM5_IRQn, 1);
    NVIC_EnableIRQ(TIM5_IRQn);

    // enable timer
    TIM2->DIER |= TIM_DIER_UIE;

    // start timer
    TIM2->CR1 |= TIM_CR1_CEN;

    // enable timer
    TIM3->DIER |= TIM_DIER_UIE;

    // start timer
    TIM3->CR1 |= TIM_CR1_CEN;

    TIM5->DIER |= TIM_DIER_UIE;
    TIM5->CR1 |= TIM_CR1_CEN;
}

void TIM2_IRQHandler(void)
{
    if (mode) {
        if (TIM2->SR & TIM_SR_UIF) {
    
            // toggler (use ODR)
            GPIOC->ODR ^= (1U << LED_CONTROL_PIN_POS);
        }
    }
    
    TIM2->SR = ~TIM_SR_UIF;

}

volatile uint8_t debounced_state = 1;

void TIM3_IRQHandler(void)
{
    static uint8_t count = 0;
    uint8_t sample = GPIOA->IDR & (1U << BUTTON_CONTROL_PIN_POS);

    // Sample = 1, state debounced = 1
    // false

    uint8_t changed = sample ^ debounced_state;

    if (changed) {
        count++;

        if (count == 20) {
            count = 0;
            debounced_state = sample;
        } 
    } else {
        count = 0;
    }

    TIM3->SR = ~TIM_SR_UIF;
}

void TIM5_IRQHandler(void)
{
    if (! mode) {
        if (TIM5->SR & TIM_SR_UIF) {
            GPIOC->ODR ^= (1U << LED_CONTROL_PIN_POS);
        }
    }
    
    TIM5->SR = ~TIM_SR_UIF;
}


int main(void) {

    __disable_irq(); 
    led_init();
    button_init();
    timers_init();
    __enable_irq();

    for (volatile uint32_t delay = 0; delay < 20000; delay++);


    // active low so 1 means not pressed
    uint8_t current = 1;
    uint8_t previous = 1;
    uint8_t falling_edge = 0;

    while (1)
    {
        previous = current;
        current = state_debounced;

        // e.g. button_state_r = 1 and button state = 0 after pressing

        // is falling will be false
        // !button state r = 0
        // if a change occurred
        // changed = 1 and button_state = 0
        // changed = 1 and button_state = 1

        // 0000000001 ^ 00000000 = 0000000001 & 1111111111 = true
        // 0000000000 ^ 00000001 = 0000000001 & 1111111110 = false
        falling_edge = (previous ^ current) & ~(current);

        // button pressed
        if (falling_edge) {
            // toggle mode
            __disable_irq();
           
            // Begin critical section
            mode = ! mode;

             // raise a software interrupt manually (should this be in critical section??)
            if (mode) {
                TIM2->EGR = TIM_EGR_UG;
            } else {
                TIM5->EGR = TIM_EGR_UG;
            }
            // End critical section

            __enable_irq();
        }
    }
}