#include "lib/base/text_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "product/command_interface.h"

#include "machine/debug_interface.h"
#include "core/opcode_interface.h"
#include "emulator/product/monitor_interface.h"
#include "lib/types/file_interface.h"
#include "emulator/snapshot/snapshot_interface.h"

#define APP_MYNES_PRODUCT_COMMAND_PATH_CAPACITY 1024u

static void app_mynes_product_command_result(emulator_session_command_result *out_result,
    const char *text);
static void app_mynes_product_command_set_debug_prompt(emulator_session_command_result *out_result);
static lib_bool app_mynes_product_command_submit_fixed(void *opaque,
    emulator_product_monitor_command fixed_command,
    emulator_session_machine_state state, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result);
static lib_status app_mynes_product_command_lifecycle_preflight(void *opaque,
    emulator_product_monitor_command command,
    emulator_session_command_result *out_result);
static lib_bool app_mynes_product_command_submit_extension(void *opaque,
    emulator_session_machine_state state, const char *name,
    const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result);

/* Emulator Product supplies fixed command rows and the outer help layout.
 * MyNES contributes content only; it never supplies headings or line endings. */
static const emulator_product_help_row app_mynes_product_command_help_extension_rows[] = {
    {"speed [standard|turbo]", "show speed or change it while stopped/paused"},
    {"rom insert <file>", "insert a read-only iNES cartridge while stopped/paused"},
    {"rom eject", "eject the cartridge while stopped/paused"}
};

static const emulator_product_help_row app_mynes_product_command_help_hotkey_rows[] = {
    {"W/A/S/D", "D-pad"},
    {"J/Ctrl", "B"},
    {"K/Alt", "A"},
    {"Enter", "Start"},
    {"Shift", "Select"},
    {"Esc", "Pause or Resume"}
};

emulator_product_help_map app_mynes_product_command_hotkey_help(void)
{
    return (emulator_product_help_map){app_mynes_product_command_help_hotkey_rows,
        sizeof(app_mynes_product_command_help_hotkey_rows) / sizeof(app_mynes_product_command_help_hotkey_rows[0])};
}

static lib_bool app_mynes_product_command_set_media(app_mynes_product_command_context *context,
                                      const char *path)
{
    if (context->set_media != LIB_NULL)
        return context->set_media(context->media_context, path);
    return emulator_machine_set_removable_media(context->machine, path,
                                              LIB_STORAGE_MEDIUM_READONLY);
}

static const lib_u8 app_mynes_product_command_debug_help[] =
    "MyNES debug commands (paused cartridge required)\n"
    "  r                         show RP2A03 registers\n"
    "  d <addr> [count]          display 1..256 bytes\n"
    "  e <addr> <bytes>          write 1..64 RAM bytes\n"
    "  u <addr> [n]              disassemble 1..32 instructions\n"
    "  t [count]                 execute 1..1000 instructions\n"
    "  b <addr>                  add a breakpoint\n"
    "  bc <addr>                 remove a breakpoint\n"
    "  bl                        list breakpoints\n"
    "  z                         soft-reset; preserves RAM\n"
    "  q                         return to monitor\n";

static lib_u16 app_mynes_product_command_read_u16(const lib_u8 *bytes)
{
    return (lib_u16)bytes[0] | ((lib_u16)bytes[1] << 8u);
}

static lib_u32 app_mynes_product_command_read_u32(const lib_u8 *bytes)
{
    return (lib_u32)bytes[0] | ((lib_u32)bytes[1] << 8u) |
           ((lib_u32)bytes[2] << 16u) | ((lib_u32)bytes[3] << 24u);
}

static void app_mynes_product_command_write_u16(lib_u8 *bytes, lib_u16 value)
{
    bytes[0] = (lib_u8)value;
    bytes[1] = (lib_u8)(value >> 8u);
}

static void app_mynes_product_command_write_u32(lib_u8 *bytes, lib_u32 value)
{
    bytes[0] = (lib_u8)value;
    bytes[1] = (lib_u8)(value >> 8u);
    bytes[2] = (lib_u8)(value >> 16u);
    bytes[3] = (lib_u8)(value >> 24u);
}

static void app_mynes_product_command_debug_header(lib_u8 *request, lib_u16 operation,
                                     lib_u32 payload_size)
{
    app_mynes_product_command_write_u16(request, APP_MYNES_MACHINE_DEBUG_VERSION);
    app_mynes_product_command_write_u16(request + 2u, operation);
    app_mynes_product_command_write_u32(request + 4u, payload_size);
}

static lib_bool app_mynes_product_command_debug_execute(app_mynes_product_command_context *context,
                                          const lib_u8 *request, lib_size request_size, lib_u8 *response,
                                          lib_size response_capacity, lib_size *out_size)
{
    emulator_machine_debug_lease lease;

    if (context == LIB_NULL || context->machine == LIB_NULL || out_size == LIB_NULL ||
        emulator_machine_debug_acquire(context->machine, &lease) != LIB_STATUS_OK)
        return LIB_FALSE;
    return emulator_machine_debug_execute_with_lease(context->machine, &lease,
                                                   request, request_size, response, response_capacity, out_size) == LIB_STATUS_OK;
}

static lib_bool app_mynes_product_command_debug_ready(const app_mynes_product_command_context *context,
                                        emulator_session_machine_state state)
{
    return context != LIB_NULL && context->machine != LIB_NULL &&
           state == EMULATOR_SESSION_MACHINE_PAUSED && context->cartridge_present;
}

