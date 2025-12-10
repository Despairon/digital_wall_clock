#ifndef DEBUG_INTERFACE_H
#define DEBUG_INTERFACE_H

#ifdef __cplusplus
    extern "C"
    {
#endif

void debug_init();
void debug_println(const char *msg);

#ifdef __cplusplus
    }
#endif

#endif