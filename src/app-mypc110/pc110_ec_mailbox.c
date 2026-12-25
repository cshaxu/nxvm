#include "lib/types/memory_interface.h"
#include "app-mypc110/pc110_ec_mailbox_interface.h"

#define APP_MYPC110_EC_DATA_PORT 0x15e8u
#define APP_MYPC110_EC_COMMAND_STATUS_PORT 0x15ecu
#define APP_MYPC110_EC_RAM_START 0x40u
/* L1 compatibility delay; not a measured controller timing. */
#define APP_MYPC110_EC_CONTROL_DELAY_TICKS 200000u

static void app_mypc110_ec_mailbox_reply(app_mypc110_ec_mailbox *mailbox, lib_u8 value)
{
    mailbox->reply = value;
    mailbox->reply_pending = LIB_TRUE;
}

static lib_status app_mypc110_ec_mailbox_read(void *owner, lib_u16 port,
    lib_u64 tick, lib_u32 *out_value)
{
    app_mypc110_ec_mailbox *mailbox = owner;

    if (mailbox == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (mailbox->control_pending) {
        if (!mailbox->control_timing_started) {
            mailbox->control_start_tick = tick;
            mailbox->control_timing_started = LIB_TRUE;
        } else if (tick < mailbox->control_start_tick) {
            mailbox->control_start_tick = tick;
        } else if (tick - mailbox->control_start_tick >= APP_MYPC110_EC_CONTROL_DELAY_TICKS &&
            !mailbox->reply_pending) {
            app_mypc110_ec_mailbox_reply(mailbox,
                mailbox->ram[0xffu - APP_MYPC110_EC_RAM_START]);
            mailbox->control_pending = LIB_FALSE;
        }
    }
    if (port == APP_MYPC110_EC_COMMAND_STATUS_PORT) {
        *out_value = mailbox->reply_pending ? 1u : 0u;
    } else if (port == APP_MYPC110_EC_DATA_PORT) {
        *out_value = mailbox->reply;
        mailbox->reply_pending = LIB_FALSE;
    } else return LIB_STATUS_UNSUPPORTED;
    return LIB_STATUS_OK;
}

static lib_status app_mypc110_ec_mailbox_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    app_mypc110_ec_mailbox *mailbox = owner;

    (void)access_bytes;
    if (mailbox == LIB_NULL || value > 0xffu) return LIB_STATUS_INVALID_ARGUMENT;
    if (port == APP_MYPC110_EC_COMMAND_STATUS_PORT) {
        mailbox->command = (lib_u8)value;
        mailbox->parameter_count = 0u;
        switch (mailbox->command) {
        case 0x05u:
            app_mypc110_ec_mailbox_reply(mailbox, 0x21u);
            break;
        case 0x10u:
            /* L2: the selected controller's 10h handler posts AAh on DBB1.
             * Its other peripheral effects are outside this mailbox model. */
            app_mypc110_ec_mailbox_reply(mailbox, 0xaau);
            break;
        case 0x21u:
            app_mypc110_ec_mailbox_reply(mailbox,
                (lib_u8)(mailbox->ram[0xcfu - APP_MYPC110_EC_RAM_START] | 0xf0u));
            break;
        case 0xfcu:
            app_mypc110_ec_mailbox_reply(mailbox, mailbox->ram[0u]);
            break;
        default: break;
        }
    } else if (port == APP_MYPC110_EC_DATA_PORT) {
        mailbox->data = (lib_u8)value;
        if (mailbox->command >= 0xd4u && mailbox->command <= 0xd6u &&
            mailbox->parameter_count == 1u) {
            if (mailbox->address >= APP_MYPC110_EC_RAM_START &&
                mailbox->address - APP_MYPC110_EC_RAM_START < APP_MYPC110_EC_RAM_BYTES)
                mailbox->ram[mailbox->address - APP_MYPC110_EC_RAM_START] = (lib_u8)value;
            mailbox->parameter_count = 2u;
        } else if (mailbox->parameter_count == 0u) {
            mailbox->parameter_count = 1u;
            switch (mailbox->command) {
            case 0x0au:
                mailbox->ram[0xffu - APP_MYPC110_EC_RAM_START] = (lib_u8)value;
                mailbox->control_pending = (value & 0x40u) == 0u;
                mailbox->control_timing_started = LIB_FALSE;
                break;
            case 0x22u:
                mailbox->ram[0xd0u - APP_MYPC110_EC_RAM_START] = (lib_u8)(
                    (mailbox->ram[0xd0u - APP_MYPC110_EC_RAM_START] & 0xf0u) |
                    (~value & 0x0fu));
                break;
            case 0x23u:
                mailbox->ram[0xd1u - APP_MYPC110_EC_RAM_START] = (lib_u8)(
                    (mailbox->ram[0xd1u - APP_MYPC110_EC_RAM_START] & 1u) |
                    ((~value << 1u) & 0xfeu));
                break;
            case 0xd0u:
            case 0xd1u:
            case 0xd2u:
                mailbox->address = (lib_u16)(((mailbox->command & 3u) << 8u) | value);
                if (mailbox->address >= APP_MYPC110_EC_RAM_START &&
                    mailbox->address - APP_MYPC110_EC_RAM_START < APP_MYPC110_EC_RAM_BYTES)
                    app_mypc110_ec_mailbox_reply(mailbox,
                        mailbox->ram[mailbox->address - APP_MYPC110_EC_RAM_START]);
                break;
            case 0xd4u:
            case 0xd5u:
            case 0xd6u:
                /* The selected image's D4 entry falls through its BRK/RTI
                 * into D5. Do not incorrectly alias page-1 writes onto RAM 0. */
                mailbox->address = (lib_u16)((mailbox->command == 0xd6u ?
                    0x0200u : 0x0100u) | value);
                break;
            default: break;
            }
        }
    } else return LIB_STATUS_UNSUPPORTED;
    return LIB_STATUS_OK;
}

