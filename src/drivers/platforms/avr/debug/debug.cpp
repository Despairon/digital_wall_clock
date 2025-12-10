#include <Arduino.h>
#include "drivers/debug/debug_interface.h"
#include "configuration.h"

#define DEBUG_SERIAL_BAUD (9600U)

void debug_init()
{
#if CONFIG_DEBUG_ENABLED
    Serial.begin(DEBUG_SERIAL_BAUD);
#endif    
}

void debug_println(const char *msg)
{
#if CONFIG_DEBUG_ENABLED
    Serial.println(msg);
#endif
}