static lib_bool app_mynes_product_command_guest_trapped(app_mynes_product_command_context *context,
                                          lib_bool *out_trapped)
{
    lib_u8 request[8] = {0};
    lib_u8 response[64];
    lib_size size = 0u;

    if (out_trapped == LIB_NULL)
        return LIB_FALSE;
    app_mynes_product_command_debug_header(request, APP_MYNES_MACHINE_DEBUG_OBSERVE, 0u);
    if (!app_mynes_product_command_debug_execute(context, request, sizeof(request), response,
                                   sizeof(response), &size) ||
        size != 52u)
        return LIB_FALSE;
    *out_trapped = response[46] != 0u;
    return LIB_TRUE;
}

static const char *app_mynes_product_command_skip_space(const char *text)
{
    while (*text == ' ' || *text == '\t')
        ++text;
    return text;
}

static lib_bool app_mynes_product_command_parse_u16(const char *text, const char **out_end,
                                      lib_u16 *out_value)
{
    lib_u32 value = 0u;
    lib_u32 base = 10u;
    lib_u32 digit;
    const char *cursor = text;

    if (*cursor == '$')
    {
        base = 16u;
        ++cursor;
    }
    else if (cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X'))
    {
        base = 16u;
        cursor += 2;
    }
    if (*cursor == '\0')
        return LIB_FALSE;
    for (;;)
    {
        if (*cursor >= '0' && *cursor <= '9')
            digit = (lib_u32)(*cursor - '0');
        else if (base == 16u && *cursor >= 'a' && *cursor <= 'f')
            digit = (lib_u32)(*cursor - 'a' + 10);
        else if (base == 16u && *cursor >= 'A' && *cursor <= 'F')
            digit = (lib_u32)(*cursor - 'A' + 10);
        else
            break;
        if (digit >= base || value > (65535u - digit) / base)
            return LIB_FALSE;
        value = value * base + digit;
        ++cursor;
    }
    if (cursor == text || (base == 16u && (cursor == text + 1u ||
                                           (text[0] == '0' && cursor == text + 2u))))
        return LIB_FALSE;
    *out_value = (lib_u16)value;
    *out_end = cursor;
    return LIB_TRUE;
}

static lib_bool app_mynes_product_command_end(const char *text)
{
    return *app_mynes_product_command_skip_space(text) == '\0';
}

/* Emulator owns quoting. Copy the decoded path before the callback returns;
 * MyNES retains its bounded ASCII media-path contract. */
static lib_bool app_mynes_product_command_copy_path(const char *text, char *out_path,
                                      lib_size capacity)
{
    lib_size length = lib_text_length(text);
    if (length == 0u || length >= capacity) return LIB_FALSE;
    for (lib_size i = 0u; i < length; ++i) {
        if ((lib_u8)text[i] < 0x20u || (lib_u8)text[i] >= 0x7fu)
            return LIB_FALSE;
    }
    lib_memory_copy(out_path, text, length + 1u);
    return LIB_TRUE;
}

static void app_mynes_product_command_message(char *target, lib_size target_capacity,
                                const char *text);

static void app_mynes_product_command_result(emulator_session_command_result *out_result,
                               const char *text)
{
    *out_result = (emulator_session_command_result){0};
    app_mynes_product_command_message(out_result->text, sizeof(out_result->text), text);
    out_result->arm_prompt = LIB_TRUE;
    (void)lib_c_snprintf(out_result->prompt, sizeof(out_result->prompt), "%s",
        EMULATOR_SESSION_MONITOR_PROMPT);
}

static void app_mynes_product_command_set_debug_prompt(emulator_session_command_result *out_result)
{
    lib_size length;

    if (out_result == LIB_NULL) return;
    length = lib_text_length(out_result->text);
    while (length != 0u && (out_result->text[length - 1u] == '\r' ||
                            out_result->text[length - 1u] == '\n'))
        --length;
    out_result->text[length] = '\0';
    out_result->prompt[0] = '-';
    out_result->prompt[1] = '\0';
}

static void app_mynes_product_command_complete_snapshot(app_mynes_product_command_context *context,
                                          app_mynes_product_command_snapshot_result pending, lib_status status, lib_bool was_paused,
                                          emulator_session_command_result *out_result)
{
    if (pending == APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_SAVED && was_paused)
    {
        app_mynes_product_command_result(out_result, status == LIB_STATUS_OK ? "Machine saved and paused.\n" : "Cannot save machine state.\n");
    }
    else if (status == LIB_STATUS_OK ||
             (pending == APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_SAVED &&
              emulator_machine_state_get(context->machine) == EMULATOR_MACHINE_PAUSED))
    {
        context->pending_snapshot = status == LIB_STATUS_OK ? pending : APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_SAVE_FAILED;
        *out_result = (emulator_session_command_result){0};
    }
    else
        app_mynes_product_command_result(out_result, pending == APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_SAVED ? "Cannot save machine state.\n" : "Cannot load machine state.\n");
}

static void app_mynes_product_command_save_snapshot(app_mynes_product_command_context *context, const char *path,
                                      emulator_session_command_result *out_result)
{
    lib_bool was_paused = emulator_machine_state_get(context->machine) ==
                          EMULATOR_MACHINE_PAUSED;
    lib_status status = emulator_snapshot_save(context->machine, path);
    app_mynes_product_command_complete_snapshot(context, APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_SAVED, status,
                                  was_paused, out_result);
}

static void app_mynes_product_command_load_snapshot(app_mynes_product_command_context *context, const char *path,
                                      emulator_session_command_result *out_result)
{
    lib_status status = emulator_snapshot_load(context->machine, path);
    app_mynes_product_command_complete_snapshot(context, APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_LOADED, status,
                                  LIB_FALSE, out_result);
}

static void app_mynes_product_command_message(char *target, lib_size target_capacity,
                                const char *text)
{
    lib_size length = text == LIB_NULL ? 0u : lib_text_length(text);

    if (target == LIB_NULL || target_capacity == 0u)
        return;
    if (length >= target_capacity)
        length = target_capacity - 1u;
    while (length != 0u && (text[length - 1u] == '\r' || text[length - 1u] == '\n'))
        --length;
    if (length != 0u)
        lib_memory_copy(target, text, length);
    if (length != 0u && length + 2u < target_capacity) {
        target[length++] = '\r';
        target[length++] = '\n';
    }
    target[length] = '\0';
}

static const char *app_mynes_product_command_after(const char *line, const char *lowercase)
{
    while (*lowercase != '\0')
    {
        char value = *line;
        if (value >= 'A' && value <= 'Z')
            value = (char)(value + ('a' - 'A'));
        if (value != *lowercase)
            return LIB_NULL;
        ++line;
        ++lowercase;
    }
    return *line ? line : LIB_NULL;
}

static void app_mynes_product_command_regs(app_mynes_product_command_context *context,
                             emulator_session_command_result *out_result)
{
    lib_u8 request[8] = {0};
    lib_u8 response[64];
    lib_size size = 0u;

    app_mynes_product_command_debug_header(request, APP_MYNES_MACHINE_DEBUG_OBSERVE, 0u);
    if (!app_mynes_product_command_debug_execute(context, request, sizeof(request), response,
                                   sizeof(response), &size) ||
        size != 52u)
    {
        app_mynes_product_command_result(out_result, "Debugger request failed.\n");
        return;
    }
    lib_c_snprintf(out_result->text, sizeof(out_result->text),
                   "A=%02X X=%02X Y=%02X S=%02X P=%02X PC=%04X cycles=%llu instructions=%llu\n",
                   response[12], response[13], response[14], response[15], response[16],
                   app_mynes_product_command_read_u16(response + 18u),
                   (unsigned long long)((lib_u64)app_mynes_product_command_read_u32(response + 20u) |
                                        ((lib_u64)app_mynes_product_command_read_u32(response + 24u) << 32u)),
                   (unsigned long long)((lib_u64)app_mynes_product_command_read_u32(response + 28u) |
                                        ((lib_u64)app_mynes_product_command_read_u32(response + 32u) << 32u)));
}

static void app_mynes_product_command_mem(app_mynes_product_command_context *context, const char *arguments,
                            emulator_session_command_result *out_result)
{
    lib_u8 request[12] = {0};
    lib_u8 response[272];
    lib_u16 address;
    lib_u16 count = 64u;
    const char *cursor = app_mynes_product_command_skip_space(arguments);
    lib_size size = 0u;
    lib_size written = 0u;
    lib_u32 index;

    if (!app_mynes_product_command_parse_u16(cursor, &cursor, &address))
    {
        app_mynes_product_command_result(out_result, "mem requires an address.\n");
        return;
    }
    cursor = app_mynes_product_command_skip_space(cursor);
    if (!app_mynes_product_command_end(cursor) && (!app_mynes_product_command_parse_u16(cursor, &cursor, &count) ||
                                     count == 0u || count > 256u || !app_mynes_product_command_end(cursor)))
    {
        app_mynes_product_command_result(out_result, "mem count must be 1..256.\n");
        return;
    }
    app_mynes_product_command_debug_header(request, APP_MYNES_MACHINE_DEBUG_PEEK, 4u);
    app_mynes_product_command_write_u16(request + 8u, address);
    app_mynes_product_command_write_u16(request + 10u, count);
    if (!app_mynes_product_command_debug_execute(context, request, sizeof(request), response,
                                   sizeof(response), &size) ||
        size != 16u + count)
    {
        app_mynes_product_command_result(out_result, "Memory is not readable at that range.\n");
        return;
    }
    for (index = 0u; index < count && written + 4u < sizeof(out_result->text); ++index)
    {
        if (index % 16u == 0u)
            written += (lib_size)lib_c_snprintf(out_result->text + written,
                                                sizeof(out_result->text) - written, "%04X:", (unsigned)(address + index));
        written += (lib_size)lib_c_snprintf(out_result->text + written,
                                            sizeof(out_result->text) - written, " %02X", response[16u + index]);
        if (index % 16u == 15u || index + 1u == count)
            written += (lib_size)lib_c_snprintf(out_result->text + written,
                                                sizeof(out_result->text) - written, "\n");
    }
}

static void app_mynes_product_command_poke(app_mynes_product_command_context *context, const char *arguments,
                             emulator_session_command_result *out_result)
{
    lib_u8 request[76] = {0};
    lib_u8 response[16];
    lib_u16 address;
    lib_u16 value;
    const char *cursor = app_mynes_product_command_skip_space(arguments);
    lib_u32 count = 0u;
    lib_size size = 0u;

    if (!app_mynes_product_command_parse_u16(cursor, &cursor, &address))
    {
        app_mynes_product_command_result(out_result, "poke requires an address and bytes.\n");
        return;
    }
    while (!app_mynes_product_command_end(cursor))
    {
        cursor = app_mynes_product_command_skip_space(cursor);
        if (!app_mynes_product_command_parse_u16(cursor, &cursor, &value) || value > 255u || count == 64u)
        {
            app_mynes_product_command_result(out_result, "poke accepts 1..64 byte values.\n");
            return;
        }
        request[12u + count++] = (lib_u8)value;
    }
    if (count == 0u)
    {
        app_mynes_product_command_result(out_result, "poke requires at least one byte.\n");
        return;
    }
    app_mynes_product_command_debug_header(request, APP_MYNES_MACHINE_DEBUG_POKE, 4u + count);
    app_mynes_product_command_write_u16(request + 8u, address);
    app_mynes_product_command_write_u16(request + 10u, (lib_u16)count);
    if (!app_mynes_product_command_debug_execute(context, request, 12u + count, response,
                                   sizeof(response), &size) ||
        size != 12u)
    {
        app_mynes_product_command_result(out_result, "poke accepts RAM addresses only.\n");
        return;
    }
    app_mynes_product_command_result(out_result, "Memory updated.\n");
}

static void app_mynes_product_command_step(app_mynes_product_command_context *context, const char *arguments,
                             emulator_session_command_result *out_result)
{
    lib_u8 request[12] = {0};
    lib_u8 response[64];
    lib_u16 count = 1u;
    const char *cursor = app_mynes_product_command_skip_space(arguments);
    lib_size size = 0u;
    lib_bool trapped;

    if (!app_mynes_product_command_end(cursor) && (!app_mynes_product_command_parse_u16(cursor, &cursor, &count) ||
                                     count == 0u || count > 1000u || !app_mynes_product_command_end(cursor)))
    {
        app_mynes_product_command_result(out_result, "step count must be 1..1000.\n");
        return;
    }
    app_mynes_product_command_debug_header(request, APP_MYNES_MACHINE_DEBUG_STEP, 4u);
    app_mynes_product_command_write_u32(request + 8u, count);
    if (!app_mynes_product_command_guest_trapped(context, &trapped))
    {
        app_mynes_product_command_result(out_result, "Debugger request failed.\n");
        return;
    }
    if (trapped)
    {
        app_mynes_product_command_result(out_result, "Guest trap is latched; reset or replace the cartridge.\n");
        return;
    }
    if (!app_mynes_product_command_debug_execute(context, request, sizeof(request), response,
                                   sizeof(response), &size) ||
        size != 60u)
    {
        app_mynes_product_command_result(out_result, "step failed.\n");
        return;
    }
    lib_c_snprintf(out_result->text, sizeof(out_result->text),
                   "Stepped %u instruction(s), %u cycle(s); PC=%04X.\n",
                   (unsigned)app_mynes_product_command_read_u32(response + 12u),
                   (unsigned)app_mynes_product_command_read_u32(response + 16u),
                   app_mynes_product_command_read_u16(response + 26u));
}

static void app_mynes_product_command_break_set(app_mynes_product_command_context *context, const char *arguments,
                                  lib_bool enabled, emulator_session_command_result *out_result)
{
    lib_u8 request[12] = {0};
    lib_u8 response[16];
    lib_u16 address;
    const char *cursor = app_mynes_product_command_skip_space(arguments);
    lib_size size = 0u;

    if (!app_mynes_product_command_parse_u16(cursor, &cursor, &address) || !app_mynes_product_command_end(cursor))
    {
        app_mynes_product_command_result(out_result, "break requires one address.\n");
        return;
    }
    app_mynes_product_command_debug_header(request, APP_MYNES_MACHINE_DEBUG_BREAK_SET, 4u);
    app_mynes_product_command_write_u16(request + 8u, address);
    app_mynes_product_command_write_u16(request + 10u, enabled ? 1u : 0u);
    if (!app_mynes_product_command_debug_execute(context, request, sizeof(request), response,
                                   sizeof(response), &size) ||
        size != 12u)
    {
        app_mynes_product_command_result(out_result, "breakpoint request failed.\n");
        return;
    }
    lib_c_snprintf(out_result->text, sizeof(out_result->text), "%s breakpoint %04X.\n",
                   enabled ? "Set" : "Removed", address);
}

static void app_mynes_product_command_break_list(app_mynes_product_command_context *context,
                                   emulator_session_command_result *out_result)
{
    lib_u8 request[8] = {0};
    lib_u8 response[64];
    lib_u16 count;
    lib_size size = 0u;
    lib_u32 index;
    lib_size written;

    app_mynes_product_command_debug_header(request, APP_MYNES_MACHINE_DEBUG_BREAK_LIST, 0u);
    if (!app_mynes_product_command_debug_execute(context, request, sizeof(request), response,
                                   sizeof(response), &size) ||
        size < 16u)
    {
        app_mynes_product_command_result(out_result, "breakpoint request failed.\n");
        return;
    }
    count = app_mynes_product_command_read_u16(response + 12u);
    if (size != 16u + (lib_size)count * 2u)
    {
        app_mynes_product_command_result(out_result, "Debugger response was invalid.\n");
        return;
    }
    written = (lib_size)lib_c_snprintf(out_result->text, sizeof(out_result->text),
                                       "Breakpoints:");
    for (index = 0u; index < count; ++index)
        written += (lib_size)lib_c_snprintf(out_result->text + written,
                                            sizeof(out_result->text) - written, " %04X", app_mynes_product_command_read_u16(response + 16u + index * 2u));
    (void)lib_c_snprintf(out_result->text + written,
                         sizeof(out_result->text) - written, "\n");
}

static lib_size app_mynes_product_command_format_instruction(char *text, lib_size capacity,
                                               lib_u16 address, const lib_u8 *bytes)
{
    app_mynes_core_opcode_metadata info;
    lib_u16 word = (lib_u16)bytes[1] | ((lib_u16)bytes[2] << 8u);

    if (!app_mynes_core_opcode_describe(bytes[0], &info))
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X       .byte $%02X\n",
                                        address, bytes[0], bytes[0]);
    if (info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_IMPLIED)
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X       %s\n",
                                        address, bytes[0], (const char *)info.mnemonic);
    if (info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_ACCUMULATOR)
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X       %s A\n",
                                        address, bytes[0], (const char *)info.mnemonic);
    if (info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_IMMEDIATE)
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X %02X    %s #$%02X\n",
                                        address, bytes[0], bytes[1], (const char *)info.mnemonic, bytes[1]);
    if (info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE)
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X %02X    %s $%02X\n",
                                        address, bytes[0], bytes[1], (const char *)info.mnemonic, bytes[1]);
    if (info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE_X ||
        info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE_Y)
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X %02X    %s $%02X,%c\n",
                                        address, bytes[0], bytes[1], (const char *)info.mnemonic, bytes[1],
                                        info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_ZERO_PAGE_X ? 'X' : 'Y');
    if (info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_INDIRECT_X)
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X %02X    %s ($%02X,X)\n",
                                        address, bytes[0], bytes[1], (const char *)info.mnemonic, bytes[1]);
    if (info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_INDIRECT_Y)
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X %02X    %s ($%02X),Y\n",
                                        address, bytes[0], bytes[1], (const char *)info.mnemonic, bytes[1]);
    if (info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_RELATIVE)
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X %02X    %s $%04X\n",
                                        address, bytes[0], bytes[1], (const char *)info.mnemonic,
                                        (lib_u16)(address + 2u + (bytes[1] < 0x80u ? bytes[1] : (lib_u16)(0xff00u | bytes[1]))));
    if (info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_INDIRECT)
        return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X %02X %02X %s ($%04X)\n",
                                        address, bytes[0], bytes[1], bytes[2], (const char *)info.mnemonic, word);
    return (lib_size)lib_c_snprintf(text, capacity, "%04X: %02X %02X %02X %s $%04X%s\n",
                                    address, bytes[0], bytes[1], bytes[2], (const char *)info.mnemonic, word,
                                    info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_ABSOLUTE_X ? ",X" : info.mode == APP_MYNES_CORE_OPCODE_ADDRESS_ABSOLUTE_Y ? ",Y"
                                                                                                                                     : "");
}

