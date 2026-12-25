#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "x86-core-base/machine/memory_interface.h"

typedef enum x86_core_whp_test_integration_scenario {
    X86_CORE_WHP_TEST_INTEGRATION_REAL_RETURN, X86_CORE_WHP_TEST_INTEGRATION_PROTECTED_RETURN, X86_CORE_WHP_TEST_INTEGRATION_RESTORE_ERROR, X86_CORE_WHP_TEST_INTEGRATION_UNKNOWN_OPCODE, X86_CORE_WHP_TEST_INTEGRATION_SAVE_ERROR, X86_CORE_WHP_TEST_INTEGRATION_MISALIGNED_BANK
} x86_core_whp_test_integration_scenario;

typedef struct x86_core_whp_test_integration_receiver {
    lib_u8 *bank;
    void *allocation;
    lib_u32 reads, writes, transitions;
    x86_core_whp_test_integration_scenario mode;
    x86_core_base_machine_context *machine;
    lib_bool active, switched;
} x86_core_whp_test_integration_receiver;

static void x86_core_whp_test_integration_release(void *owner)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(!test->active);
    lib_release(test->allocation);
    test->allocation = LIB_NULL;
}

static void x86_core_whp_test_integration_management(void *owner, lib_bool active)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(test->active != active);
    test->active = active;
    ++test->transitions;
}

static lib_status x86_core_whp_test_integration_window(void *owner, lib_u32 base, lib_u8 **data, lib_size *bytes)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(test->active && base == 0x60000u);
    *data = test->bank + (test->mode == X86_CORE_WHP_TEST_INTEGRATION_MISALIGNED_BANK ? 1u : 0u);
    *bytes = 0x10000u;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_select_bank(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    x86_core_whp_test_integration_receiver *test = owner;
    (void)value;
    lib_test_assert(test->active && !test->switched && port == 0x80u && bytes == 1u);
    lib_memory_copy(test->bank + 0x10000u, test->bank, 0x128u);
    test->bank += 0x10000u;
    test->switched = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_dma_read(x86_core_whp_test_integration_receiver *test)
{
    lib_u16 value = 0u;
    return x86_core_base_machine_dma_memory_cycle(test->machine, 0x500u, 1u, 2u,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &value, LIB_NULL, LIB_NULL, LIB_NULL);
}

static lib_status x86_core_whp_test_integration_save(void *owner, lib_u32 address, const void *source, lib_u8 bytes)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(test->active && bytes == 2u && address >= 0x60000u && address < 0x60128u);
    lib_test_assert(x86_core_whp_test_integration_dma_read(test) == LIB_STATUS_INVALID_ARGUMENT);
    ++test->writes;
    if (test->mode == X86_CORE_WHP_TEST_INTEGRATION_SAVE_ERROR && address == 0x60100u) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(test->bank + (address - 0x60000u), source, bytes);
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_restore(void *owner, lib_u32 address, void *destination, lib_u8 bytes,
    lib_bool observe)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(test->active && !observe && bytes == 2u &&
        address >= 0x60000u && address < 0x60128u);
    lib_test_assert(x86_core_whp_test_integration_dma_read(test) == LIB_STATUS_INVALID_ARGUMENT);
    ++test->reads;
    if (test->mode == X86_CORE_WHP_TEST_INTEGRATION_RESTORE_ERROR) return LIB_STATUS_IO_ERROR;
    lib_memory_copy(destination, test->bank + (address - 0x60000u), bytes);
    return LIB_STATUS_OK;
}

