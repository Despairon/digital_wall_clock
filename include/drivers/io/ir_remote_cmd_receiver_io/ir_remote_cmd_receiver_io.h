#ifndef IR_REMOTE_IO_H
#define IR_REMOTE_IO_H

#include "drivers/io/generic_io.h"

#ifdef __cplusplus
    extern "C"
    {
#endif

typedef struct
{
    uint8_t ir_receive_pin;
} ir_remote_cmd_receiver_io_init_data_t;

void ir_remote_cmd_receiver_io_init(void *const init_data);
size_t ir_remote_cmd_receiver_io_read(uint8_t *data_in, size_t data_in_sz);
size_t ir_remote_cmd_receiver_io_write(uint8_t *data_out, size_t data_out_sz);

#ifdef __cplusplus
    }
#endif

#endif