#include "configuration.h"
#include "platform_definitions.h"

#if CONFIG_DIGITAL_DISPLAY_TYPE == CONFIG_DIGITAL_DISPLAY_MBI5026
    #include "drivers/shift_register/sipo_shift_register.h"
    #include "drivers/display/mbi5026/mbi5026_digital_display.h"
#endif

#if CONFIG_CMD_RECEIVER_IO_TYPE == CONFIG_IR_REMOTE_CMD_RECEIVER_IO
    #include "drivers/io/ir_remote_cmd_receiver_io/ir_remote_cmd_receiver_io.h"
#endif

#if CONFIG_DIGITAL_DISPLAY_TYPE == CONFIG_DIGITAL_DISPLAY_MBI5026

    static const sipo_shift_register_t mbi5026 =
    {
        .data_pin                     = MBI5026_DATA_PIN,
        .clock_pin                    = MBI5026_CLOCK_PIN,
        .latch_pin                    = MBI5026_LATCH_PIN,
        .is_latch_active_high         = true,
        .output_enable_pin            = PIN_NOT_USED,
        .is_output_enable_active_high = false
    };

    static digital_display_init_data_specific_t display_init_data_specific =
    {
        .mbi5026 = &mbi5026
    };

    digital_display_init_data_specific_t *const digital_display_init_data = &display_init_data_specific;

#endif

#if CONFIG_RTC_TYPE == CONFIG_RTC_DS3231

    const interrupt_data_t rtc_interrupt_data =
    {
        .pin            = DS3231_INTERRUPT_PIN,
        .pin_mode       = INT_PIN_MODE_PULLUP,
        .interrupt_mode = INT_TRIG_MODE_FALLING_EDGE,
        .isr            = &rtc_interrupt
    };

#endif

#if CONFIG_CMD_RECEIVER_IO_TYPE == CONFIG_IR_REMOTE_CMD_RECEIVER_IO

    static ir_remote_cmd_receiver_io_init_data_t ir_remote_cmd_receiver_io_init_data =
    {
        .ir_receive_pin = IR_RECEIVE_PIN
    };

    void *const cmd_receiver_io_init_data = (void *const)&ir_remote_cmd_receiver_io_init_data;

    const generic_io_t cmd_receiver_io =
    {
        .init  = &ir_remote_cmd_receiver_io_init,
        .read  = &ir_remote_cmd_receiver_io_read,
        .write = &ir_remote_cmd_receiver_io_write
    };

#endif