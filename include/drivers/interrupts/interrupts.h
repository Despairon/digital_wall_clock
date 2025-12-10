#ifndef INTERRUPTS_H
#define INTERRUPTS_H

#ifdef __cplusplus
    extern "C" 
    {
#endif

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    INT_PIN_MODE_DEFAULT,
    INT_PIN_MODE_PULLUP
} interrupt_pin_mode_t;

typedef enum
{
    INT_TRIG_MODE_LEVEL_LOW,
    INT_TRIG_MODE_LEVEL_HIGH,
    INT_TRIG_MODE_ON_CHANGE,
    INT_TRIG_MODE_RISING_EDGE,
    INT_TRIG_MODE_FALLING_EDGE
} interrupt_trigger_mode_t;

typedef struct
{
    const uint8_t pin;
    const interrupt_pin_mode_t pin_mode;
    const interrupt_trigger_mode_t interrupt_mode;
    void (*const isr)();
} interrupt_data_t;

bool configure_rtc_interrupt(const interrupt_data_t *interrupt_data);

#ifdef __cplusplus
    }
#endif

#endif