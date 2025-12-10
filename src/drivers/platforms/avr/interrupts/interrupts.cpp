#include <Arduino.h>
#include "drivers/interrupts/interrupts.h"

#define INTERRUPT_INVALID_MODE (uint8_t)(-1)

bool configure_rtc_interrupt(const interrupt_data_t *interrupt_data)
{
    static bool interrupt_configured = false;

    bool res = false;

    do
    {
        if (interrupt_configured)
            break;

        if (interrupt_data == NULL)
            break;

        if (interrupt_data->isr == NULL)
            break;

        if (digitalPinToInterrupt(interrupt_data->pin) == NOT_AN_INTERRUPT)
            break;

        uint8_t pin_mode = INTERRUPT_INVALID_MODE;

        switch (interrupt_data->pin_mode)
        {
            case INT_PIN_MODE_DEFAULT: pin_mode = INPUT; break;
            case INT_PIN_MODE_PULLUP:  pin_mode = INPUT_PULLUP; break;

            default:
            break;
        }

        if (pin_mode == INTERRUPT_INVALID_MODE)
            break;

        uint8_t interrupt_mode = INTERRUPT_INVALID_MODE;

        switch (interrupt_data->interrupt_mode)
        {
            case INT_TRIG_MODE_LEVEL_LOW:    interrupt_mode = LOW; break;
            case INT_TRIG_MODE_ON_CHANGE:    interrupt_mode = CHANGE; break;
            case INT_TRIG_MODE_RISING_EDGE:  interrupt_mode = RISING; break;
            case INT_TRIG_MODE_FALLING_EDGE: interrupt_mode = FALLING; break;

            default:
            break;
        }

        if (interrupt_mode == INTERRUPT_INVALID_MODE)
            break;

        pinMode(interrupt_data->pin, pin_mode);

        attachInterrupt(digitalPinToInterrupt(interrupt_data->pin), interrupt_data->isr, interrupt_mode);

        interrupt_configured = true;
        res = true;
    }
    while (false);

    return res;
}