static void app_mynes_product_command_disasm(app_mynes_product_command_context *context, const char *arguments,
                               emulator_session_command_result *out_result)
{
    lib_u8 request[12] = {0};
    lib_u8 response[112];
    lib_u16 address;
    lib_u16 count = 8u;
    const char *cursor = app_mynes_product_command_skip_space(arguments);
    lib_size size = 0u;
    lib_size written = 0u;
    lib_u32 index;
    lib_u32 byte_offset = 0u;

    if (!app_mynes_product_command_parse_u16(cursor, &cursor, &address))
    {
        app_mynes_product_command_result(out_result, "disasm requires an address.\n");
        return;
    }
    cursor = app_mynes_product_command_skip_space(cursor);
    if (!app_mynes_product_command_end(cursor) && (!app_mynes_product_command_parse_u16(cursor, &cursor, &count) ||
                                     count == 0u || count > 32u || !app_mynes_product_command_end(cursor)))
    {
        app_mynes_product_command_result(out_result, "disasm count must be 1..32.\n");
        return;
    }
    if ((lib_u32)address + (lib_u32)count * 3u > 65536u)
    {
        app_mynes_product_command_result(out_result, "disasm range wraps the address space.\n");
        return;
    }
    app_mynes_product_command_debug_header(request, APP_MYNES_MACHINE_DEBUG_PEEK, 4u);
    app_mynes_product_command_write_u16(request + 8u, address);
    app_mynes_product_command_write_u16(request + 10u, (lib_u16)(count * 3u));
    if (!app_mynes_product_command_debug_execute(context, request, sizeof(request), response,
                                   sizeof(response), &size) ||
        size != 16u + (lib_size)count * 3u)
    {
        app_mynes_product_command_result(out_result, "Disassembly range is not readable.\n");
        return;
    }
    for (index = 0u; index < count && written < sizeof(out_result->text); ++index)
    {
        app_mynes_core_opcode_metadata info;
        lib_bool known = app_mynes_core_opcode_describe(response[16u + byte_offset], &info);

        written += app_mynes_product_command_format_instruction(out_result->text + written,
                                                  sizeof(out_result->text) - written, (lib_u16)(address + byte_offset),
                                                  response + 16u + byte_offset);
        byte_offset += known ? info.bytes : 1u;
    }
}

