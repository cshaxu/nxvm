#include "core/bytes_interface.h"
#include "lib/types/memory_interface.h"
#include "machine/driver.h"
#include "machine/debug_interface.h"
#include "core/machine_interface.h"

#define DLL_NES_MACHINE_DEBUG_OBSERVATION_BYTES 40u

static lib_u32 dll_nes_machine_debug_domain_result(const dll_nes_core_run_result *result)
{
    if (!result->trap_valid) return result->reason == DLL_NES_CORE_MACHINE_STOP_BREAKPOINT ?
        2u : result->reason == DLL_NES_CORE_MACHINE_STOP_BUDGET ? 1u : 0u;
    switch (result->reason) {
    case DLL_NES_CORE_MACHINE_STOP_UNSUPPORTED_OPCODE: return 3u;
    case DLL_NES_CORE_MACHINE_STOP_UNSUPPORTED_DEVICE: return 4u;
    case DLL_NES_CORE_MACHINE_STOP_BUS_FAILURE: return 5u;
    default: return 0u;
    }
}

static void dll_nes_machine_debug_write_observation(lib_u8 *output,
    const dll_nes_core_observation *observation)
{
    lib_memory_set(output, 0, DLL_NES_MACHINE_DEBUG_OBSERVATION_BYTES);
    output[0] = observation->a;
    output[1] = observation->x;
    output[2] = observation->y;
    output[3] = observation->s;
    output[4] = observation->p;
    output[5] = observation->cartridge_present;
    dll_nes_core_bytes_write_u16(output + 6u, observation->pc);
    dll_nes_core_bytes_write_u64(output + 8u, observation->cycles);
    dll_nes_core_bytes_write_u64(output + 16u, observation->instructions);
    dll_nes_core_bytes_write_u32(output + 24u, (lib_u32)observation->trap_reason);
    dll_nes_core_bytes_write_u16(output + 28u, observation->trap_pc);
    dll_nes_core_bytes_write_u16(output + 30u, observation->trap_address);
    output[32] = observation->trap_opcode;
    output[34] = observation->trap_valid;
}

static void dll_nes_machine_debug_begin_response(lib_u8 *output, lib_u16 operation,
    lib_u32 data_size, lib_u32 domain)
{
    dll_nes_core_bytes_write_u16(output, DLL_NES_MACHINE_DEBUG_VERSION);
    dll_nes_core_bytes_write_u16(output + 2u, operation);
    dll_nes_core_bytes_write_u32(output + 4u, DLL_NES_MACHINE_DEBUG_DOMAIN_BYTES + data_size);
    dll_nes_core_bytes_write_u32(output + DLL_NES_MACHINE_DEBUG_HEADER_BYTES, domain);
}

