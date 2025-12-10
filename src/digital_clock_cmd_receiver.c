#include "digital_clock_cmd_receiver.h"
#include "drivers/io/generic_io.h"
#include "platform_utility.h"
#include "configuration.h"

#define COOLDOWN_TIMER_CMD_ON_OFF_MS (1500U)
#define COOLDOWN_TIMER_CMD_NUM_0_9_MS (1000U)
#define COOLDOWN_TIMER_CMD_NUM_UP_DOWN_MS (300U)
#define COOLDOWN_TIMER_CMD_NUM_NEXT_PREV_MS (500U)
#define COOLDOWN_TIMER_CMD_ENTER_ESC_MS (1000U)

static inline void cooldown_timer_expired_check(uint32_t *timer, uint32_t curr_time, const uint16_t timeout);
static inline bool cooldown_timer_running_check(uint32_t *timer, uint32_t curr_time);

static void(*cmd_received_user_cb)(digital_clock_ctrl_cmd_t) = NULL;

static uint32_t cooldown_timer_cmd_on_off = 0;
static uint32_t cooldown_timer_cmd_num_0_9 = 0;
static uint32_t cooldown_timer_cmd_num_up_down = 0;
static uint32_t cooldown_timer_cmd_num_next_prev = 0;
static uint32_t cooldown_timer_cmd_enter_esc = 0;

void dc_cmd_receiver_init()
{
    cmd_receiver_io.init(cmd_receiver_io_init_data);
}

void dc_cmd_receiver_update()
{
    digital_clock_ctrl_cmd_t cmd = DIGITAL_CLOCK_CMD_UNKNOWN;

    uint32_t time_ms = platform_get_ms();

    cooldown_timer_expired_check(&cooldown_timer_cmd_on_off,        time_ms, COOLDOWN_TIMER_CMD_ON_OFF_MS);
    cooldown_timer_expired_check(&cooldown_timer_cmd_num_0_9,       time_ms, COOLDOWN_TIMER_CMD_NUM_0_9_MS);
    cooldown_timer_expired_check(&cooldown_timer_cmd_num_up_down,   time_ms, COOLDOWN_TIMER_CMD_NUM_UP_DOWN_MS);
    cooldown_timer_expired_check(&cooldown_timer_cmd_num_next_prev, time_ms, COOLDOWN_TIMER_CMD_NUM_NEXT_PREV_MS);
    cooldown_timer_expired_check(&cooldown_timer_cmd_enter_esc,     time_ms, COOLDOWN_TIMER_CMD_ENTER_ESC_MS);

    if (cmd_receiver_io.read((uint8_t*)&cmd, 1))
    {
        bool is_cooldown = false;

        switch (cmd)
        {
            case DIGITAL_CLOCK_CMD_ON_OFF:
            {
                is_cooldown = cooldown_timer_running_check(&cooldown_timer_cmd_on_off, time_ms);
            }
            break;

            case DIGITAL_CLOCK_CMD_NUM_0:
            case DIGITAL_CLOCK_CMD_NUM_1:
            case DIGITAL_CLOCK_CMD_NUM_2:
            case DIGITAL_CLOCK_CMD_NUM_3:
            case DIGITAL_CLOCK_CMD_NUM_4:
            case DIGITAL_CLOCK_CMD_NUM_5:
            case DIGITAL_CLOCK_CMD_NUM_6:
            case DIGITAL_CLOCK_CMD_NUM_7:
            case DIGITAL_CLOCK_CMD_NUM_8:
            case DIGITAL_CLOCK_CMD_NUM_9:
            {
                is_cooldown = cooldown_timer_running_check(&cooldown_timer_cmd_num_0_9, time_ms);
            }
            break;

            case DIGITAL_CLOCK_CMD_NUM_UP:
            case DIGITAL_CLOCK_CMD_NUM_DOWN:
            {
                is_cooldown = cooldown_timer_running_check(&cooldown_timer_cmd_num_up_down, time_ms);
            }
            break;

            case DIGITAL_CLOCK_CMD_NUM_NEXT:
            case DIGITAL_CLOCK_CMD_NUM_PREV:
            {
                is_cooldown = cooldown_timer_running_check(&cooldown_timer_cmd_num_next_prev, time_ms);
            }
            break;

            case DIGITAL_CLOCK_CMD_ENTER:
            case DIGITAL_CLOCK_CMD_ESCAPE:
            {
                is_cooldown = cooldown_timer_running_check(&cooldown_timer_cmd_enter_esc, time_ms);
            }
            break;

            default:
            break;
        }

        if (!is_cooldown && cmd_received_user_cb)
            cmd_received_user_cb(cmd);
    }
}

void dc_cmd_receiver_reg_cb(void(*const f)(digital_clock_ctrl_cmd_t))
{
    cmd_received_user_cb = f;
}

static inline void cooldown_timer_expired_check(uint32_t *timer, uint32_t curr_time, const uint16_t timeout)
{
    if (*timer && ((curr_time - *timer) >= timeout))
        *timer = 0;
}

static inline bool cooldown_timer_running_check(uint32_t *timer, uint32_t curr_time)
{
    if (!(*timer))
    {
        *timer = curr_time;

        return false;
    }
    else
        return true;
}