static void app_mynes_product_command_debug_submit(app_mynes_product_command_context *context,
                                     emulator_session_machine_state state, const char *arguments,
                                     emulator_session_command_result *out_result)
{
    const char *path = LIB_NULL;

    if (app_mynes_product_command_end(arguments) || lib_base_text_ascii_equal(arguments, "help"))
    {
        app_mynes_product_command_result(out_result, (const char *)app_mynes_product_command_debug_help);
    }
    else if (!app_mynes_product_command_debug_ready(context, state))
    {
        app_mynes_product_command_result(out_result, "Pause with a cartridge before debugging.\n");
    }
    else if (lib_base_text_ascii_equal(arguments, "r") || lib_base_text_ascii_equal(arguments, "regs"))
    {
        app_mynes_product_command_regs(context, out_result);
    }
    else if (lib_base_text_ascii_equal(arguments, "d") ||
             (path = app_mynes_product_command_after(arguments, "d ")) != LIB_NULL ||
             (path = app_mynes_product_command_after(arguments, "mem ")) != LIB_NULL)
    {
        app_mynes_product_command_mem(context, path == LIB_NULL ? "" : path, out_result);
    }
    else if ((path = app_mynes_product_command_after(arguments, "e ")) != LIB_NULL ||
             (path = app_mynes_product_command_after(arguments, "poke ")) != LIB_NULL)
    {
        app_mynes_product_command_poke(context, path, out_result);
    }
    else if ((path = app_mynes_product_command_after(arguments, "u ")) != LIB_NULL ||
             (path = app_mynes_product_command_after(arguments, "disasm ")) != LIB_NULL)
    {
        app_mynes_product_command_disasm(context, path, out_result);
    }
    else if (lib_base_text_ascii_equal(arguments, "t") ||
             (path = app_mynes_product_command_after(arguments, "t ")) != LIB_NULL ||
             lib_base_text_ascii_equal(arguments, "step") ||
             (path = app_mynes_product_command_after(arguments, "step ")) != LIB_NULL)
    {
        app_mynes_product_command_step(context, path == LIB_NULL ? "" : path, out_result);
    }
    else if ((path = app_mynes_product_command_after(arguments, "b ")) != LIB_NULL ||
             (path = app_mynes_product_command_after(arguments, "break ")) != LIB_NULL)
    {
        app_mynes_product_command_break_set(context, path, LIB_TRUE, out_result);
    }
    else if ((path = app_mynes_product_command_after(arguments, "bc ")) != LIB_NULL ||
             (path = app_mynes_product_command_after(arguments, "delete ")) != LIB_NULL)
    {
        app_mynes_product_command_break_set(context, path, LIB_FALSE, out_result);
    }
    else if (lib_base_text_ascii_equal(arguments, "bl") || lib_base_text_ascii_equal(arguments, "breaks"))
    {
        app_mynes_product_command_break_list(context, out_result);
    }
    else if (lib_base_text_ascii_equal(arguments, "z") || lib_base_text_ascii_equal(arguments, "reset"))
    {
        lib_u8 request[8] = {0};
        lib_u8 response[64];
        lib_size response_size = 0u;

        app_mynes_product_command_debug_header(request, APP_MYNES_MACHINE_DEBUG_WARM_RESET, 0u);
        if (!app_mynes_product_command_debug_execute(context, request, sizeof(request), response,
                                       sizeof(response), &response_size) ||
            response_size != 52u)
            app_mynes_product_command_result(out_result, "Soft reset failed.\n");
        else
            app_mynes_product_command_result(out_result, "Soft reset complete; machine paused.\n");
    }
    else
    {
        app_mynes_product_command_result(out_result, "Unknown debug command; enter debug help.\n");
    }
}

