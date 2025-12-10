#include "drivers/display/mbi5026/mbi5026_digital_display.h"
#include <stdlib.h>
#include <string.h>

#define MBI5026_CHARS_PER_CHIP (2U)
#define MBI5026_OUTPUTS_PER_CHAR (8U)

enum
{
    SEGMENT_NONE = 0,
    SEGMENT_A = 1,
    SEGMENT_B = 1 << 1,
    SEGMENT_C = 1 << 2,
    SEGMENT_D = 1 << 3,
    SEGMENT_E = 1 << 4,
    SEGMENT_F = 1 << 5,
    SEGMENT_G = 1 << 6
};

static uint8_t char_to_segments(char c);
static uint8_t segments_to_output_bits(size_t char_pos, uint8_t segments);

static const sipo_shift_register_t *mbi5026 = NULL;
static size_t chars_count;
static char *display_chars = NULL;
static bool update_needed = true;

static const uint8_t output_to_segment_map[MBI5026_CHARS_PER_CHIP][MBI5026_OUTPUTS_PER_CHAR] =
{
    // even char
    [0] =
    {
        [0] = SEGMENT_NONE, // OUT7
        [1] = SEGMENT_F,    // OUT6
        [2] = SEGMENT_A,    // OUT5
        [3] = SEGMENT_B,    // OUT4
        [4] = SEGMENT_G,    // OUT3
        [5] = SEGMENT_C,    // OUT2
        [6] = SEGMENT_D,    // OUT1
        [7] = SEGMENT_E     // OUT0
    },
    // odd char
    [1] =
    {
        [0] = SEGMENT_C,    // OUT15
        [1] = SEGMENT_D,    // OUT14
        [2] = SEGMENT_E,    // OUT13
        [3] = SEGMENT_G,    // OUT12
        [4] = SEGMENT_F,    // OUT11
        [5] = SEGMENT_A,    // OUT10
        [6] = SEGMENT_B,    // OUT9
        [7] = SEGMENT_NONE  // OUT8
    }
};

void digital_display_init(digital_display_init_data_t *const init_data)
{
    if (init_data)
    {
        if (init_data->chars_count && init_data->specific_init_data && (display_chars == NULL))
        {
            if (init_data->specific_init_data->mbi5026)
            {
                mbi5026 = init_data->specific_init_data->mbi5026;
                sipo_setup(mbi5026);

                chars_count = init_data->chars_count;
                display_chars = (char*)calloc(chars_count, sizeof(char));

                sipo_output_enable(mbi5026);
                sipo_latch_disable(mbi5026);
            }
        }
    }
}

void digital_display_update()
{
    if (display_chars && chars_count && mbi5026 && update_needed)
    {
        sipo_latch_disable(mbi5026);

        size_t pos = chars_count;
        for (; pos > 0; pos--)
        {
            uint8_t char_out_bits = segments_to_output_bits(pos-1, char_to_segments(display_chars[pos-1]));

            sipo_shift_data_out(mbi5026, char_out_bits, true);
        }
        
        sipo_latch_enable(mbi5026);
        sipo_latch_disable(mbi5026);

        update_needed = false;
    }
}

bool digital_display_is_char_displayable(char c)
{
    return char_to_segments(c) != SEGMENT_NONE;
}

size_t digital_display_get_chars_count()
{
    return (size_t)chars_count;
}

char digital_display_get_char(size_t pos)
{
    return pos < chars_count ? display_chars[pos] : '\0';
}

void digital_display_set_char(size_t pos, char c)
{
    if (display_chars && (pos < chars_count))
    {
        if (display_chars[pos] != c)
        {
            display_chars[pos] = c;

            update_needed = true;
        }
    }
}

void digital_display_print(char *txt)
{
    if (txt)
    {
        digital_display_clear();

        size_t pos = 0;
        for (; (*txt != '\0') && (pos < chars_count); txt++, pos++)
            digital_display_set_char(pos, *txt);
    }
}

void digital_display_clear()
{
    if (display_chars)
    {
        (void)memset(display_chars, ' ', chars_count);

        update_needed = true;
    }
}

