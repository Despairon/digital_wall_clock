#include <Arduino.h>
#include "drivers/shift_register/sipo_shift_register.h"

void sipo_setup(const sipo_shift_register_t *sipo)
{
    if (sipo)
    {
        pinMode(sipo->data_pin, OUTPUT);
        pinMode(sipo->clock_pin, OUTPUT);

        if (sipo->latch_pin != PIN_NOT_USED)
        {
            pinMode(sipo->latch_pin, OUTPUT);
            sipo_latch_disable(sipo);
        }

        if (sipo->output_enable_pin != PIN_NOT_USED)
        {
            pinMode(sipo->output_enable_pin, OUTPUT);
            sipo_output_disable(sipo);
        }
    }
}

void sipo_shift_data_out(const sipo_shift_register_t *sipo, uint8_t data, bool lsb_first)
{
    if (sipo)
    {
        shiftOut(sipo->data_pin, sipo->clock_pin, lsb_first ? LSBFIRST : MSBFIRST, data);
    }
}

void sipo_latch_enable(const sipo_shift_register_t *sipo)
{
    if (sipo)
    {
        if (sipo->latch_pin != PIN_NOT_USED)
        {
            digitalWrite(sipo->latch_pin, sipo->is_latch_active_high ? HIGH : LOW);
        }
    }
}

void sipo_latch_disable(const sipo_shift_register_t *sipo)
{
    if (sipo)
    {
        if (sipo->latch_pin != PIN_NOT_USED)
        {
            digitalWrite(sipo->latch_pin, sipo->is_latch_active_high ? LOW : HIGH);
        }
    }
}

void sipo_output_enable(const sipo_shift_register_t *sipo)
{
    if (sipo)
    {
        if (sipo->output_enable_pin != PIN_NOT_USED)
        {
            digitalWrite(sipo->output_enable_pin, sipo->is_output_enable_active_high ? HIGH : LOW);
        }
    }
}

void sipo_output_disable(const sipo_shift_register_t *sipo)
{
    if (sipo)
    {
        if (sipo->output_enable_pin != PIN_NOT_USED)
        {
            digitalWrite(sipo->output_enable_pin, sipo->is_output_enable_active_high ? LOW : HIGH);
        }
    }
}