lib_status dll_nes_machine_driver_execute_debug(void *context, const void *request,
    lib_size request_size, void *response, lib_size response_capacity,
    lib_size *response_size)
{
    const lib_u8 *input = request;
    lib_u8 *output = response;
    dll_nes_machine_driver *driver = context;
    dll_nes_core_observation observation;
    dll_nes_core_run_result run_result;
    lib_u16 operation;
    lib_u32 payload_size;
    lib_size data_size;
    lib_size total_size;
    lib_status status;

    if (response_size == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *response_size = 0u;
    if (driver == LIB_NULL || driver->machine == LIB_NULL || input == LIB_NULL ||
        output == LIB_NULL || request_size < DLL_NES_MACHINE_DEBUG_HEADER_BYTES)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (dll_nes_core_bytes_read_u16(input) != DLL_NES_MACHINE_DEBUG_VERSION) return LIB_STATUS_UNSUPPORTED;
    operation = dll_nes_core_bytes_read_u16(input + 2u);
    payload_size = dll_nes_core_bytes_read_u32(input + 4u);
    if (payload_size != request_size - DLL_NES_MACHINE_DEBUG_HEADER_BYTES)
        return LIB_STATUS_INVALID_ARGUMENT;

    switch (operation) {
    case DLL_NES_MACHINE_DEBUG_OBSERVE:
    case DLL_NES_MACHINE_DEBUG_WARM_RESET:
        if (payload_size != 0u) return LIB_STATUS_INVALID_ARGUMENT;
        data_size = DLL_NES_MACHINE_DEBUG_OBSERVATION_BYTES;
        break;
    case DLL_NES_MACHINE_DEBUG_PEEK:
        if (payload_size != 4u || dll_nes_core_bytes_read_u16(input + 10u) == 0u ||
            dll_nes_core_bytes_read_u16(input + 10u) > 256u) return LIB_STATUS_INVALID_ARGUMENT;
        data_size = 4u + dll_nes_core_bytes_read_u16(input + 10u);
        break;
    case DLL_NES_MACHINE_DEBUG_POKE:
        if (payload_size < 4u || dll_nes_core_bytes_read_u16(input + 10u) == 0u ||
            dll_nes_core_bytes_read_u16(input + 10u) > 64u ||
            payload_size != 4u + dll_nes_core_bytes_read_u16(input + 10u))
            return LIB_STATUS_INVALID_ARGUMENT;
        data_size = 0u;
        break;
    case DLL_NES_MACHINE_DEBUG_STEP:
        if (payload_size != 4u || dll_nes_core_bytes_read_u32(input + 8u) == 0u ||
            dll_nes_core_bytes_read_u32(input + 8u) > 1000u) return LIB_STATUS_INVALID_ARGUMENT;
        data_size = 8u + DLL_NES_MACHINE_DEBUG_OBSERVATION_BYTES;
        break;
    case DLL_NES_MACHINE_DEBUG_BREAK_SET:
        if (payload_size != 4u || dll_nes_core_bytes_read_u16(input + 10u) > 1u)
            return LIB_STATUS_INVALID_ARGUMENT;
        data_size = 0u;
        break;
    case DLL_NES_MACHINE_DEBUG_BREAK_LIST:
        if (payload_size != 0u) return LIB_STATUS_INVALID_ARGUMENT;
        data_size = 36u;
        break;
    case DLL_NES_MACHINE_DEBUG_OUTPUT_SET:
        if (payload_size != 8u) return LIB_STATUS_INVALID_ARGUMENT;
        if (input[8u] > 1u || input[9u] != 0u || input[10u] != 0u || input[11u] != 0u ||
            input[12u] != 0u || input[13u] != 0u || input[14u] != 0u || input[15u] != 0u)
            return LIB_STATUS_INVALID_ARGUMENT;
        data_size = 0u;
        break;
    case DLL_NES_MACHINE_DEBUG_BIND_SET:
        if (payload_size != 12u) return LIB_STATUS_INVALID_ARGUMENT;
        return LIB_STATUS_UNSUPPORTED;
    default:
        return LIB_STATUS_UNSUPPORTED;
    }
    total_size = DLL_NES_MACHINE_DEBUG_HEADER_BYTES + DLL_NES_MACHINE_DEBUG_DOMAIN_BYTES + data_size;
    if (response_capacity < total_size) return LIB_STATUS_INVALID_ARGUMENT;

    if (operation == DLL_NES_MACHINE_DEBUG_OBSERVE) {
        status = dll_nes_core_machine_observe(driver->machine, &observation);
        if (status != LIB_STATUS_OK) return status;
        dll_nes_machine_debug_begin_response(output, operation, (lib_u32)data_size, 0u);
        dll_nes_machine_debug_write_observation(output + 12u, &observation);
    } else if (operation == DLL_NES_MACHINE_DEBUG_OUTPUT_SET) {
        driver->text_output = input[8u] != 0u;
        driver->published_frame_revision = 0u;
        dll_nes_machine_debug_begin_response(output, operation, 0u, 0u);
    } else if (operation == DLL_NES_MACHINE_DEBUG_PEEK) {
        lib_u16 address = dll_nes_core_bytes_read_u16(input + 8u);
        lib_u16 count = dll_nes_core_bytes_read_u16(input + 10u);
        lib_u8 bytes[256];
        status = dll_nes_core_machine_peek(driver->machine, address, count, bytes);
        if (status != LIB_STATUS_OK) return status;
        dll_nes_machine_debug_begin_response(output, operation, (lib_u32)data_size, 0u);
        dll_nes_core_bytes_write_u16(output + 12u, count);
        dll_nes_core_bytes_write_u16(output + 14u, 0u);
        lib_memory_copy(output + 16u, bytes, count);
    } else if (operation == DLL_NES_MACHINE_DEBUG_POKE) {
        status = dll_nes_core_machine_poke(driver->machine, dll_nes_core_bytes_read_u16(input + 8u),
            input + 12u, dll_nes_core_bytes_read_u16(input + 10u));
        if (status != LIB_STATUS_OK) return status;
        dll_nes_machine_debug_begin_response(output, operation, 0u, 0u);
    } else if (operation == DLL_NES_MACHINE_DEBUG_STEP) {
        status = dll_nes_core_machine_debug_step(driver->machine, dll_nes_core_bytes_read_u32(input + 8u),
            8000u, &run_result);
        if (status != LIB_STATUS_OK) return status;
        status = dll_nes_core_machine_observe(driver->machine, &observation);
        if (status != LIB_STATUS_OK) return status;
        dll_nes_machine_debug_begin_response(output, operation, (lib_u32)data_size,
            dll_nes_machine_debug_domain_result(&run_result));
        dll_nes_core_bytes_write_u32(output + 12u, run_result.instructions);
        dll_nes_core_bytes_write_u32(output + 16u, run_result.cycles);
        dll_nes_machine_debug_write_observation(output + 20u, &observation);
    } else if (operation == DLL_NES_MACHINE_DEBUG_BREAK_SET) {
        status = dll_nes_core_machine_breakpoint_set(driver->machine,
            dll_nes_core_bytes_read_u16(input + 8u), dll_nes_core_bytes_read_u16(input + 10u) != 0u);
        if (status != LIB_STATUS_OK) return status;
        dll_nes_machine_debug_begin_response(output, operation, 0u, 0u);
    } else if (operation == DLL_NES_MACHINE_DEBUG_BREAK_LIST) {
        lib_u16 addresses[16];
        lib_u32 count;
        lib_u32 index;
        status = dll_nes_core_machine_breakpoint_list(driver->machine, addresses, 16u, &count);
        if (status != LIB_STATUS_OK) return status;
        total_size = DLL_NES_MACHINE_DEBUG_HEADER_BYTES + DLL_NES_MACHINE_DEBUG_DOMAIN_BYTES + 4u + count * 2u;
        dll_nes_machine_debug_begin_response(output, operation, 4u + count * 2u, 0u);
        dll_nes_core_bytes_write_u16(output + 12u, (lib_u16)count);
        dll_nes_core_bytes_write_u16(output + 14u, 0u);
        for (index = 0u; index < count; ++index)
            dll_nes_core_bytes_write_u16(output + 16u + index * 2u, addresses[index]);
    } else {
        status = dll_nes_core_machine_reset(driver->machine, DLL_NES_CORE_RESET_WARM);
        if (status != LIB_STATUS_OK) return status;
        status = dll_nes_core_machine_observe(driver->machine, &observation);
        if (status != LIB_STATUS_OK) return status;
        dll_nes_machine_debug_begin_response(output, operation, (lib_u32)data_size, 0u);
        dll_nes_machine_debug_write_observation(output + 12u, &observation);
    }
    *response_size = total_size;
    return LIB_STATUS_OK;
}