static void x86_core_whp_test_integration_install_protected_entry(x86_core_base_machine_context *machine)
{
    /* 16-bit protected code at base 60000h and data at zero. The resumed
     * guest publishes both the edited AX and CR0 to ordinary RAM. */
    const lib_u8 descriptors[] = {
        23, 0, 8, 6, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
        0xff, 0xff, 0, 0, 6, 0x9b, 0, 0,
        0xff, 0xff, 0, 0, 0, 0x93, 0, 0
    };
    const lib_u8 entry[] = {
        0xfa, 0x0f, 1, 0x16, 0, 6, 0x0f, 0x20, 0xc0, 0x0c, 1,
        0x0f, 0x22, 0xc0, 0xea, 0x40, 2, 8, 0
    };
    const lib_u8 body[] = {
        0xb8, 0x10, 0, 0x8e, 0xd8, 0x8e, 0xd0, 0xb8, 0x34, 0x12,
        0xf4, 0xa3, 0, 5, 0x0f, 0x20, 0xc0, 0xa3, 2, 5, 0xf4
    };
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x600u, descriptors,
        sizeof(descriptors)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x60200u, entry,
        sizeof(entry)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x60240u, body,
        sizeof(body)) == LIB_STATUS_OK);
}

static void x86_core_whp_test_integration_check_pulse(x86_core_whp_test_integration_scenario mode)
{
    x86_core_whp_test_integration_receiver test = {.mode = mode};
    test.bank = x86_core_base_machine_memory_allocate_pages(0x20000u, &test.allocation);
    lib_test_assert(test.bank != LIB_NULL);
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 0x200000u,
        .address_decode = {0u, LIB_UINT32_MAX, 0u},
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 20000000u},
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .service_reset = X86_CORE_BASE_MACHINE_SERVICE_RESET_24,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
            X86_CORE_BASE_MACHINE_CAP_SXLV_EXTERNAL_SMI
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &machine) == LIB_STATUS_OK);
    test.machine = machine;
    const x86_core_base_machine_attachment attachment = {
        .context = &test, .finalize_devices = x86_core_whp_test_integration_release,
        .system_management_active = x86_core_whp_test_integration_management, .smm_window = x86_core_whp_test_integration_window,
        .read_smm_memory = x86_core_whp_test_integration_restore, .write_smm_memory = x86_core_whp_test_integration_save
    };
    lib_test_assert(x86_core_base_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    const x86_core_base_machine_port_provider provider = {.write = x86_core_whp_test_integration_select_bank};
    lib_test_assert(x86_core_base_machine_install_port_provider(machine, 0x80u, 0x80u,
        &provider, &test) == LIB_STATUS_OK);
    lib_u8 image[4096] = {0};
    const lib_u8 jump[] = {0xea, 0, 2, 0, 0x60};
    const lib_u8 code[] = {0xfa, 0xb8, 0x34, 0x12, 0xf4, 0xa3, 0, 5, 0xf4};
    /* Enter at the same address in the private bank. Edit saved AX and
     * clear the saved halt before RES3 resumes the ordinary store. */
    const lib_u8 handler[] = {
        0xbb, 0, 0x60, 0x8e, 0xdb, 0x8e, 0xc3, 0x31, 0xff,
        0xc7, 6, 0x28, 0, 0xa5, 0x5a, 0xc7, 6, 0x18, 1, 0, 0, 0x0f, 7
    };
    lib_memory_copy(image + 0xff0u, jump, sizeof(jump));
    /* OUT switches banks without changing the ordinary RAM map. A stale
     * next fetch sees UD2 instead of the handler in the second bank. */
    const lib_u8 select[] = {0xe6, 0x80, 0x0f, 0x0b};
    lib_memory_copy(test.bank + 0x200u, select, sizeof(select));
    lib_memory_copy(test.bank + 0x10202u, handler, sizeof(handler));
    if (mode == X86_CORE_WHP_TEST_INTEGRATION_UNKNOWN_OPCODE) test.bank[0x10202u + sizeof(handler) - 1u] = 0x0bu;
    test.bank[0xccu] = 0xabu;
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xf0000u, image, sizeof(image)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(
        machine, 0xf0000u, 0xfff000u, 4096u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x60200u, code,
        sizeof(code)) == LIB_STATUS_OK);
    if (mode == X86_CORE_WHP_TEST_INTEGRATION_PROTECTED_RETURN) x86_core_whp_test_integration_install_protected_entry(machine);
    x86_core_base_machine_run_result result;
    const x86_core_base_machine_run_budget budget = {.ticks = 20000000u};
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK);
    lib_test_assert(result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(x86_core_base_machine_set_smi(machine, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_set_smi(machine, LIB_FALSE) == LIB_STATUS_OK);
    lib_status status = x86_core_base_machine_run(machine, budget, &result);
    lib_test_assert(x86_core_whp_test_integration_dma_read(&test) == LIB_STATUS_OK);
    lib_test_assert(test.bank[0xccu] == 0xabu);
    lib_test_assert(test.writes == (mode == X86_CORE_WHP_TEST_INTEGRATION_SAVE_ERROR ? 103u : 122u));
    if (mode == X86_CORE_WHP_TEST_INTEGRATION_SAVE_ERROR || mode == X86_CORE_WHP_TEST_INTEGRATION_MISALIGNED_BANK) {
        lib_test_assert(status == (mode == X86_CORE_WHP_TEST_INTEGRATION_SAVE_ERROR ? LIB_STATUS_IO_ERROR :
            LIB_STATUS_UNSUPPORTED));
        lib_test_assert(!test.switched && test.active && test.reads == 0u &&
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT);
        /* Reset must withdraw the private view before the next reset fetch.
         * No byte in the abandoned handler may execute on the new VP. */
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK && !test.active);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x60200u, code,
            sizeof(code)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
            result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT && !test.switched);
    } else if (mode == X86_CORE_WHP_TEST_INTEGRATION_UNKNOWN_OPCODE) {
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED && test.reads == 0u);
    } else if (mode == X86_CORE_WHP_TEST_INTEGRATION_RESTORE_ERROR) {
        lib_test_assert(status == LIB_STATUS_IO_ERROR && test.reads == 1u);
    } else {
        lib_test_assert(status == LIB_STATUS_OK && test.reads == 122u && !test.active);
        lib_u16 value = 0u;
        lib_test_assert(x86_core_base_machine_memory_read(machine, 0x500u, &value, 2u) == LIB_STATUS_OK);
        lib_test_assert(value == 0x5aa5u);
        if (mode == X86_CORE_WHP_TEST_INTEGRATION_PROTECTED_RETURN) {
            lib_test_assert(x86_core_base_machine_memory_read(machine, 0x502u, &value, 2u) ==
                LIB_STATUS_OK && (value & 1u) != 0u);
        }
        lib_test_assert(test.bank[0x28u] == 0xa5u && test.bank[-0x10000 + 0x28] == 0x34u);
    }
    lib_test_assert(test.switched == (mode != X86_CORE_WHP_TEST_INTEGRATION_SAVE_ERROR && mode != X86_CORE_WHP_TEST_INTEGRATION_MISALIGNED_BANK));
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
    lib_test_assert(test.transitions == 2u && test.allocation == LIB_NULL);
}