void app_mynes_product_command_initialize(app_mynes_product_command_context *context, emulator_machine *machine,
                            lib_bool cartridge_present)
{
    *context = (app_mynes_product_command_context){
        .machine = machine,
        .cartridge_present = cartridge_present};
    context->monitor = (emulator_product_monitor_provider){
        .context = context,
        .extension_commands = {app_mynes_product_command_help_extension_rows,
            sizeof(app_mynes_product_command_help_extension_rows) /
                sizeof(app_mynes_product_command_help_extension_rows[0])},
        .hotkeys = {app_mynes_product_command_help_hotkey_rows,
            sizeof(app_mynes_product_command_help_hotkey_rows) / sizeof(app_mynes_product_command_help_hotkey_rows[0])},
        .lifecycle_preflight = app_mynes_product_command_lifecycle_preflight,
        .submit_fixed = app_mynes_product_command_submit_fixed,
        .submit_extension = app_mynes_product_command_submit_extension};
}

void app_mynes_product_command_open(void *opaque, emulator_session_command_result *out_result)
{
    app_mynes_product_command_context *context = opaque;
    if (context == LIB_NULL || out_result == LIB_NULL) return;
    emulator_product_monitor_provider_open(&context->monitor, out_result);
}

void app_mynes_product_command_reject_line(void *opaque, emulator_session_command_result *out_result)
{
    app_mynes_product_command_context *context = opaque;
    if (context == LIB_NULL || out_result == LIB_NULL) return;
    emulator_product_monitor_provider_reject_line(&context->monitor, out_result);
}

