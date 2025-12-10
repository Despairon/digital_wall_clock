#include "digital_clock_core.h"
#include "digital_clock_cmd_receiver.h"
#include "drivers/debug/debug_interface.h"
#include "configuration.h"
#include "platform_utility.h"
#include "simple_fsm_v1.h"
#include <stdio.h>

// What the core logic does:
// 1) Initializes RTC and display based on platform configuration
// 2) Displays welcome message on power on (typically, 'HELLO')
// 3) Gets time and temperature from RTC each second and outputs it on the display
// 4) Monitors the input (e.g. button, or remote) for time adjustment and performs the adjustment procedure
// 5) Turns on and off the display
// 6) (optional?) Implements error handling and indication

#define DC_CORE_DEBUG_PREFIX "Digital clock: "
#define WELCOME_MSG_TEXT "HELLO"
#define GOODBYE_MSG_TEXT "      b yE" // spacing before the message to write it at the end of display; 7th char is skipped - not connected
#define WELCOME_MSG_DURATION_MS (3000U)
#define GOODBYE_MSG_DURATION_MS (1000U)
#define TIME_ADJ_INDICATION_HALF_PERIOD_MS (500U)

enum
{
    DC_CORE_STATE_OFF,
    DC_CORE_STATE_WELCOME_MSG,
    DC_CORE_STATE_RUNNING,
    DC_CORE_STATE_TIME_ADJUSTMENT,
    DC_CORE_STATE_GOODBYE_MSG
};

enum
{
    DC_CORE_EVENT_CMD_ON_OFF,
    DC_CORE_EVENT_WELCOME_MSG_FINISHED,
    DC_CORE_EVENT_GOODBYE_MSG_FINISHED,
    DC_CORE_EVENT_RTC_1S_TICK,
    DC_CORE_EVENT_TIME_ADJ_TRIGGER,
    DC_CORE_EVENT_TIME_ADJ_NEXT_VAL,
    DC_CORE_EVENT_TIME_ADJ_PREV_VAL,
    DC_CORE_EVENT_TIME_ADJ_INC_VAL,
    DC_CORE_EVENT_TIME_ADJ_DEC_VAL,
    DC_CORE_EVENT_TIME_ADJ_CMD_NUM,
    DC_CORE_EVENT_TIME_ADJ_CANCEL
};

enum
{
    DC_CORE_TIME_ADJ_VAL_FIRST,
    DC_CORE_TIME_ADJ_VAL_HOURS = DC_CORE_TIME_ADJ_VAL_FIRST,
    DC_CORE_TIME_ADJ_VAL_MINUTES,
    DC_CORE_TIME_ADJ_VAL_SECONDS,
    DC_CORE_TIME_ADJ_VAL_LAST = DC_CORE_TIME_ADJ_VAL_SECONDS
};

static void dc_core_1s_tick();
static void cmd_received_cb(digital_clock_ctrl_cmd_t cmd);
static void start_time_adj_for_val(int8_t val_ind);

static void fsm_cmd_turn_on(void *event_data);
static void fsm_cmd_turn_off(void *event_data);
static void fsm_get_and_display_rtc_data(void *event_data);
static void fsm_init_time_adjustment(void *event_data);
static void fsm_adjust_next_time_val(void *event_data);
static void fsm_adjust_prev_time_val(void *event_data);
static void fsm_time_adj_inc_val(void *event_data);
static void fsm_time_adj_dec_val(void *event_data);
static void fsm_time_adj_set_digit(void *event_data);
static void fsm_confirm_time_adjustment(void *event_data);
static void fsm_cancel_time_adjustment(void *event_data);

static inline uint8_t two_char_digits_to_dec_num(char digit_1, char digit_2);
static inline void dec_num_to_two_char_digits(uint8_t num, char *digit_1, char *digit_2);
static inline uint8_t get_display_time_val_by_index(int8_t val_ind);
static inline void set_display_time_val_by_index(int8_t val_ind, uint8_t val);
static inline void clear_display_time_val_by_index(int8_t val_ind);

