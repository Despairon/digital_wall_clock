#include <Wire.h>
#include "drivers/i2c/i2c_interface.h"

void i2c_init()
{
    Wire.begin();
}

i2c_result_t i2c_read(uint8_t slave_addr, uint8_t *buf_in, size_t buf_size)
{
    i2c_result_t res = I2C_RESULT_OK;

    if (buf_in && buf_size)
    {
        uint8_t read = Wire.requestFrom(slave_addr, buf_size);
        if (read == buf_size)
        {
            while (read--)
                *buf_in++ = Wire.read();
        }
        else
            res = I2C_RESULT_OTHER_ERROR;
    }

    return res;
}

i2c_result_t i2c_write(uint8_t slave_addr, uint8_t *buf_out, size_t buf_size)
{
    i2c_result_t res = I2C_RESULT_OK;

    if (buf_out && buf_size)
    {
        Wire.beginTransmission(slave_addr);

        while (buf_size-- && (res == I2C_RESULT_OK))
            res = Wire.write(*buf_out++) ? I2C_RESULT_OK : I2C_RESULT_BUFFER_OVERFLOW;

        res = (i2c_result_t)(Wire.endTransmission());
    }

    return res;
}

void i2c_deinit()
{
    Wire.end();
}