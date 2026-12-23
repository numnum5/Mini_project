#include "peripherals.h"

int main(void) {
    // Initialise peripherals
    __disable_irq(); 
    led_init();
    button_init();
    timer_init();
    __enable_irq();

    // Put the processor on lower power state
    while(1) {
        __WFI();
    }
}