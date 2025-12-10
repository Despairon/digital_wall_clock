#ifndef PLATFORM_DRIVERS_H
#define PLATFORM_DRIVERS_H

#ifdef __cplusplus
    extern "C" 
    {
#endif

#define PIN_NOT_USED ((uint8_t)-1)

#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    const uint8_t data_pin;
    const uint8_t clock_pin;
    const uint8_t latch_pin;
    const bool is_latch_active_high;
    const uint8_t output_enable_pin;
    const bool is_output_enable_active_high;
} sipo_shift_register_t;

void sipo_setup(const sipo_shift_register_t *sipo);
void sipo_shift_data_out(const sipo_shift_register_t *sipo, uint8_t data, bool lsb_first);
void sipo_latch_enable(const sipo_shift_register_t *sipo);
void sipo_latch_disable(const sipo_shift_register_t *sipo);
void sipo_output_enable(const sipo_shift_register_t *sipo);
void sipo_output_disable(const sipo_shift_register_t *sipo);

#ifdef __cplusplus
    }
#endif

#endif