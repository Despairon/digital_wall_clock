#include <Arduino.h>
#include "platform_utility.h"

uint32_t platform_get_ms()
{
    return millis();
}