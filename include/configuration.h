#ifndef CONFIGURATION_H
#define CONFIGURATION_H

#include "drivers/display/digital_display.h"
#include "drivers/interrupts/interrupts.h"
#include "drivers/rtc/rtc.h"
#include "drivers/io/generic_io.h"

#ifdef __cplusplus
    extern "C"
    {
#endif

#define CONFIG_DEBUG_ENABLED 0

// Supported hardware types:
#define CONFIG_PLATFORM_AVR 1
#define CONFIG_DIGITAL_DISPLAY_MBI5026 1
#define CONFIG_RTC_DS3231 1
#define CONFIG_IR_REMOTE_CMD_RECEIVER_IO 1
// --------------------------------------

// Define used hardware types here...
#define CONFIG_PLATFORM_TYPE CONFIG_PLATFORM_AVR
#define CONFIG_DIGITAL_DISPLAY_TYPE CONFIG_DIGITAL_DISPLAY_MBI5026
#define CONFIG_RTC_TYPE CONFIG_RTC_DS3231
#define CONFIG_CMD_RECEIVER_IO_TYPE CONFIG_IR_REMOTE_CMD_RECEIVER_IO
// --------------------------------------

#if CONFIG_DIGITAL_DISPLAY_TYPE == CONFIG_DIGITAL_DISPLAY_MBI5026
    #define CLOCK_DISPLAY_CHARS_COUNT (10U)
#endif

#ifndef CLOCK_DISPLAY_CHARS_COUNT
    #define CLOCK_DISPLAY_CHARS_COUNT (10U)
#endif

extern digital_display_init_data_specific_t *const digital_display_init_data;
extern const interrupt_data_t rtc_interrupt_data;
extern void *const cmd_receiver_io_init_data;
extern const generic_io_t cmd_receiver_io;

#ifdef __cplusplus
    }
#endif

#endif