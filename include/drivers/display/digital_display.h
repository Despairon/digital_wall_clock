#ifndef DIGITAL_DISPLAY_H
#define DIGITAL_DISPLAY_H

#ifdef __cplusplus
    extern "C" 
    {
#endif

#include <stddef.h>
#include <stdbool.h>

typedef struct digital_display_init_data_specific_s digital_display_init_data_specific_t;

typedef struct
{
    size_t chars_count;
    digital_display_init_data_specific_t *const specific_init_data;
} digital_display_init_data_t;

void digital_display_init(digital_display_init_data_t *const init_data);
void digital_display_update();
size_t digital_display_get_chars_count();
bool digital_display_is_char_displayable(char c);
char digital_display_get_char(size_t pos);
void digital_display_set_char(size_t pos, char c);
void digital_display_print(char *txt);
void digital_display_clear();

#ifdef __cplusplus
    }
#endif

#endif