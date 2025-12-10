#ifndef DIGITAL_CLOCK_COMMANDS_RECEIVER_H
#define DIGITAL_CLOCK_COMMANDS_RECEIVER_H

#ifdef __cplusplus
    extern "C"
    {
#endif

typedef enum
{
    DIGITAL_CLOCK_CMD_UNKNOWN = 0x0,
    DIGITAL_CLOCK_CMD_ON_OFF,
    DIGITAL_CLOCK_CMD_NUM_0,
    DIGITAL_CLOCK_CMD_NUM_1,
    DIGITAL_CLOCK_CMD_NUM_2,
    DIGITAL_CLOCK_CMD_NUM_3,
    DIGITAL_CLOCK_CMD_NUM_4,
    DIGITAL_CLOCK_CMD_NUM_5,
    DIGITAL_CLOCK_CMD_NUM_6,
    DIGITAL_CLOCK_CMD_NUM_7,
    DIGITAL_CLOCK_CMD_NUM_8,
    DIGITAL_CLOCK_CMD_NUM_9,
    DIGITAL_CLOCK_CMD_NUM_UP,
    DIGITAL_CLOCK_CMD_NUM_DOWN,
    DIGITAL_CLOCK_CMD_NUM_NEXT,
    DIGITAL_CLOCK_CMD_NUM_PREV,
    DIGITAL_CLOCK_CMD_ENTER,
    DIGITAL_CLOCK_CMD_ESCAPE
} digital_clock_ctrl_cmd_t;

void dc_cmd_receiver_init();
void dc_cmd_receiver_update();
void dc_cmd_receiver_reg_cb(void(*const f)(digital_clock_ctrl_cmd_t));

#ifdef __cplusplus
    }
#endif

#endif