static lib_status x86_core_whp_test_integration_pulse(x86_core_base_machine_context *machine, x86_core_base_machine_run_result *result)
{
    lib_test_assert(x86_core_base_machine_set_smi(machine, LIB_TRUE) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_set_smi(machine, LIB_FALSE) == LIB_STATUS_OK);
    return x86_core_base_machine_run(machine, (x86_core_base_machine_run_budget){.ticks = 33000000u}, result);
}

static lib_u32 x86_core_whp_test_integration_read_value(x86_core_base_machine_context *machine, lib_u32 address)
{
    lib_u32 value = 0u;
    lib_test_assert(x86_core_base_machine_memory_read(machine, address, &value, 4u) == LIB_STATUS_OK);
    return value;
}

typedef enum x86_core_whp_test_integration_sx_case {
    X86_CORE_WHP_TEST_INTEGRATION_SX_REAL, X86_CORE_WHP_TEST_INTEGRATION_SX_PROTECTED, X86_CORE_WHP_TEST_INTEGRATION_SX_HALT, X86_CORE_WHP_TEST_INTEGRATION_SX_INVALID_BASE, X86_CORE_WHP_TEST_INTEGRATION_SX_WRONG_RETURN, X86_CORE_WHP_TEST_INTEGRATION_SX_RETRY,
    X86_CORE_WHP_TEST_INTEGRATION_SX_SAVE_ERROR, X86_CORE_WHP_TEST_INTEGRATION_SX_RESTORE_ERROR, X86_CORE_WHP_TEST_INTEGRATION_SX_TEST_REGISTERS
} x86_core_whp_test_integration_sx_case;

