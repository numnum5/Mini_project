#include "stm32f411xe.h"

#define LED_CONTROL_PIN_POS 13
#define BUTTON_CONTROL_PIN_POS 0
#define SYSTICK_FREQUENCY 1000 // 1000Hz
#define DEBOUNCE_DELAY_MS 20 // 20ms

// User defined config
#define FAST_MODE_FREQUENCY 2 // 2Hz
#define SLOW_MODE_FREQUENCY 1 // 1Hz

// Periods of different frequencies in miliseconds
#define SLOW_MS (SYSTICK_FREQUENCY / (SLOW_MODE_FREQUENCY * 2))
#define FAST_MS (SYSTICK_FREQUENCY / (FAST_MODE_FREQUENCY * 2))

void led_init(void);
void button_init(void);
void timer_init(void);