#ifndef I2C_INTERFACE_H
#define I2C_INTERFACE_H

#ifdef __cplusplus
    extern "C"
    {
#endif

#include <stdint.h>
#include <stddef.h>

typedef enum
{
    I2C_RESULT_OK = 0,
    I2C_RESULT_BUFFER_OVERFLOW,
    I2C_RESULT_ADDR_NACK,
    I2C_RESULT_DATA_NACK,
    I2C_RESULT_OTHER_ERROR
} i2c_result_t;

void i2c_init();
void i2c_deinit();
i2c_result_t i2c_read(uint8_t slave_addr, uint8_t *buf_in, size_t buf_size);
i2c_result_t i2c_write(uint8_t slave_addr, uint8_t *buf_out, size_t buf_size);

#ifdef __cplusplus
    }
#endif

#endif