static uint32_t welcome_msg_start_ms = 0;
static uint32_t goodbye_msg_start_ms = 0;
static uint32_t time_adj_ind_half_period_start_ms = 0;
static uint8_t time_adj_curr_val = 0;
static int8_t time_adj_curr_val_index = DC_CORE_TIME_ADJ_VAL_FIRST;
static uint8_t time_adj_edit_digit_index = 0;

const fsm_transition_t fsm_transitions[] =
{
    {DC_CORE_STATE_OFF, DC_CORE_EVENT_CMD_ON_OFF, DC_CORE_STATE_WELCOME_MSG, &fsm_cmd_turn_on},

    {DC_CORE_STATE_WELCOME_MSG, DC_CORE_EVENT_WELCOME_MSG_FINISHED, DC_CORE_STATE_RUNNING,     FSM_NO_EVENT_ACTION},
    {DC_CORE_STATE_WELCOME_MSG, DC_CORE_EVENT_CMD_ON_OFF,           DC_CORE_STATE_GOODBYE_MSG, &fsm_cmd_turn_off},

    {DC_CORE_STATE_RUNNING, DC_CORE_EVENT_RTC_1S_TICK,      DC_CORE_STATE_RUNNING,          &fsm_get_and_display_rtc_data},
    {DC_CORE_STATE_RUNNING, DC_CORE_EVENT_TIME_ADJ_TRIGGER, DC_CORE_STATE_TIME_ADJUSTMENT,  &fsm_init_time_adjustment},
    {DC_CORE_STATE_RUNNING, DC_CORE_EVENT_CMD_ON_OFF,       DC_CORE_STATE_GOODBYE_MSG,      &fsm_cmd_turn_off},

    {DC_CORE_STATE_TIME_ADJUSTMENT, DC_CORE_EVENT_TIME_ADJ_NEXT_VAL, DC_CORE_STATE_TIME_ADJUSTMENT, &fsm_adjust_next_time_val},
    {DC_CORE_STATE_TIME_ADJUSTMENT, DC_CORE_EVENT_TIME_ADJ_PREV_VAL, DC_CORE_STATE_TIME_ADJUSTMENT, &fsm_adjust_prev_time_val},
    {DC_CORE_STATE_TIME_ADJUSTMENT, DC_CORE_EVENT_TIME_ADJ_INC_VAL,  DC_CORE_STATE_TIME_ADJUSTMENT, &fsm_time_adj_inc_val},
    {DC_CORE_STATE_TIME_ADJUSTMENT, DC_CORE_EVENT_TIME_ADJ_DEC_VAL,  DC_CORE_STATE_TIME_ADJUSTMENT, &fsm_time_adj_dec_val},
    {DC_CORE_STATE_TIME_ADJUSTMENT, DC_CORE_EVENT_TIME_ADJ_CMD_NUM,  DC_CORE_STATE_TIME_ADJUSTMENT, &fsm_time_adj_set_digit},
    {DC_CORE_STATE_TIME_ADJUSTMENT, DC_CORE_EVENT_TIME_ADJ_TRIGGER,  DC_CORE_STATE_RUNNING,         &fsm_confirm_time_adjustment},
    {DC_CORE_STATE_TIME_ADJUSTMENT, DC_CORE_EVENT_TIME_ADJ_CANCEL,   DC_CORE_STATE_RUNNING,         &fsm_cancel_time_adjustment},
    {DC_CORE_STATE_TIME_ADJUSTMENT, DC_CORE_EVENT_CMD_ON_OFF,        DC_CORE_STATE_GOODBYE_MSG,     &fsm_cmd_turn_off},

    {DC_CORE_STATE_GOODBYE_MSG, DC_CORE_EVENT_GOODBYE_MSG_FINISHED, DC_CORE_STATE_OFF,         FSM_NO_EVENT_ACTION},
    {DC_CORE_STATE_GOODBYE_MSG, DC_CORE_EVENT_CMD_ON_OFF,           DC_CORE_STATE_WELCOME_MSG, &fsm_cmd_turn_on}
};

state_machine_t fsm =
{
    .current_state    = DC_CORE_STATE_OFF,
    .transitions      = fsm_transitions,
    .transitions_size = sizeof(fsm_transitions) / sizeof(fsm_transitions[0])
};

