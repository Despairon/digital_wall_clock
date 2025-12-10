#ifndef GENERIC_IO_H
#define GENERIC_IO_H

#ifdef __cplusplus
    extern "C"
    {
#endif

#include <stdint.h>
#include <stddef.h>

typedef void (*const io_init_func_t)(void *const);
typedef size_t (*const io_func_t)(uint8_t*, size_t);

typedef struct
{
    io_init_func_t init;
    io_func_t read;
    io_func_t write;
} generic_io_t;

#ifdef __cplusplus
    }
#endif

#endif