static lib_status x86_core_whp_test_integration_trigger_smi(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    x86_core_whp_test_integration_receiver *test = owner;
    lib_test_assert(!test->active && port == 0x80u && bytes == 1u && value == 0x34u);
    if (++test->writes == 1u) {
        lib_test_assert(x86_core_base_machine_set_smi(test->machine, LIB_TRUE) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_set_smi(test->machine, LIB_FALSE) == LIB_STATUS_OK);
    }
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_sx_query(void *owner, lib_u32 address, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)address;
    (void)bytes;
    (void)access;
    return LIB_STATUS_OK;
}

static lib_status x86_core_whp_test_integration_sx_write(void *owner, lib_u32 address, lib_uptr source, lib_uptr bytes)
{
    x86_core_whp_test_integration_receiver *test = owner;
    (void)source;
    lib_test_assert(test->active && bytes == 4u && address == 0x3fffcu - 4u * test->writes);
    lib_test_assert(x86_core_whp_test_integration_dma_read(test) == LIB_STATUS_INVALID_ARGUMENT);
    ++test->writes;
    return test->mode == X86_CORE_WHP_TEST_INTEGRATION_SAVE_ERROR && test->writes == 37u ?
        LIB_STATUS_IO_ERROR : LIB_STATUS_UNSUPPORTED;
}

static lib_status x86_core_whp_test_integration_sx_read(void *owner, lib_u32 address, lib_uptr destination,
    lib_uptr bytes, lib_bool observe)
{
    x86_core_whp_test_integration_receiver *test = owner;
    (void)destination;
    lib_test_assert(test->active && !observe && test->writes == 128u &&
        bytes == 4u && address == 0x3fffcu - 4u * test->reads);
    lib_test_assert(x86_core_whp_test_integration_dma_read(test) == LIB_STATUS_INVALID_ARGUMENT);
    return ++test->reads == 43u ? LIB_STATUS_IO_ERROR : LIB_STATUS_UNSUPPORTED;
}

static void x86_core_whp_test_integration_check_sx_registers(x86_core_base_machine_context *machine, x86_core_base_machine_run_result *result)
{
    /* Read into EAX and EDX before writing from ECX and EBX.
     * RSM re-enters the halted caller. A second pulse sees the latches. */
    const lib_u8 x86_core_whp_test_integration_save[] = {
        0x0f,0x24,0xf0, 0x66,0xa3,0,6,
        0x0f,0x24,0xfa, 0x66,0x89,0x16,4,6,
        0x66,0xb9,0xfe,0x37,0x12,0x34, 0x0f,0x26,0xf1,
        0x66,0xbb,0xff,0xff,0x78,0x56, 0x0f,0x26,0xfb,
        0x0f,0xaa
    };
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x38000u, x86_core_whp_test_integration_save, sizeof(x86_core_whp_test_integration_save)) ==
        LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_integration_pulse(machine, result) == LIB_STATUS_OK &&
        result->reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        x86_core_whp_test_integration_read_value(machine, 0x600u) == 0u && x86_core_whp_test_integration_read_value(machine, 0x604u) == 0u);
    lib_test_assert(x86_core_whp_test_integration_pulse(machine, result) == LIB_STATUS_OK &&
        x86_core_whp_test_integration_read_value(machine, 0x600u) == 0x341237e0u &&
        x86_core_whp_test_integration_read_value(machine, 0x604u) == 0x5678fc1cu);
    /* A processor reset keeps RAM but clears both test registers. */
    x86_core_base_machine_signal_processor_reset(machine);
    lib_test_assert(x86_core_base_machine_run(machine,
        (x86_core_base_machine_run_budget){.ticks = 33000000u}, result) == LIB_STATUS_OK &&
        result->reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT &&
        x86_core_whp_test_integration_read_value(machine, 0x600u) == 0x341237e0u &&
        x86_core_whp_test_integration_read_value(machine, 0x604u) == 0x5678fc1cu);
    lib_test_assert(x86_core_whp_test_integration_pulse(machine, result) == LIB_STATUS_OK &&
        x86_core_whp_test_integration_read_value(machine, 0x600u) == 0u && x86_core_whp_test_integration_read_value(machine, 0x604u) == 0u);
    for (lib_u8 i = 0; i < 3u; ++i) {
        lib_u8 invalid[] = {0x66,0xb8,0,0,0,0,0x0f,0x26,0xf0,0x0f,0xaa};
        if (!i) invalid[2] = 1; /* TLB lookup */
        else if (i == 1u) invalid[3] = 8; /* valid entry */
        else invalid[8] = 0xe8; /* TR5 */
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x38000u, invalid,
            sizeof(invalid)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_whp_test_integration_pulse(machine, result) == LIB_STATUS_UNSUPPORTED &&
            result->reason == X86_CORE_BASE_MACHINE_STOP_FAULT);
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    }
}