static lib_bool app_mynes_product_command_speed(app_mynes_product_command_context *context,
    emulator_session_machine_state state, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result)
{
    if (context->speed_context == LIB_NULL) return LIB_FALSE;
    if (arguments->count != 0u) {
        lib_bool turbo;
        if (arguments->count != 1u) return LIB_FALSE;
        turbo = lib_base_text_ascii_equal(arguments->values[0], "turbo");
        if (!turbo && !lib_base_text_ascii_equal(arguments->values[0], "standard")) return LIB_FALSE;
        if (state != EMULATOR_SESSION_MACHINE_STOPPED && state != EMULATOR_SESSION_MACHINE_PAUSED) {
            app_mynes_product_command_result(out_result, "Cannot change speed while session is running.\n");
            return LIB_TRUE;
        }
        context->set_turbo(context->speed_context, turbo);
    }
    app_mynes_product_command_result(out_result, context->get_turbo(context->speed_context) ?
        "Speed: turbo\n" : "Speed: standard\n");
    return LIB_TRUE;
}

static lib_bool app_mynes_product_command_submit_extension(void *opaque,
    emulator_session_machine_state state, const char *name,
    const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result)
{
    app_mynes_product_command_context *context = opaque;
    char media_path[APP_MYNES_PRODUCT_COMMAND_PATH_CAPACITY];

    app_mynes_product_command_result(out_result, LIB_NULL);
    if (context == LIB_NULL || name == LIB_NULL || arguments == LIB_NULL) return LIB_FALSE;
    if (lib_base_text_ascii_equal(name, "speed"))
        return app_mynes_product_command_speed(context, state, arguments, out_result);
    if (!lib_base_text_ascii_equal(name, "rom")) return LIB_FALSE;
    if (arguments->count != 0u && lib_base_text_ascii_equal(arguments->values[0], "insert"))
    {
        if (arguments->count != 2u || !app_mynes_product_command_copy_path(arguments->values[1], media_path,
                                    sizeof(media_path)))
        {
            app_mynes_product_command_result(out_result, "rom insert requires one ASCII file path.\n");
        }
        else if (state != EMULATOR_SESSION_MACHINE_STOPPED && state != EMULATOR_SESSION_MACHINE_PAUSED)
        {
            app_mynes_product_command_result(out_result, "Stop or pause before replacing the cartridge.\n");
        }
        else if (!app_mynes_product_command_set_media(context, media_path))
        {
            app_mynes_product_command_result(out_result, "Cartridge insertion failed.\n");
        }
        else
        {
            context->cartridge_present = LIB_TRUE;
            (void)emulator_product_monitor_request_lifecycle(&context->monitor,
                EMULATOR_PRODUCT_MONITOR_COMMAND_RESET, state, out_result);
        }
        return LIB_TRUE;
    }
    else if (arguments->count == 1u && lib_base_text_ascii_equal(arguments->values[0], "eject"))
    {
        if (state != EMULATOR_SESSION_MACHINE_STOPPED && state != EMULATOR_SESSION_MACHINE_PAUSED)
        {
            app_mynes_product_command_result(out_result, "Stop or pause before ejecting the cartridge.\n");
        }
        else if (!app_mynes_product_command_set_media(context, LIB_NULL))
        {
            app_mynes_product_command_result(out_result, "Cartridge ejection failed.\n");
        }
        else
        {
            context->cartridge_present = LIB_FALSE;
            if (state == EMULATOR_SESSION_MACHINE_PAUSED)
            {
                (void)emulator_product_monitor_request_lifecycle(&context->monitor,
                    EMULATOR_PRODUCT_MONITOR_COMMAND_STOP, state, out_result);
            }
            else
            {
                app_mynes_product_command_result(out_result, "Cartridge ejected.\n");
            }
        }
        return LIB_TRUE;
    }
    else if (arguments->count != 0u && lib_base_text_ascii_equal(arguments->values[0], "eject"))
    {
        app_mynes_product_command_result(out_result, "rom eject accepts no arguments.\n");
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

static lib_bool app_mynes_product_command_submit_fixed(void *opaque,
    emulator_product_monitor_command fixed_command,
    emulator_session_machine_state state, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out_result)
{
    app_mynes_product_command_context *context = opaque;
    char media_path[APP_MYNES_PRODUCT_COMMAND_PATH_CAPACITY];

    if (context == LIB_NULL || out_result == LIB_NULL) return LIB_FALSE;
    app_mynes_product_command_result(out_result, LIB_NULL);
    if (fixed_command == EMULATOR_PRODUCT_MONITOR_COMMAND_DEBUG) {
        if (!app_mynes_product_command_debug_ready(context, state))
            app_mynes_product_command_result(out_result, "Pause with a cartridge before debugging.\n");
        else {
            context->debug_active = LIB_TRUE;
            app_mynes_product_command_debug_submit(context, state, "help", out_result);
            app_mynes_product_command_set_debug_prompt(out_result);
        }
        return LIB_TRUE;
    }
    if (fixed_command == EMULATOR_PRODUCT_MONITOR_COMMAND_SAVE) {
        if (arguments->count != 1u ||
            !app_mynes_product_command_copy_path(arguments->values[0], media_path, sizeof(media_path)))
            app_mynes_product_command_result(out_result, "Usage: save <file>\n");
        else if (state != EMULATOR_SESSION_MACHINE_RUNNING && state != EMULATOR_SESSION_MACHINE_PAUSED)
            app_mynes_product_command_result(out_result, "Machine is stopped; use start before save.\n");
        else app_mynes_product_command_save_snapshot(context, media_path, out_result);
        return LIB_TRUE;
    }
    if (fixed_command == EMULATOR_PRODUCT_MONITOR_COMMAND_LOAD) {
        if (arguments->count != 1u ||
            !app_mynes_product_command_copy_path(arguments->values[0], media_path, sizeof(media_path)))
            app_mynes_product_command_result(out_result, "Usage: load <file>\n");
        else if (state != EMULATOR_SESSION_MACHINE_STOPPED)
            app_mynes_product_command_result(out_result,
                state == EMULATOR_SESSION_MACHINE_RUNNING ?
                    "Machine is running; stop it before load.\n" :
                    "Machine is paused; stop it before load.\n");
        else app_mynes_product_command_load_snapshot(context, media_path, out_result);
        return LIB_TRUE;
    }
    (void)state;
    return LIB_FALSE;
}

static lib_status app_mynes_product_command_lifecycle_preflight(void *opaque,
    emulator_product_monitor_command command,
    emulator_session_command_result *out_result)
{
    app_mynes_product_command_context *context = opaque;
    lib_bool trapped;

    if (context == LIB_NULL || out_result == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    if ((command == EMULATOR_PRODUCT_MONITOR_COMMAND_START ||
         command == EMULATOR_PRODUCT_MONITOR_COMMAND_RESET ||
         command == EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME) &&
        !context->cartridge_present) {
        app_mynes_product_command_result(out_result, command == EMULATOR_PRODUCT_MONITOR_COMMAND_START ?
            "Insert a cartridge before starting.\n" :
            command == EMULATOR_PRODUCT_MONITOR_COMMAND_RESET ?
                "Insert a cartridge before reset.\n" :
                "Insert a cartridge before resuming.\n");
        return LIB_STATUS_INVALID_STATE;
    }
    if (command != EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME)
        return LIB_STATUS_OK;
    if (!app_mynes_product_command_guest_trapped(context, &trapped)) {
        app_mynes_product_command_result(out_result, "Debugger request failed.\n");
        return LIB_STATUS_IO_ERROR;
    }
    if (trapped) {
        app_mynes_product_command_result(out_result,
            "Guest trap is latched; reset or replace the cartridge.\n");
        return LIB_STATUS_INVALID_STATE;
    }
    return LIB_STATUS_OK;
}

void app_mynes_product_command_submit_line(void *opaque, emulator_session_machine_state state,
                             const char *line, emulator_session_command_result *out_result)
{
    app_mynes_product_command_context *context = opaque;
    const char *debug_line;
    if (context == LIB_NULL || out_result == LIB_NULL) return;
    if (context->debug_active) {
        debug_line = app_mynes_product_command_skip_space(line);
        if (debug_line[0] == 'q' && app_mynes_product_command_end(debug_line + 1u)) {
            context->debug_active = LIB_FALSE;
            app_mynes_product_command_result(out_result, LIB_NULL);
            return;
        }
        app_mynes_product_command_debug_submit(context, state, debug_line, out_result);
        app_mynes_product_command_set_debug_prompt(out_result);
        return;
    }
    emulator_product_monitor_provider_submit_line(&context->monitor, state, line, out_result);
}

emulator_session_request app_mynes_product_command_handle_window_close(void *context)
{
    (void)context;
    return EMULATOR_SESSION_REQUEST_PAUSE;
}

lib_bool app_mynes_product_command_handle_hotkey(void *opaque, emulator_session_machine_state state,
                                   const lib_u8 *identifier, emulator_session_command_result *out_result)
{
    app_mynes_product_command_context *context = opaque;

    if (context == LIB_NULL || identifier == LIB_NULL || out_result == LIB_NULL)
        return LIB_FALSE;
    app_mynes_product_command_result(out_result, LIB_NULL);
    if (lib_text_compare((const char *)identifier, "pause-toggle") == 0) {
        emulator_session_request request;

        if (!emulator_session_request_pause_toggle(state, &request))
            request = EMULATOR_SESSION_REQUEST_PAUSE;
        return emulator_product_monitor_request_lifecycle(&context->monitor,
            request == EMULATOR_SESSION_REQUEST_RESUME ?
                EMULATOR_PRODUCT_MONITOR_COMMAND_RESUME :
                EMULATOR_PRODUCT_MONITOR_COMMAND_PAUSE, state, out_result);
    }
    return LIB_FALSE;
}

void app_mynes_product_command_note_runtime(void *opaque, emulator_session_machine_state prior,
                              emulator_session_machine_state completed, emulator_session_command_result *out_result)
{
    app_mynes_product_command_context *context = opaque;

    emulator_product_monitor_provider_note_runtime(&context->monitor, prior, completed,
        out_result);
    if (context != LIB_NULL && completed != EMULATOR_SESSION_MACHINE_PAUSED &&
        completed != EMULATOR_SESSION_MACHINE_RESET_COMPLETED)
        context->debug_active = LIB_FALSE;
    if (completed == EMULATOR_SESSION_MACHINE_PAUSED)
    {
        if (context != LIB_NULL &&
            context->pending_snapshot != APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_NONE)
        {
            app_mynes_product_command_snapshot_result pending = context->pending_snapshot;
            context->pending_snapshot = APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_NONE;
            app_mynes_product_command_result(out_result, pending == APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_SAVED ? "Machine saved and paused.\n" : pending == APP_MYNES_PRODUCT_COMMAND_SNAPSHOT_LOADED ? "Machine loaded and paused.\n"
                                                                                                                                                        : "Cannot save machine state.\n");
        }
    }
}