lib_status app_mypc110_ec_mailbox_install_routes(x86_core_base_machine_context *machine,
    app_mypc110_ec_mailbox *mailbox)
{
    const x86_core_base_machine_port_route routes[] = {
        {APP_MYPC110_EC_DATA_PORT, app_mypc110_ec_mailbox_read, app_mypc110_ec_mailbox_write,
            mailbox, LIB_FALSE, 0u},
        {APP_MYPC110_EC_COMMAND_STATUS_PORT, app_mypc110_ec_mailbox_read,
            app_mypc110_ec_mailbox_write, mailbox, LIB_FALSE, 0u}
    };

    if (machine == LIB_NULL || mailbox == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_status status = x86_core_base_machine_install_port_routes(machine, routes,
        sizeof(routes) / sizeof(routes[0]));
    if (status == LIB_STATUS_OK) {
        /* L2 cold RAM facts from the original controller initialization,
         * not a live chipset capture or a second MCU firmware interpreter. */
        *mailbox = (app_mypc110_ec_mailbox) {.ram = {
            [0x00] = 0x30u, [0x01] = 0x01u, [0x02] = 0x0bu,
            [0x05] = 0x04u, [0x07] = 0xf8u, [0x08] = 0xceu,
            [0x09] = 0x0bu, [0x0a] = 0x10u, [0x0b] = 0x20u,
            [0x0c] = 0x15u, [0x10] = 0x0bu, [0x18] = 0x02u,
            [0x19] = 0x87u, [0x27] = 0x02u, [0x56] = 0x2bu,
            [0x91] = 0x10u, [0xbf] = 0xffu}};
        lib_memory_set(mailbox->ram + 0x100u - APP_MYPC110_EC_RAM_START, 0xff, 19u);
        lib_memory_set(mailbox->ram + 0x13fu - APP_MYPC110_EC_RAM_START, 0xea, 180u);
        mailbox->ram[0x144u - APP_MYPC110_EC_RAM_START] = 0x14u;
    }
    return status;
}
