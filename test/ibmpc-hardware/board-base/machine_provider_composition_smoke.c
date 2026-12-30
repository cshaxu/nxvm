#include "lib/types/file_interface.h"
#include "lib/types/memory_interface.h"
#include "x86-core-base/machine/entry_plan_interface.h"
#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "ibmpc-hardware/board-base/media_interface.h"
#include "ibmpc-hardware/chips/rtc146818/rtc146818_interface.h"

typedef struct ibmpc_hardware_test_board_base_mantle_fixture {
    ibmpc_hardware_chips_rtc146818_device *rtc;
    ibmpc_hardware_board_base_media_registry *media;
    lib_u8 media_byte;
} ibmpc_hardware_test_board_base_mantle_fixture;

static void ibmpc_hardware_test_board_base_fixture_reset(void *context)
{
    ibmpc_hardware_test_board_base_mantle_fixture *fixture = (ibmpc_hardware_test_board_base_mantle_fixture *)context;
    if (fixture != LIB_NULL) ibmpc_hardware_chips_rtc146818_reset(fixture->rtc);
}

static void ibmpc_hardware_test_board_base_fixture_advance(void *context, lib_u64 elapsed_ticks)
{
    ibmpc_hardware_test_board_base_mantle_fixture *fixture = (ibmpc_hardware_test_board_base_mantle_fixture *)context;
    if (fixture != LIB_NULL) ibmpc_hardware_chips_rtc146818_advance(fixture->rtc, elapsed_ticks);
}

static const x86_core_base_machine_execution_provider ibmpc_hardware_test_board_base_fixture_execution_provider = {
    ibmpc_hardware_test_board_base_fixture_reset,
    ibmpc_hardware_test_board_base_fixture_advance
};

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fixture_media_query(void *context,
    ibmpc_hardware_board_base_media_info *out_info)
{
    if (context == LIB_NULL || out_info == LIB_NULL) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_PERMANENT;
    }
    lib_memory_set(out_info, 0, sizeof(*out_info));
    out_info->present = LIB_TRUE;
    out_info->geometry.logical_sector_count = 1u;
    out_info->geometry.bytes_per_sector = 1u;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static ibmpc_hardware_board_base_media_result ibmpc_hardware_test_board_base_fixture_media_read(void *context,
    lib_u64 offset, void *buffer, lib_u32 byte_count)
{
    if (context == LIB_NULL || buffer == LIB_NULL || offset != 0u || byte_count != 1u) {
        return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_INVALID_RANGE;
    }
    *(lib_u8 *)buffer = *(lib_u8 *)context;
    return IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK;
}

static const ibmpc_hardware_board_base_media_provider ibmpc_hardware_test_board_base_fixture_media_provider = {
    .query = ibmpc_hardware_test_board_base_fixture_media_query,
    .read_bytes = ibmpc_hardware_test_board_base_fixture_media_read,
};

lib_i32 main(void)
{
    static const lib_u8 halt[] = { 0xf4u };
    const ibmpc_hardware_board_base_config config = {
        .memory_bytes = (2u * 1024u * 1024u),
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_8086,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE,
        .ticks_per_instruction = 1u
    };
    const ibmpc_hardware_chips_rtc146818_config rtc_config = {1u, 0u, 0u, LIB_FALSE};
    const x86_core_base_machine_entry_plan_preload preload = { 0x0200u, halt, sizeof(halt) };
    x86_core_base_machine_entry_plan plan = { 0 };
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result = {0};
    ibmpc_hardware_board_base_media_info media_info;
    ibmpc_hardware_board_base_media_result media_result;
    x86_core_base_machine_context *machine = LIB_NULL;
    ibmpc_hardware_test_board_base_mantle_fixture fixture = { 0 };
    lib_i32 failed = 0;

    fixture.media_byte = 0xa5u;
    if (ibmpc_hardware_board_base_media_registry_create(&fixture.media) != LIB_STATUS_OK ||
        ibmpc_hardware_board_base_create(&config, &machine, LIB_NULL) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_rtc146818_create(&rtc_config, LIB_NULL, LIB_NULL, &fixture.rtc) !=
            LIB_STATUS_OK) failed |= 0x01;
    if (!failed) {
        if (x86_core_base_machine_bind_execution_provider(machine,
            &ibmpc_hardware_test_board_base_fixture_execution_provider, &fixture) != LIB_STATUS_OK) failed |= 0x02;
        if (!failed && ibmpc_hardware_board_base_media_registry_bind(fixture.media, 1u,
            &fixture.media_byte, &ibmpc_hardware_test_board_base_fixture_media_provider) != LIB_STATUS_OK) failed |= 0x04;
        if (!failed && ibmpc_hardware_board_base_media_registry_freeze(fixture.media) != LIB_STATUS_OK) failed |= 0x08;
        if (!failed && x86_core_base_machine_freeze_execution_providers(machine) != LIB_STATUS_OK) failed |= 0x10;
        if (!failed && x86_core_base_machine_reset(machine) != LIB_STATUS_OK) failed |= 0x20;
    }
    plan.state.ip = 0x0200u;
    plan.state.sp = 0x1000u;
    plan.state.eflags = 0x0200u; /* IF: allow the halted CPU to accept interrupts. */
    plan.entry_physical = 0x0200u;
    plan.entry_route = X86_CORE_BASE_MACHINE_MEMORY_ROUTE_ORDINARY_RAM;
    plan.preloads = &preload;
    plan.preload_count = 1u;
    if (!failed) {
        if (x86_core_base_machine_apply_entry_plan(machine, &plan) != LIB_STATUS_OK) failed |= 0x40;
        if (!failed && (x86_core_base_machine_run(machine, budget, &result) != LIB_STATUS_OK ||
            result.reason != X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT)) failed |= 0x80;
        if (!failed && (ibmpc_hardware_board_base_media_query(fixture.media, 1u, &media_info,
            &media_result) != LIB_STATUS_OK || media_result != IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
            !media_info.present)) failed |= 0x100;
    }
    x86_core_base_machine_destroy(machine);
    ibmpc_hardware_chips_rtc146818_destroy(fixture.rtc);
    ibmpc_hardware_board_base_media_registry_destroy(fixture.media);
    if (failed) {
        lib_c_printf("mantle shape failed=%x reason=%u\n", failed, result.reason);
        return 1;
    }
    lib_c_printf("%s\n", "MANTLE-SHAPE:OK");
    return 0;
}
