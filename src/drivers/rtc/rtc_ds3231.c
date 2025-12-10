#include "drivers/rtc/rtc.h"
#include "drivers/i2c/i2c_interface.h"
#include "drivers/debug/debug_interface.h"
#include "configuration.h"
#include <stdio.h>

#define RTC_DS3231_DEBUG_PREFIX "RTC_DS3231: "
#define RTC_DS3231_I2C_ADDR (0x68U)
#define BIT_AT(pos) (uint8_t)(1 << pos)

typedef enum
{
    RTC_DS3231_REG_SECONDS         = 0x0,
    RTC_DS3231_REG_MINUTES         = 0x1,
    RTC_DS3231_REG_HOURS           = 0x2,
    RTC_DS3231_REG_DAY             = 0x3,
    RTC_DS3231_REG_DATE            = 0x4,
    RTC_DS3231_REG_MONTH_CENTURY   = 0x5,
    RTC_DS3231_REG_YEAR            = 0x6,
    RTC_DS3231_REG_ALARM1_SECONDS  = 0x7,
    RTC_DS3231_REG_ALARM1_MINUTES  = 0x8,
    RTC_DS3231_REG_ALARM1_HOURS    = 0x9,
    RTC_DS3231_REG_ALARM1_DAY_DATE = 0xA,
    RTC_DS3231_REG_ALARM2_MINUTES  = 0xB,
    RTC_DS3231_REG_ALARM2_HOURS    = 0xC,
    RTC_DS3231_REG_ALARM2_DAY_DATE = 0xD,
    RTC_DS3231_REG_CONTROL         = 0xE,
    RTC_DS3231_REG_STATUS          = 0xF,
    RTC_DS3231_REG_AGING_OFFSET    = 0x10,
    RTC_DS3231_REG_TEMP_MSB        = 0x11,
    RTC_DS3231_REG_TEMP_LSB        = 0x12
} rtc_ds3231_register_t;

typedef enum
{
    RTC_DS3231_CONTROL_REG_A1IE  = BIT_AT(0),
    RTC_DS3231_CONTROL_REG_A2IE  = BIT_AT(1),
    RTC_DS3231_CONTROL_REG_INTCN = BIT_AT(2),
    RTC_DS3231_CONTROL_REG_RS1   = BIT_AT(3),
    RTC_DS3231_CONTROL_REG_RS2   = BIT_AT(4),
    RTC_DS3231_CONTROL_REG_CONV  = BIT_AT(5),
    RTC_DS3231_CONTROL_REG_BBSQW = BIT_AT(6),
    RTC_DS3231_CONTROL_REG_EOSC  = BIT_AT(7)
} rtc_ds3231_control_reg_bits_t;

typedef enum
{
    RTC_DS3231_STATUS_REG_A1F     = BIT_AT(0),
    RTC_DS3231_STATUS_REG_A2F     = BIT_AT(1),
    RTC_DS3231_STATUS_REG_BSY     = BIT_AT(2),
    RTC_DS3231_STATUS_REG_EN32KHZ = BIT_AT(3),
    RTC_DS3231_STATUS_REG_OSF     = BIT_AT(7)
} rtc_ds3231_status_reg_bits_t;

static uint8_t rtc_seconds = RTC_TIME_UNAVAILABLE;
static uint8_t rtc_minutes = RTC_TIME_UNAVAILABLE;
static uint8_t rtc_hours = RTC_TIME_UNAVAILABLE;
static int8_t rtc_temperature = RTC_TEMP_UNAVAILABLE;
static void (*callback_1s_tick)() = NULL;
static volatile bool alarm1_1s_triggered = false;

static i2c_result_t read_reg(rtc_ds3231_register_t reg, uint8_t *data_in);
static i2c_result_t write_reg(rtc_ds3231_register_t reg, uint8_t data_out);
static inline uint8_t dec_to_bcd(uint8_t dec);
static inline uint8_t bcd_to_dec(uint8_t bcd);