static void x86_core_whp_test_integration_check_sx(x86_core_whp_test_integration_sx_case mode)
{
    x86_core_whp_test_integration_receiver test = {0};
    x86_core_base_machine_executor_config config = {
        .memory_bytes = 0x200000u, .address_decode = {0u, LIB_UINT32_MAX, 0u},
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 33000000u},
        .retirement_time_contract = X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE,
        .required_capabilities = X86_CORE_BASE_MACHINE_CAP_HOST_SERVICE |
            X86_CORE_BASE_MACHINE_CAP_SX_EXTERNAL_SMI | X86_CORE_BASE_MACHINE_CAP_STOP_CLOCK
    };
    x86_core_base_machine_context *machine = LIB_NULL;
    config.service_reset = X86_CORE_BASE_MACHINE_SERVICE_RESET_32;
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &machine) == LIB_STATUS_OK);
    test.machine = machine;
    const x86_core_base_machine_attachment attachment = {
        .context = &test, .finalize_devices = x86_core_whp_test_integration_release, .system_management_active = x86_core_whp_test_integration_management
    };
    lib_test_assert(x86_core_base_machine_bind_attachment(machine, &attachment) == LIB_STATUS_OK);
    const x86_core_base_machine_port_provider port = {.write = x86_core_whp_test_integration_trigger_smi};
    lib_test_assert(x86_core_base_machine_install_port_provider(machine, 0x80u, 0x80u,
        &port, &test) == LIB_STATUS_OK);
    lib_u8 rom[4096] = {[0xff0] = 0xea,0,2,0,0x60};
    const lib_u8 code[] = {0xfa,0xb8,0x34,0x12,0xf4,0xa3,0,5,0xf4,0xa3,2,5,0xf4};
    /* The first handler changes SMBASE to 40000h. The second must
     * execute at 48000h and restore AX from the relocated state map. */
    lib_u8 handler[] = {
        0x2e,0xc7,6,0xd0,0xff,0xa5,0x5a, /* CS:FFD0 = saved AX */
        0x2e,0xc7,6,2,0xff,0,0,          /* clear auto-HLT */
        0x2e,0x66,0xc7,6,0xf8,0xfe,0,0,4,0,
        0x0f,0xaa
    };
    const lib_bool fail_transfer = mode == X86_CORE_WHP_TEST_INTEGRATION_SX_SAVE_ERROR || mode == X86_CORE_WHP_TEST_INTEGRATION_SX_RESTORE_ERROR;
    if (fail_transfer) {
        /* Observe all dwords via normal physical decode. The handler
         * performs no memory operation of its own before RSM. */
        const x86_core_base_machine_memory_device_route route = {
            0x3fe00u, 512u, {x86_core_whp_test_integration_sx_read, x86_core_whp_test_integration_sx_write, x86_core_whp_test_integration_sx_query},
            X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_OVERLAY, LIB_NULL
        };
        test.mode = mode == X86_CORE_WHP_TEST_INTEGRATION_SX_SAVE_ERROR ? X86_CORE_WHP_TEST_INTEGRATION_SAVE_ERROR : X86_CORE_WHP_TEST_INTEGRATION_RESTORE_ERROR;
        lib_test_assert(x86_core_base_machine_install_memory_device_routes(machine, &route,
            1u, LIB_NULL, LIB_NULL, &test) == LIB_STATUS_OK);
        handler[0] = 0x0f;
        handler[1] = 0xaa;
    }
    if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_HALT) handler[12] = 1;
    if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_INVALID_BASE) handler[20] = 1;
    if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_WRONG_RETURN) handler[25] = 7;
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping(machine,
        0xf0000u, rom, sizeof(rom)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_register_immutable_rom_mapping_reset_window(
        machine, 0xf0000u, 0xfffff000u, 4096u) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x60200u, code,
        sizeof(code)) == LIB_STATUS_OK);
    lib_u32 ds = LIB_UINT32_MAX;
    lib_test_assert(x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_DS,
        &ds) == LIB_STATUS_OK && ds == 0u);
    if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_PROTECTED) x86_core_whp_test_integration_install_protected_entry(machine);
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x38000u, handler,
        sizeof(handler)) == LIB_STATUS_OK);
    handler[5] = 0x46;
    lib_test_assert(x86_core_base_machine_memory_write(machine, 0x48000u, handler,
        sizeof(handler)) == LIB_STATUS_OK);
    x86_core_base_machine_run_result result;
    const x86_core_base_machine_run_budget budget = {.ticks = 33000000u};
    lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
        result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_DS,
        &ds) == LIB_STATUS_OK && ds == (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_PROTECTED ? 0x10u : 0u));
    if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_TEST_REGISTERS) {
        x86_core_whp_test_integration_check_sx_registers(machine, &result);
        lib_test_assert(!test.active && test.transitions == 12u);
        lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
        return;
    }
    if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_RETRY) {
        /* Signal during OUT. The handler requests one retry at the saved
         * instruction and edits the saved SI. The second OUT must complete. */
        const lib_u8 output[] = {
            0xfa,0xb8,0x34,0x12,0xbe,0x56,0x78,0xe6,0x80,0x89,0x36,0,5,0xf4
        };
        const lib_u8 retry[] = {
            0x2e,0xc7,6,0,0xff,0xff,0,
            0x2e,0xc7,6,0x0c,0xff,0x12,0x34,0x0f,0xaa
        };
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x60200u, output,
            sizeof(output)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(machine, 0x38000u, retry,
            sizeof(retry)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_run(machine, budget, &result) == LIB_STATUS_OK &&
            result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
        lib_test_assert(test.writes == 2u && !test.active && test.transitions == 2u);
        lib_test_assert(x86_core_whp_test_integration_read_value(machine, 0x3ff10u) == 0x207u &&
            x86_core_whp_test_integration_read_value(machine, 0x500u) == 0x3412u);
        lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
        return;
    }
    const lib_status status = x86_core_whp_test_integration_pulse(machine, &result);
    if (fail_transfer) {
        lib_test_assert(status == LIB_STATUS_IO_ERROR && test.active &&
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT);
        lib_test_assert(test.writes == (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_SAVE_ERROR ? 37u : 128u) &&
            test.reads == (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_SAVE_ERROR ? 0u : 43u));
        lib_test_assert(x86_core_whp_test_integration_dma_read(&test) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK && !test.active);
    } else if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_INVALID_BASE || mode == X86_CORE_WHP_TEST_INTEGRATION_SX_WRONG_RETURN) {
        lib_test_assert(status == LIB_STATUS_UNSUPPORTED && test.active &&
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT);
        lib_test_assert(x86_core_base_machine_reset(machine) == LIB_STATUS_OK && !test.active);
    } else {
        lib_test_assert(status == LIB_STATUS_OK && !test.active &&
            result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
        lib_test_assert(x86_core_whp_test_integration_read_value(machine, 0x3fefcu) == 0x30000u);
        lib_test_assert(x86_core_whp_test_integration_read_value(machine, 0x3fff0u) == (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_PROTECTED ? 0x24bu : 0x205u));
        lib_test_assert(x86_core_base_machine_debug_read_register(machine, X86_CORE_BASE_CPU_DEBUG_DS,
            &ds) == LIB_STATUS_OK && ds == (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_PROTECTED ? 0x10u : 0u));
        const lib_u32 marker = x86_core_whp_test_integration_read_value(machine, 0x500u);
        if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_HALT) lib_test_assert(marker == 0u && result.linear_pc == 0x60205u);
        else lib_test_assert((marker & 0xffffu) == 0x5aa5u);
        if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_PROTECTED) lib_test_assert(marker & 0x10000u);
        if (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_REAL) {
            lib_test_assert(x86_core_whp_test_integration_pulse(machine, &result) == LIB_STATUS_OK && !test.active);
            lib_test_assert(x86_core_whp_test_integration_read_value(machine, 0x500u) == 0x5a465aa5u &&
                x86_core_whp_test_integration_read_value(machine, 0x4fff0u) == 0x209u);
        }
    }
    lib_test_assert(x86_core_base_machine_destroy(machine) == LIB_STATUS_OK);
    lib_test_assert(test.transitions == (mode == X86_CORE_WHP_TEST_INTEGRATION_SX_REAL ? 4u : 2u));
}