void dc_core_init()
{
    debug_init();

    if (rtc_init())
    {
        digital_display_init_data_t display_init_data =
        {
            .chars_count        = CLOCK_DISPLAY_CHARS_COUNT,
            .specific_init_data = digital_display_init_data
        };

        digital_display_init(&display_init_data);

        dc_cmd_receiver_init();

        dc_cmd_receiver_reg_cb(&cmd_received_cb);

        rtc_reg_cb_1s_tick(&dc_core_1s_tick);

        fsm_process_event(&fsm, DC_CORE_EVENT_CMD_ON_OFF, NULL);
    }
    else
        debug_println(DC_CORE_DEBUG_PREFIX "RTC init err!");
}

void dc_core_update()
{
    rtc_update();

    uint32_t time_ms = platform_get_ms();

    if (welcome_msg_start_ms)
    {
        if ((time_ms - welcome_msg_start_ms) >= WELCOME_MSG_DURATION_MS)
        {
            welcome_msg_start_ms = 0;

            fsm_process_event(&fsm, DC_CORE_EVENT_WELCOME_MSG_FINISHED, NULL);
        }
    }

    if (goodbye_msg_start_ms)
    {
        if ((time_ms - goodbye_msg_start_ms) >= GOODBYE_MSG_DURATION_MS)
        {
            goodbye_msg_start_ms = 0;

            digital_display_clear();

            fsm_process_event(&fsm, DC_CORE_EVENT_GOODBYE_MSG_FINISHED, NULL);
        }
    }

    if (time_adj_ind_half_period_start_ms)
    {
        if ((time_ms - time_adj_ind_half_period_start_ms) >= TIME_ADJ_INDICATION_HALF_PERIOD_MS)
        {
            time_adj_ind_half_period_start_ms = time_ms;

            if (digital_display_get_char(time_adj_curr_val_index*2) == ' ')
                set_display_time_val_by_index(time_adj_curr_val_index, time_adj_curr_val);
            else
                clear_display_time_val_by_index(time_adj_curr_val_index);
        }
    }

    dc_cmd_receiver_update();

    digital_display_update();
}

static void dc_core_1s_tick()
{
    fsm_process_event(&fsm, DC_CORE_EVENT_RTC_1S_TICK, NULL);
}

static void cmd_received_cb(digital_clock_ctrl_cmd_t cmd)
{
    switch (cmd)
    {
        case DIGITAL_CLOCK_CMD_ON_OFF:   fsm_process_event(&fsm, DC_CORE_EVENT_CMD_ON_OFF,        NULL); break;
        case DIGITAL_CLOCK_CMD_ENTER:    fsm_process_event(&fsm, DC_CORE_EVENT_TIME_ADJ_TRIGGER,  NULL); break;
        case DIGITAL_CLOCK_CMD_ESCAPE:   fsm_process_event(&fsm, DC_CORE_EVENT_TIME_ADJ_CANCEL,   NULL); break;
        case DIGITAL_CLOCK_CMD_NUM_NEXT: fsm_process_event(&fsm, DC_CORE_EVENT_TIME_ADJ_NEXT_VAL, NULL); break;
        case DIGITAL_CLOCK_CMD_NUM_PREV: fsm_process_event(&fsm, DC_CORE_EVENT_TIME_ADJ_PREV_VAL, NULL); break;
        case DIGITAL_CLOCK_CMD_NUM_UP:   fsm_process_event(&fsm, DC_CORE_EVENT_TIME_ADJ_INC_VAL,  NULL); break;
        case DIGITAL_CLOCK_CMD_NUM_DOWN: fsm_process_event(&fsm, DC_CORE_EVENT_TIME_ADJ_DEC_VAL,  NULL); break;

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
            uint8_t num = cmd - DIGITAL_CLOCK_CMD_NUM_0;

            fsm_process_event(&fsm, DC_CORE_EVENT_TIME_ADJ_CMD_NUM, &num);
        }
        break;

        default:
        {
            debug_println(DC_CORE_DEBUG_PREFIX "Unknown command received!");
        }
        break;
    }
}