bool rtc_init()
{
    bool res = false;

    do
    {
        i2c_init();

        // Enable alarm1 interrupt, enable alarm interrupt control and
        // enable battery-backed int/sqw pin control
        const uint8_t ctrl_reg_bits = RTC_DS3231_CONTROL_REG_A1IE | RTC_DS3231_CONTROL_REG_INTCN | RTC_DS3231_CONTROL_REG_BBSQW;

        if (write_reg(RTC_DS3231_REG_CONTROL, ctrl_reg_bits) != I2C_RESULT_OK)
        {
            debug_println(RTC_DS3231_DEBUG_PREFIX "ctrl reg w err!");
            break;
        }

        // Clear oscilator stop flag, alarm1 and alarm2 flags, disable 32khz output.
        // Read the register first, update the bits, then write back
        uint8_t status_reg_bits = 0;
        if (read_reg(RTC_DS3231_REG_STATUS, &status_reg_bits) != I2C_RESULT_OK)
        {
            debug_println(RTC_DS3231_DEBUG_PREFIX "status reg r err!");
            break;
        }

        status_reg_bits &= ~RTC_DS3231_STATUS_REG_A1F & ~RTC_DS3231_STATUS_REG_A2F & ~RTC_DS3231_STATUS_REG_EN32KHZ & ~RTC_DS3231_STATUS_REG_OSF;

        if (write_reg(RTC_DS3231_REG_STATUS, status_reg_bits) != I2C_RESULT_OK)
        {
            debug_println(RTC_DS3231_DEBUG_PREFIX "status reg w err!");
            break;
        }

        // Set alarm1 to trigger each second by setting bit7 of each alarm1 register to 1
        const rtc_ds3231_register_t alarm1_regs[] = 
        {
            RTC_DS3231_REG_ALARM1_SECONDS,
            RTC_DS3231_REG_ALARM1_MINUTES,
            RTC_DS3231_REG_ALARM1_HOURS,
            RTC_DS3231_REG_ALARM1_DAY_DATE
        };

        i2c_result_t i2c_res = I2C_RESULT_OK;
        size_t i = 0;
        for (; i < sizeof(alarm1_regs) / sizeof(alarm1_regs[0]); i++)
            if ((i2c_res = write_reg(alarm1_regs[i], BIT_AT(7))) != I2C_RESULT_OK)
                break;

        if (i2c_res != I2C_RESULT_OK)
        {
            debug_println(RTC_DS3231_DEBUG_PREFIX "alarm1 regs w err!");
            break;
        }

        // Read hours, and convert the format if needed as only 24 hour format is supported
        uint8_t hours_reg = 0;
        if (read_reg(RTC_DS3231_REG_HOURS, &hours_reg) != I2C_RESULT_OK)
        {
            debug_println(RTC_DS3231_DEBUG_PREFIX "hours r err!");
            break;
        }

        if (hours_reg & BIT_AT(6))
        {
            // 12 hour format - convert to 24h and write back
            uint8_t hours_12_dec = bcd_to_dec(hours_reg & 0b00011111);

            bool is_time_pm = hours_reg & BIT_AT(5);

            uint8_t hours_24_dec = is_time_pm ? (hours_12_dec == 12 ? hours_12_dec : hours_12_dec + 12) // PM time case - leave 'as is' if hour is 12PM, otherwise add 12 hours.
                                              : (hours_12_dec == 12 ? 0 : hours_12_dec);                // AM time case - set to 00 if hour is 12AM, otherwise leave 'as is'

            hours_reg = dec_to_bcd(hours_24_dec);

            if (write_reg(RTC_DS3231_REG_HOURS, hours_reg) != I2C_RESULT_OK)
            {
                debug_println(RTC_DS3231_DEBUG_PREFIX "hours w err!");
                break;
            }
        }

        if (!configure_rtc_interrupt(&rtc_interrupt_data))
        {
            debug_println(RTC_DS3231_DEBUG_PREFIX "interrupt setup err!");
            break;
        }

        res = true;
    }
    while (false);

    return res;
}

