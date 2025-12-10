#include "drivers/io/ir_remote_cmd_receiver_io/ir_remote_cmd_receiver_io.h"

// List of recognizable IR protocols:
#define DECODE_NEC
// #define DECODE_DENON
// #define DECODE_JVC
// #define DECODE_KASEIKYO
// #define DECODE_PANASONIC
// #define DECODE_SAMSUNG
// #define DECODE_SONY
// #define DECODE_RC5
// #define DECODE_RC6
// #define DECODE_BOSEWAVE
// #define DECODE_LEGO_PF
// #define DECODE_MAGIQUEST
// #define DECODE_WHYNTER
// #define DECODE_FAST
// #define DECODE_DISTANCE_WIDTH
// #define DECODE_HASH
// #define DECODE_BEO

#include <Arduino.h>
#include <IRremote.hpp>
#include "digital_clock_cmd_receiver.h"

static void data_received_callback();
static inline digital_clock_ctrl_cmd_t map_decoded_NEC_cmd(uint16_t nec_cmd);

static volatile bool is_data_received = false;

void ir_remote_cmd_receiver_io_init(void *const init_data)
{
    if (init_data)
    {
        IrReceiver.begin(((ir_remote_cmd_receiver_io_init_data_t*)init_data)->ir_receive_pin);

        IrReceiver.registerReceiveCompleteCallback(&data_received_callback);
    }
}

size_t ir_remote_cmd_receiver_io_read(uint8_t *data_in, size_t data_in_sz)
{
    size_t read = 0;

    if (data_in && data_in_sz && is_data_received)
    {
        if (IrReceiver.decode())
        {
            switch (IrReceiver.decodedIRData.protocol)
            {
                case NEC:
                {
                    *data_in = (uint8_t)map_decoded_NEC_cmd(IrReceiver.decodedIRData.command);
                    read = 1;
                }
                break;

                default:
                break;
            }
        }

        is_data_received = false;

        IrReceiver.resume();
    }

    return read;
}

size_t ir_remote_cmd_receiver_io_write(uint8_t *data_out, size_t data_out_sz)
{
    // Sending data not needed for the commands receiver
    (void)data_out;
    (void)data_out_sz;

    return 0;
}

static void data_received_callback()
{
    is_data_received = true;
}

static inline digital_clock_ctrl_cmd_t map_decoded_NEC_cmd(uint16_t nec_cmd)
{
    switch (nec_cmd)
    {
        case 0x88: return DIGITAL_CLOCK_CMD_ON_OFF;
        case 0x92: return DIGITAL_CLOCK_CMD_NUM_0;
        case 0x87: return DIGITAL_CLOCK_CMD_NUM_1;
        case 0x86: return DIGITAL_CLOCK_CMD_NUM_2;
        case 0x85: return DIGITAL_CLOCK_CMD_NUM_3;
        case 0x8B: return DIGITAL_CLOCK_CMD_NUM_4;
        case 0x8A: return DIGITAL_CLOCK_CMD_NUM_5;
        case 0x89: return DIGITAL_CLOCK_CMD_NUM_6;
        case 0x8F: return DIGITAL_CLOCK_CMD_NUM_7;
        case 0x8E: return DIGITAL_CLOCK_CMD_NUM_8;
        case 0x8D: return DIGITAL_CLOCK_CMD_NUM_9;
        case 0x95: return DIGITAL_CLOCK_CMD_NUM_UP;
        case 0x9A: return DIGITAL_CLOCK_CMD_NUM_DOWN;
        case 0x99: return DIGITAL_CLOCK_CMD_NUM_NEXT;
        case 0x9B: return DIGITAL_CLOCK_CMD_NUM_PREV;
        case 0x9E: return DIGITAL_CLOCK_CMD_ENTER;
        case 0x96: return DIGITAL_CLOCK_CMD_ESCAPE;
        // case 0x91: return DIGITAL_CLOCK_CMD_EASTER_EGG // Fn button

        default:
        break;
    }

    return DIGITAL_CLOCK_CMD_UNKNOWN;
}