#include "stm32f411xe.h"

#define LED_CONTROL_PIN_POS 13
#define BUTTON_CONTROL_PIN_POS 0
#define FAST_MODE_PERIOD_MS 100
#define SLOW_MODE_PERIOD_MS 1000
#define DEBOUNCE_DELAY_MS 20

// Shared variables
volatile uint8_t state_new;
volatile uint32_t debouncing_counter;
volatile uint32_t systick;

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

    // Enable SYSCFG clock
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    // set mode to input
    GPIOA->MODER &= ~(3U << (BUTTON_CONTROL_PIN_POS * 2));

    // First clear any values
    GPIOA->PUPDR &= ~(3U << (BUTTON_CONTROL_PIN_POS) * 2);

    // Pull down, active row
    GPIOA->PUPDR |= (1U << (BUTTON_CONTROL_PIN_POS * 2));

    // Clear the first 4 bits of EXTICR1 to map GPIO A to EXTI0
    SYSCFG->EXTICR[0] &= ~(0xFU << BUTTON_CONTROL_PIN_POS);

    // Enable rising-edge detection
    EXTI->RTSR |= (1U << BUTTON_CONTROL_PIN_POS);

    // Enable falling-edge detection
    EXTI->FTSR |= (1U << BUTTON_CONTROL_PIN_POS);

    // Clear status
    EXTI->PR = (1U << BUTTON_CONTROL_PIN_POS);

    // Clear mask
    EXTI->IMR |= EXTI_PR_PR0;

    // Enable NVIC for EXTI0
    NVIC_SetPriority(EXTI0_IRQn, 1);
    NVIC_EnableIRQ(EXTI0_IRQn);
}

void timers_init(void) {

    // Enable timer peripheral
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    TIM3->CR1 = 0;
    TIM3->PSC = 0;

    TIM3->ARR = (15999); // 1ms
    // Create update event via software to apply the configuration
    TIM3->EGR = TIM_EGR_UG;
    
    // Clear status
    TIM3->SR = 0;

    NVIC_SetPriority(TIM3_IRQn, 1);
    NVIC_EnableIRQ(TIM3_IRQn);

    // Enable timer
    TIM3->DIER |= TIM_DIER_UIE;
    
    // Start timer
    TIM3->CR1 |= TIM_CR1_CEN;
}

void TIM3_IRQHandler(void)
{
    
    // Mode 0 is slow, mode 1 is fast
    static volatile uint8_t mode = 0;
    static volatile uint32_t fast_counter = 0;
    static volatile uint32_t slow_counter = 0;
    static volatile uint8_t state;
    systick++;

    // Wait 20ms before actually checking the state of the button
    if (state != state_new && systick >= debouncing_counter) {
        state = state_new;

        if (state) {
            mode = 1;
            // we want to take effect immdeiately
            fast_counter = systick;
        } else {
            mode = 0;
            slow_counter = systick;
        }
    }

    if (mode) {
        if (systick >= fast_counter) {
            GPIOC->ODR ^= (1U << LED_CONTROL_PIN_POS);
            fast_counter = systick + (FAST_MODE_PERIOD_MS);
        }
    } else {
        if (systick >= slow_counter) {
            GPIOC->ODR ^= (1U << LED_CONTROL_PIN_POS);
            slow_counter = systick + (SLOW_MODE_PERIOD_MS);
        }
    }

    TIM3->SR = ~TIM_SR_UIF;
}

void EXTI0_IRQHandler(void)
{
    debouncing_counter = systick + DEBOUNCE_DELAY_MS;

    if (!(GPIOA->IDR & GPIO_IDR_ID0)) {
        // Button pressed
        state_new = 1;
    } else {
        // Button released
        state_new = 0;
    }

    EXTI->PR = EXTI_PR_PR0;
}

int main(void) {
    __disable_irq(); 
    led_init();
    button_init();
    timers_init();
    __enable_irq();

    // A small delay to let config register the changes.
    for (volatile uint32_t delay = 0; delay < 20000; delay++);

    // Put cpu on lower power
    while(1) {
        __WFI();
    }
}