uint8_t rtc_get_seconds()
{
    return rtc_seconds;
}

uint8_t rtc_get_minutes()
{
    return rtc_minutes;
}

uint8_t rtc_get_hours()
{
    return rtc_hours;
}

int8_t rtc_get_temperature()
{
    return rtc_temperature;
}

void rtc_set_seconds(uint8_t seconds)
{
    if (seconds <= RTC_SECONDS_MAX)
        if (write_reg(RTC_DS3231_REG_SECONDS, dec_to_bcd(seconds)) == I2C_RESULT_OK)
            rtc_seconds = seconds;
}

void rtc_set_minutes(uint8_t minutes)
{
    if (minutes <= RTC_MINUTES_MAX)
        if (write_reg(RTC_DS3231_REG_MINUTES, dec_to_bcd(minutes)) == I2C_RESULT_OK)
            rtc_minutes = minutes;
}

void rtc_set_hours(uint8_t hours)
{
    if (hours <= RTC_HOURS_MAX)
        if (write_reg(RTC_DS3231_REG_HOURS, dec_to_bcd(hours)) == I2C_RESULT_OK)
            rtc_hours = hours;
}

void rtc_reg_cb_1s_tick(void(*const f)())
{
    callback_1s_tick = f;
}

void rtc_interrupt()
{
    alarm1_1s_triggered = true;
}

void rtc_update()
{
    if (alarm1_1s_triggered)
    {
        // Update the internal time and temperature, clear alarm1 flag, invoke user callback.
        alarm1_1s_triggered = false;

        uint8_t status_reg_bits = 0;
        if (read_reg(RTC_DS3231_REG_STATUS, &status_reg_bits) == I2C_RESULT_OK)
        {
            status_reg_bits &= ~RTC_DS3231_STATUS_REG_A1F;
            (void)write_reg(RTC_DS3231_REG_STATUS, status_reg_bits);
        }

        uint8_t seconds_bcd = 0;
        if (read_reg(RTC_DS3231_REG_SECONDS, &seconds_bcd) == I2C_RESULT_OK)
            rtc_seconds = bcd_to_dec(seconds_bcd);

        uint8_t minutes_bcd = 0;
        if (read_reg(RTC_DS3231_REG_MINUTES, &minutes_bcd) == I2C_RESULT_OK)
            rtc_minutes = bcd_to_dec(minutes_bcd);

        uint8_t hours_bcd = 0;
        if (read_reg(RTC_DS3231_REG_HOURS, &hours_bcd) == I2C_RESULT_OK)
            rtc_hours = bcd_to_dec(hours_bcd & 0b00111111);

        if (read_reg(RTC_DS3231_REG_TEMP_MSB, (uint8_t*)&rtc_temperature) != I2C_RESULT_OK)
            rtc_temperature = RTC_TEMP_UNAVAILABLE;

        if (callback_1s_tick)
            callback_1s_tick();
    }
}

static i2c_result_t read_reg(rtc_ds3231_register_t reg, uint8_t *data_in)
{
    i2c_result_t res = I2C_RESULT_OK;

    if (data_in)
    {
        res = i2c_write(RTC_DS3231_I2C_ADDR, (uint8_t*)&reg, 1);

        if (res == I2C_RESULT_OK)
            res = i2c_read(RTC_DS3231_I2C_ADDR, data_in, 1);
    }
    else
        res = I2C_RESULT_OTHER_ERROR;

    return res;
}

static i2c_result_t write_reg(rtc_ds3231_register_t reg, uint8_t data_out)
{
    uint8_t reg_addr_and_data[2] = {(uint8_t)reg, data_out};

    return i2c_write(RTC_DS3231_I2C_ADDR, reg_addr_and_data, sizeof(reg_addr_and_data));
}

static inline uint8_t dec_to_bcd(uint8_t dec)
{
    return ((dec / 10) << 4) | (dec % 10);
}

static inline uint8_t bcd_to_dec(uint8_t bcd)
{
    return ((bcd >> 4) * 10) + (bcd & 0x0f);
}