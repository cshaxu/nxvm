/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_KBC8042_CONTROLLER_H
#define IBMPC_HARDWARE_CHIPS_KBC8042_CONTROLLER_H
#include "ibmpc-hardware/chips/kbc8042/kbc8042_interface.h"
#define IBMPC_HARDWARE_CHIPS_KBC8042_FIFO_CAPACITY 64u
#define IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY 64u
#define IBMPC_HARDWARE_CHIPS_KBC8042_RESPONSE_CAPACITY 4u

#define IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_TRANSLATION 0x40u
#define IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_IRQ12 0x02u
#define IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_KEYBOARD 0x10u
#define IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_DISABLE_AUX 0x20u
#define IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_PC_MODE 0x20u
#define IBMPC_HARDWARE_CHIPS_KBC8042_COMMAND_INHIBIT_OVERRIDE 0x08u

#define IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_OBF 0x01 /* output buffer contains a byte */
#define IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_IBF 0x02 /* synchronous command/data processing */
#define IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_SYS 0x04 /* controller self test/system flag */
#define IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_CD  0x08 /* last write selected the command port */
#define IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_INHIBIT 0x10 /* keyboard inhibit switch is released */
#define IBMPC_HARDWARE_CHIPS_KBC8042_STATUS_AUX 0x20 /* current output byte has AUX origin */


typedef enum ibmpc_hardware_chips_kbc8042_pending_write {
    IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_NONE,
    IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_COMMAND_BYTE,
    IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_OUTPUT_PORT,
    IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_AUX_DEVICE,
    IBMPC_HARDWARE_CHIPS_KBC8042_PENDING_AUX_DISCARD
} ibmpc_hardware_chips_kbc8042_pending_write;

typedef struct ibmpc_hardware_chips_kbc8042_data {
    lib_u8 command_byte;
    lib_u8 output_port;
    lib_u8 input_port;
    lib_u8 test_inputs;
    lib_u8 fifo[IBMPC_HARDWARE_CHIPS_KBC8042_FIFO_CAPACITY];
    ibmpc_hardware_chips_kbc8042_origin fifo_origin[IBMPC_HARDWARE_CHIPS_KBC8042_FIFO_CAPACITY];
    lib_u8 fifo_head;
    lib_u8 fifo_count;
    lib_u8 last_output_read;
    lib_u8 special_read_data;
    lib_bool special_read_pending;
    lib_u8 keyboard_serial[IBMPC_HARDWARE_CHIPS_KBC8042_KEYBOARD_SERIAL_CAPACITY];
    lib_u8 keyboard_serial_head;
    lib_u8 keyboard_serial_count;
    ibmpc_hardware_chips_kbc8042_pending_write pending_write;
    lib_bool input_buffer_full;
    lib_bool last_write_command;
    lib_bool output_inhibit_released;
    lib_bool irq1_asserted;
    lib_bool irq12_asserted;
    lib_bool aux_enabled;
    lib_bool set2_break_pending;
    lib_u8 set2_pause_bytes[8];
    lib_u8 set2_pause_count;
    lib_u8 delayed_response[IBMPC_HARDWARE_CHIPS_KBC8042_RESPONSE_CAPACITY];
    ibmpc_hardware_chips_kbc8042_origin delayed_response_origin;
    lib_u8 delayed_response_count;
    lib_u8 delayed_response_index;
    lib_u8 response_status_polls_remaining;
    lib_u32 response_remaining_ticks;
    lib_u32 serial_delivery_remaining_ticks;
    lib_u32 command_response_ticks;
    lib_u32 serial_delivery_ticks;
    lib_u32 output_pulse_ticks;
    lib_u32 output_pulse_remaining_ticks;
    lib_u8 output_pulse_mask;
    lib_u8 command_response_status_polls;
} ibmpc_hardware_chips_kbc8042_data;


struct ibmpc_hardware_chips_kbc8042_device {
    ibmpc_hardware_chips_kbc8042_data data;
    ibmpc_hardware_chips_kbc8042_link link;
    lib_bool aux_present;
    lib_bool retain_output_read;
    lib_u8 reset_output_port;
    lib_bool reset_system_flag;
    lib_bool reset_command_byte_configured;
    lib_u8 reset_command_byte;
};
#endif