static void start_time_adj_for_val(int8_t val_ind)
{
    if (val_ind < DC_CORE_TIME_ADJ_VAL_FIRST)
        time_adj_curr_val_index = DC_CORE_TIME_ADJ_VAL_LAST;
    else if (val_ind > DC_CORE_TIME_ADJ_VAL_LAST)
        time_adj_curr_val_index = DC_CORE_TIME_ADJ_VAL_FIRST;
    else
        time_adj_curr_val_index = val_ind;

    time_adj_curr_val = get_display_time_val_by_index(time_adj_curr_val_index);

    clear_display_time_val_by_index(time_adj_curr_val_index);

    time_adj_ind_half_period_start_ms = platform_get_ms();

    time_adj_edit_digit_index = 0;
}

static void fsm_cmd_turn_on(void *event_data)
{
    (void)event_data;

    digital_display_print(WELCOME_MSG_TEXT);

    welcome_msg_start_ms = platform_get_ms();

    // if started at 0 milliseconds - the logic won't work. So just increment it in such case - the exact timing is negligible
    if (!welcome_msg_start_ms)
        welcome_msg_start_ms++;
}

static void fsm_cmd_turn_off(void *event_data)
{
    (void)event_data;

    time_adj_ind_half_period_start_ms = 0;

    digital_display_print(GOODBYE_MSG_TEXT);

    goodbye_msg_start_ms = platform_get_ms();
}

static void fsm_get_and_display_rtc_data(void *event_data)
{
    (void)event_data;

    uint8_t hours = rtc_get_hours();
    uint8_t minutes = rtc_get_minutes();
    uint8_t seconds = rtc_get_seconds();
    int8_t temperature = rtc_get_temperature();

    // This #if is to not use precious RAM and performance-expensive snprintf if debug is disabled anyway
    #if CONFIG_DEBUG_ENABLED
        const char debug_msg_fmt[] = DC_CORE_DEBUG_PREFIX "Time: hh: %.2d, mm: %.2d, ss: %.2d";
        char debug_msg[sizeof(debug_msg_fmt)+8] = {0};
        (void)snprintf(debug_msg, sizeof(debug_msg), debug_msg_fmt, hours, minutes, seconds);
        debug_println(debug_msg);
    #endif

    // TODO: error handling if any of the values is incorrect?

    char display_text[CLOCK_DISPLAY_CHARS_COUNT + 1] = {'\0'};
    // Due to the connection, display's 7th symbol is not connected and not displayed,
    // so it is skipped. But we need 'minus' sign for negative temperature,
    // which is outputted separately at char position 6
    (void)snprintf(display_text, sizeof(display_text), "%.2d%.2d%.2d%c %.2d",
                    hours, minutes, seconds,
                    temperature < 0 ? '-' : ' ',
                    temperature > 0 ? temperature : -temperature);

    digital_display_print(display_text);
}

static void fsm_init_time_adjustment(void *event_data)
{
    (void)event_data;

    start_time_adj_for_val(DC_CORE_TIME_ADJ_VAL_FIRST);
}

static void fsm_adjust_next_time_val(void *event_data)
{
    (void)event_data;

    set_display_time_val_by_index(time_adj_curr_val_index, time_adj_curr_val);

    start_time_adj_for_val(time_adj_curr_val_index + 1);
}

static void fsm_adjust_prev_time_val(void *event_data)
{
    (void)event_data;

    set_display_time_val_by_index(time_adj_curr_val_index, time_adj_curr_val);

    start_time_adj_for_val(time_adj_curr_val_index - 1);
}

static void fsm_time_adj_inc_val(void *event_data)
{
    (void)event_data;

    time_adj_curr_val++;

    if (((time_adj_curr_val_index == DC_CORE_TIME_ADJ_VAL_HOURS) && (time_adj_curr_val > RTC_HOURS_MAX))
    ||  ((time_adj_curr_val_index == DC_CORE_TIME_ADJ_VAL_MINUTES) && (time_adj_curr_val > RTC_MINUTES_MAX))
    ||  ((time_adj_curr_val_index == DC_CORE_TIME_ADJ_VAL_SECONDS) && (time_adj_curr_val > RTC_SECONDS_MAX)))
    {
        time_adj_curr_val = 0;
    }

    set_display_time_val_by_index(time_adj_curr_val_index, time_adj_curr_val);

    time_adj_ind_half_period_start_ms = platform_get_ms();
}

