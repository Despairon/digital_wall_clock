#include <Arduino.h>
#include "digital_clock_core.h"

void setup() 
{
    dc_core_init();
}

void loop() 
{
    dc_core_update();
}