static uint8_t char_to_segments(char c)
{
    switch (c)
    {
        case '0': return SEGMENT_A | SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_F;
        case '1': return SEGMENT_B | SEGMENT_C;
        case '2': return SEGMENT_A | SEGMENT_B | SEGMENT_G | SEGMENT_E | SEGMENT_D;
        case '3': return SEGMENT_A | SEGMENT_B | SEGMENT_G | SEGMENT_C | SEGMENT_D;
        case '4': return SEGMENT_F | SEGMENT_G | SEGMENT_B | SEGMENT_C;
        case '5': return SEGMENT_A | SEGMENT_F | SEGMENT_G | SEGMENT_C | SEGMENT_D;
        case '6': return SEGMENT_A | SEGMENT_F | SEGMENT_G | SEGMENT_C | SEGMENT_D | SEGMENT_E;
        case '7': return SEGMENT_A | SEGMENT_B | SEGMENT_C;
        case '8': return SEGMENT_A | SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case '9': return SEGMENT_A | SEGMENT_B | SEGMENT_G | SEGMENT_F | SEGMENT_C | SEGMENT_D;

        case 'A': return SEGMENT_A | SEGMENT_B | SEGMENT_C | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'B': return SEGMENT_A | SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'C': return SEGMENT_A | SEGMENT_D | SEGMENT_E | SEGMENT_F;
        case 'D': return SEGMENT_A | SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_F;
        case 'E': return SEGMENT_A | SEGMENT_D | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'F': return SEGMENT_A | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'G': return SEGMENT_A | SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_F;
        case 'H': return SEGMENT_B | SEGMENT_C | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'I': return SEGMENT_B | SEGMENT_C;
        case 'J': return SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_E;
        case 'K': return SEGMENT_B | SEGMENT_D | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'L': return SEGMENT_D | SEGMENT_E | SEGMENT_F;
        case 'M': return SEGMENT_A | SEGMENT_C | SEGMENT_E | SEGMENT_F;
        case 'N': return SEGMENT_A | SEGMENT_B | SEGMENT_C | SEGMENT_E | SEGMENT_F;
        case 'O': return SEGMENT_A | SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_F;
        case 'P': return SEGMENT_A | SEGMENT_B | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'Q': return SEGMENT_A | SEGMENT_B | SEGMENT_D | SEGMENT_F | SEGMENT_G;
        case 'R': return SEGMENT_A | SEGMENT_B | SEGMENT_D | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'S': return SEGMENT_A | SEGMENT_C | SEGMENT_D | SEGMENT_F | SEGMENT_G;
        case 'T': return SEGMENT_A | SEGMENT_B | SEGMENT_D | SEGMENT_F;
        case 'U': return SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_F;
        case 'V': return SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_F;
        case 'W': return SEGMENT_B | SEGMENT_D | SEGMENT_F | SEGMENT_G;
        case 'X': return SEGMENT_A | SEGMENT_C | SEGMENT_E | SEGMENT_G;
        case 'Y': return SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_F | SEGMENT_G;
        case 'Z': return SEGMENT_A | SEGMENT_B | SEGMENT_D | SEGMENT_E | SEGMENT_G;

        case 'a': return SEGMENT_C | SEGMENT_D | SEGMENT_G;
        case 'b': return SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'c': return SEGMENT_D | SEGMENT_E | SEGMENT_G;
        case 'd': return SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_G;
        case 'e': return SEGMENT_D | SEGMENT_E;
        case 'f': return SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'g': return SEGMENT_A | SEGMENT_C | SEGMENT_D | SEGMENT_G;
        case 'h': return SEGMENT_C | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'i': return SEGMENT_A | SEGMENT_D | SEGMENT_E;
        case 'j': return SEGMENT_A | SEGMENT_C | SEGMENT_D;
        case 'k': return SEGMENT_A | SEGMENT_D | SEGMENT_F | SEGMENT_G;
        case 'l': return SEGMENT_E | SEGMENT_F;
        case 'm': return SEGMENT_A | SEGMENT_C | SEGMENT_E;
        case 'n': return SEGMENT_C | SEGMENT_E | SEGMENT_G;
        case 'o': return SEGMENT_C | SEGMENT_D | SEGMENT_E | SEGMENT_G;
        case 'p': return SEGMENT_A | SEGMENT_B | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'q': return SEGMENT_A | SEGMENT_B | SEGMENT_C | SEGMENT_F | SEGMENT_G;
        case 'r': return SEGMENT_E | SEGMENT_G;
        case 's': return SEGMENT_C | SEGMENT_D;
        case 't': return SEGMENT_D | SEGMENT_E | SEGMENT_F | SEGMENT_G;
        case 'u': return SEGMENT_C | SEGMENT_D | SEGMENT_E;
        case 'v': return SEGMENT_C | SEGMENT_D | SEGMENT_E;
        case 'w': return SEGMENT_B | SEGMENT_D | SEGMENT_F;
        case 'x': return SEGMENT_C | SEGMENT_E;
        case 'y': return SEGMENT_B | SEGMENT_C | SEGMENT_D | SEGMENT_F | SEGMENT_G;
        case 'z': return SEGMENT_D | SEGMENT_G;

        case '-':  return SEGMENT_G;
        case '_':  return SEGMENT_D;
        case '\"': return SEGMENT_B | SEGMENT_F;
        case '\'': return SEGMENT_F;
        case '=':  return SEGMENT_D | SEGMENT_G;

        default: return SEGMENT_NONE;
    }
}

static uint8_t segments_to_output_bits(size_t char_pos, uint8_t segments)
{
    uint8_t output = 0;

    if (segments != SEGMENT_NONE)
    {
        uint8_t i = 0;
        for (; i < MBI5026_OUTPUTS_PER_CHAR; i++)
            output |= !!(segments & output_to_segment_map[char_pos % 2][i]) << i;
    }

    return output;
}