static void fsm_time_adj_dec_val(void *event_data)
{
    (void)event_data;

    time_adj_curr_val--;

    if ((time_adj_curr_val_index == DC_CORE_TIME_ADJ_VAL_HOURS) && (time_adj_curr_val > RTC_HOURS_MAX))
    {
        time_adj_curr_val = RTC_HOURS_MAX;
    }
    else if ((time_adj_curr_val_index == DC_CORE_TIME_ADJ_VAL_MINUTES) && (time_adj_curr_val > RTC_MINUTES_MAX))
    {
        time_adj_curr_val = RTC_MINUTES_MAX;
    }
    else if ((time_adj_curr_val_index == DC_CORE_TIME_ADJ_VAL_SECONDS) && (time_adj_curr_val > RTC_SECONDS_MAX))
    {
        time_adj_curr_val = RTC_SECONDS_MAX;
    }

    set_display_time_val_by_index(time_adj_curr_val_index, time_adj_curr_val);

    time_adj_ind_half_period_start_ms = platform_get_ms();
}

static void fsm_time_adj_set_digit(void *event_data)
{
    if (event_data)
    {
        uint8_t edit_digit = *(uint8_t*)event_data;

        uint8_t new_time_val = time_adj_edit_digit_index ? time_adj_curr_val - (time_adj_curr_val % 10) + edit_digit
                                                         : (edit_digit * 10) + (time_adj_curr_val % 10);

        if (((time_adj_curr_val_index == DC_CORE_TIME_ADJ_VAL_HOURS) && (new_time_val <= RTC_HOURS_MAX))
        ||  ((time_adj_curr_val_index == DC_CORE_TIME_ADJ_VAL_MINUTES) && (new_time_val <= RTC_MINUTES_MAX))
        ||  ((time_adj_curr_val_index == DC_CORE_TIME_ADJ_VAL_SECONDS) && (new_time_val <= RTC_SECONDS_MAX)))
        {
            time_adj_curr_val = new_time_val;

            set_display_time_val_by_index(time_adj_curr_val_index, time_adj_curr_val);

            time_adj_edit_digit_index = !time_adj_edit_digit_index;

            time_adj_ind_half_period_start_ms = platform_get_ms();
        }
    }
}

static void fsm_confirm_time_adjustment(void *event_data)
{
    (void)event_data;

    time_adj_ind_half_period_start_ms = 0;

    set_display_time_val_by_index(time_adj_curr_val_index, time_adj_curr_val);

    rtc_set_hours(get_display_time_val_by_index(DC_CORE_TIME_ADJ_VAL_HOURS));
    rtc_set_minutes(get_display_time_val_by_index(DC_CORE_TIME_ADJ_VAL_MINUTES));
    rtc_set_seconds(get_display_time_val_by_index(DC_CORE_TIME_ADJ_VAL_SECONDS));
}

static void fsm_cancel_time_adjustment(void *event_data)
{
    (void)event_data;

    time_adj_ind_half_period_start_ms = 0;

    fsm_get_and_display_rtc_data(NULL);
}

static inline uint8_t two_char_digits_to_dec_num(char digit_1, char digit_2)
{
    return ((digit_1 - '0') * 10) + (digit_2 - '0');
}

static inline void dec_num_to_two_char_digits(uint8_t num, char *digit_1, char *digit_2)
{
    *digit_1 = (num / 10) + '0';
    *digit_2 = (num % 10) + '0';
}

static inline uint8_t get_display_time_val_by_index(int8_t val_ind)
{
    return two_char_digits_to_dec_num(digital_display_get_char(val_ind * 2),
                                      digital_display_get_char((val_ind * 2) + 1));
}

static inline void set_display_time_val_by_index(int8_t val_ind, uint8_t val)
{
    char digit_1 = '\0';
    char digit_2 = '\0';

    dec_num_to_two_char_digits(val, &digit_1, &digit_2);

    digital_display_set_char(val_ind * 2, digit_1);
    digital_display_set_char((val_ind * 2) + 1, digit_2);
}

static inline void clear_display_time_val_by_index(int8_t val_ind)
{
    digital_display_set_char(val_ind * 2, ' ');
    digital_display_set_char((val_ind * 2) + 1, ' ');    
}