int main(void)
{
    x86_core_whp_test_integration_check_sx(X86_CORE_WHP_TEST_INTEGRATION_SX_REAL);
    x86_core_whp_test_integration_check_sx(X86_CORE_WHP_TEST_INTEGRATION_SX_PROTECTED);
    x86_core_whp_test_integration_check_sx(X86_CORE_WHP_TEST_INTEGRATION_SX_HALT);
    x86_core_whp_test_integration_check_sx(X86_CORE_WHP_TEST_INTEGRATION_SX_RETRY);
    x86_core_whp_test_integration_check_sx(X86_CORE_WHP_TEST_INTEGRATION_SX_TEST_REGISTERS);
    x86_core_whp_test_integration_check_sx(X86_CORE_WHP_TEST_INTEGRATION_SX_SAVE_ERROR);
    x86_core_whp_test_integration_check_sx(X86_CORE_WHP_TEST_INTEGRATION_SX_RESTORE_ERROR);
    x86_core_whp_test_integration_check_sx(X86_CORE_WHP_TEST_INTEGRATION_SX_INVALID_BASE);
    x86_core_whp_test_integration_check_sx(X86_CORE_WHP_TEST_INTEGRATION_SX_WRONG_RETURN);
    x86_core_whp_test_integration_check_pulse(X86_CORE_WHP_TEST_INTEGRATION_REAL_RETURN);
    x86_core_whp_test_integration_check_pulse(X86_CORE_WHP_TEST_INTEGRATION_PROTECTED_RETURN);
    x86_core_whp_test_integration_check_pulse(X86_CORE_WHP_TEST_INTEGRATION_RESTORE_ERROR);
    x86_core_whp_test_integration_check_pulse(X86_CORE_WHP_TEST_INTEGRATION_UNKNOWN_OPCODE);
    x86_core_whp_test_integration_check_pulse(X86_CORE_WHP_TEST_INTEGRATION_SAVE_ERROR);
    x86_core_whp_test_integration_check_pulse(X86_CORE_WHP_TEST_INTEGRATION_MISALIGNED_BANK);
    return 0;
}
