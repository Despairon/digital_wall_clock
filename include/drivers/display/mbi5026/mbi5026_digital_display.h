#ifndef MBI5026_DIGITAL_DISPLAY_H
#define MBI5026_DIGITAL_DISPLAY_H

#include "drivers/shift_register/sipo_shift_register.h"
#include "drivers/display/digital_display.h"

#ifdef __cplusplus
    extern "C" 
    {
#endif

/*
 * MBI5026 is usually built to drive 7-segment displays.
 *   _a_
 * f|   |b
 *  |_g_|
 *  |   |
 * e|___|c
 *    d
 * MBI5026 IC can drive up to 16 LED outputs (OUT0-OUT15) thus displaying on one or two 7-segment displays.
 * This module implements displaying a custom number of chars, providing that the hardware connections match,
 * a char is displayable on 7 segments and MBI5026 modules are daisy-chained.
 * The connections are mapped as follows:
 * Each even char (e.g. char[0], char[2] etc.) is mapped to the first half of MBI5026 outputs: OUT7-OUT0.
 * Each odd char (e.g. char[1], char[3] etc.) is mapped to the second half of MBI5026 outputs: OUT15-OUT8.
 * So, mapping of segments for a 7-segment displays to MBI5026 outputs is:
 * OUT15 -> c
 * OUT14 -> d
 * OUT13 -> e
 * OUT12 -> g
 * OUT11 -> f
 * OUT10 -> a
 * OUT9 -> b
 * OUT8 -> unused
 * OUT7 -> unused
 * OUT6 -> f
 * OUT5 -> a
 * OUT4 -> b
 * OUT3 -> g
 * OUT2 -> c
 * OUT1 -> d
 * OUT0 -> e
 *
 */

struct digital_display_init_data_specific_s
{
    const sipo_shift_register_t *mbi5026;
};

#ifdef __cplusplus
    }
#endif

#endif