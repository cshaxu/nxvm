#include "lib/types/memory_interface.h"
#include "board_binding_fixture_interface.h"
#include "ibmpc-hardware/board-base/machine_board_state.h"

static x86_core_base_machine_attachment *ibmpc_hardware_test_board_base_captured_binding;
static lib_size *ibmpc_hardware_test_board_base_constructor_attempts;
static lib_u32 ibmpc_hardware_test_board_base_rejected_device;
static lib_bool ibmpc_hardware_test_board_base_rejection_reached;
static lib_size *ibmpc_hardware_test_board_base_destroyed_machines;
static lib_bool ibmpc_hardware_test_board_base_rejected_ports;
static lib_bool ibmpc_hardware_test_board_base_port_rejection_reached;
static lib_size ibmpc_hardware_test_board_base_submitted_ports;
static x86_core_base_machine_executor_config *ibmpc_hardware_test_board_base_captured_executor;
static lib_size *ibmpc_hardware_test_board_base_captured_constructor_count;

void ibmpc_hardware_test_board_base_observe_constructor(x86_core_base_machine_executor_config *config,
    lib_size *count)
{
    ibmpc_hardware_test_board_base_captured_executor = config;
    ibmpc_hardware_test_board_base_captured_constructor_count = count;
}

void ibmpc_hardware_test_board_base_reject_ports(lib_bool reject)
{
    ibmpc_hardware_test_board_base_rejected_ports = reject;
    ibmpc_hardware_test_board_base_port_rejection_reached = LIB_FALSE;
    ibmpc_hardware_test_board_base_submitted_ports = 0u;
}

lib_bool ibmpc_hardware_test_board_base_ports_rejected(lib_size count)
{
    return ibmpc_hardware_test_board_base_port_rejection_reached && ibmpc_hardware_test_board_base_submitted_ports == count;
}

lib_size ibmpc_hardware_test_board_base_submitted_port_count(void)
{
    return ibmpc_hardware_test_board_base_submitted_ports;
}

static void ibmpc_hardware_test_board_base_board_test_destroy(x86_core_base_machine_context *machine)
{
    if (ibmpc_hardware_test_board_base_destroyed_machines != LIB_NULL) ++*ibmpc_hardware_test_board_base_destroyed_machines;
    x86_core_base_machine_destroy(machine);
}

static lib_status ibmpc_hardware_test_board_base_board_test_dma(ibmpc_hardware_board_base_dma_bus **out_bus,
    x86_core_base_machine_context *machine, lib_u8 count, lib_bool page_ports_plain_scratch)
{
    if (ibmpc_hardware_test_board_base_rejected_device == 1u) {
        ibmpc_hardware_test_board_base_rejection_reached = LIB_TRUE;
        *out_bus = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return ibmpc_hardware_board_base_dma_initialize(out_bus, machine, count,
        page_ports_plain_scratch);
}

static lib_status ibmpc_hardware_test_board_base_board_test_pic(ibmpc_hardware_board_base_pic_bus **out_master,
    ibmpc_hardware_board_base_pic_bus **out_slave, x86_core_base_machine_context *machine,
    ibmpc_hardware_board_base_pic_topology topology)
{
    if (ibmpc_hardware_test_board_base_rejected_device == 2u) {
        ibmpc_hardware_test_board_base_rejection_reached = LIB_TRUE;
        *out_master = LIB_NULL;
        *out_slave = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return ibmpc_hardware_board_base_pic_initialize(out_master, out_slave, machine, topology);
}

static lib_status ibmpc_hardware_test_board_base_board_test_pit(x86_core_base_machine_context *machine,
    ibmpc_hardware_chips_pit825x_device *pit, lib_u16 base)
{
    if ((ibmpc_hardware_test_board_base_rejected_device == 3u && base == 0x40u) ||
        (ibmpc_hardware_test_board_base_rejected_device == 7u && base != 0x40u)) {
        ibmpc_hardware_test_board_base_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    return ibmpc_hardware_board_base_pit_install_ports(machine, pit, base);
}

static lib_status ibmpc_hardware_test_board_base_board_test_video(x86_core_base_machine_context *machine, ibmpc_hardware_board_base_vadp **out_adapter)
{
    if (ibmpc_hardware_test_board_base_rejected_device == 4u) {
        ibmpc_hardware_test_board_base_rejection_reached = LIB_TRUE;
        *out_adapter = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return ibmpc_hardware_board_base_vadp_create(machine, out_adapter);
}

static lib_status ibmpc_hardware_test_board_base_board_test_kbc(x86_core_base_machine_context *machine, ibmpc_hardware_board_at_kbc **out_kbc)
{
    if (ibmpc_hardware_test_board_base_rejected_device == 5u) {
        ibmpc_hardware_test_board_base_rejection_reached = LIB_TRUE;
        *out_kbc = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return ibmpc_hardware_board_at_kbc_create(machine, out_kbc);
}

static lib_status ibmpc_hardware_test_board_base_reject_keyboard(ibmpc_hardware_board_base_state *board,
    const ibmpc_hardware_board_base_config *config)
{
    (void)board;
    (void)config;
    ibmpc_hardware_test_board_base_rejection_reached = LIB_TRUE;
    return LIB_STATUS_NO_MEMORY;
}

static lib_status ibmpc_hardware_test_board_base_board_test_ports(x86_core_base_machine_context *machine,
    const x86_core_base_machine_port_route *routes, lib_size count)
{
    ibmpc_hardware_test_board_base_submitted_ports = count;
    if (ibmpc_hardware_test_board_base_rejected_ports) {
        ibmpc_hardware_test_board_base_port_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    if (ibmpc_hardware_test_board_base_rejected_device == 8u) {
        ibmpc_hardware_test_board_base_rejection_reached = LIB_TRUE;
        return LIB_STATUS_NO_MEMORY;
    }
    return x86_core_base_machine_install_port_routes(machine, routes, count);
}

static lib_status ibmpc_hardware_test_board_base_board_test_construct(
    const x86_core_base_machine_executor_config *config,
    x86_core_base_machine_context **out_machine)
{
    if (ibmpc_hardware_test_board_base_captured_executor != LIB_NULL) *ibmpc_hardware_test_board_base_captured_executor = *config;
    if (ibmpc_hardware_test_board_base_captured_constructor_count != LIB_NULL) ++*ibmpc_hardware_test_board_base_captured_constructor_count;
    if (ibmpc_hardware_test_board_base_constructor_attempts != LIB_NULL) {
        ++*ibmpc_hardware_test_board_base_constructor_attempts;
        *out_machine = LIB_NULL;
        return LIB_STATUS_NO_MEMORY;
    }
    return x86_core_base_machine_neutral_create(config, out_machine);
}

static lib_status ibmpc_hardware_test_board_base_board_test_bind(x86_core_base_machine_context *machine,
    const x86_core_base_machine_attachment *attachment)
{
    const lib_status status = x86_core_base_machine_bind_attachment(machine, attachment);

    if (status == LIB_STATUS_OK && ibmpc_hardware_test_board_base_captured_binding != LIB_NULL)
        *ibmpc_hardware_test_board_base_captured_binding = *attachment;
    return status;
}

/* Same-owner observation of the actual public bind call. Machine's own
 * attachment test proves its stored copy, including the context lifetime. */
#define x86_core_base_machine_bind_attachment ibmpc_hardware_test_board_base_board_test_bind
#define x86_core_base_machine_neutral_create ibmpc_hardware_test_board_base_board_test_construct
#define x86_core_base_machine_destroy ibmpc_hardware_test_board_base_board_test_destroy
#define ibmpc_hardware_board_base_dma_initialize ibmpc_hardware_test_board_base_board_test_dma
#define ibmpc_hardware_board_base_pic_initialize ibmpc_hardware_test_board_base_board_test_pic
#define ibmpc_hardware_board_base_pit_install_ports ibmpc_hardware_test_board_base_board_test_pit
#define ibmpc_hardware_board_base_vadp_create ibmpc_hardware_test_board_base_board_test_video
#define ibmpc_hardware_board_at_kbc_create ibmpc_hardware_test_board_base_board_test_kbc
#define x86_core_base_machine_install_port_routes ibmpc_hardware_test_board_base_board_test_ports
#include "ibmpc-hardware/board-base/machine_board.c"
#undef x86_core_base_machine_install_port_routes
#undef ibmpc_hardware_board_at_kbc_create
#undef ibmpc_hardware_board_base_vadp_create
#undef ibmpc_hardware_board_base_pit_install_ports
#undef ibmpc_hardware_board_base_pic_initialize
#undef ibmpc_hardware_board_base_dma_initialize
#undef x86_core_base_machine_destroy
#undef x86_core_base_machine_neutral_create
#undef x86_core_base_machine_bind_attachment

lib_i32 ibmpc_hardware_test_board_base_device_failure(const ibmpc_hardware_board_base_config *config,
    lib_u32 dependency)
{
    x86_core_base_machine_context *machine = (x86_core_base_machine_context *)(lib_uptr)1u;
    ibmpc_hardware_board_base_state *board = (ibmpc_hardware_board_base_state *)(lib_uptr)1u;
    lib_size destroyed = 0u;
    lib_status status;
    lib_i32 failed;

    ibmpc_hardware_board_base_keyboard_binding binding;
    ibmpc_hardware_board_base_config candidate = *config;
    if (dependency == 6u) {
        binding = *config->keyboard_binding;
        binding.create = ibmpc_hardware_test_board_base_reject_keyboard;
        candidate.keyboard_binding = &binding;
    }
    ibmpc_hardware_test_board_base_rejected_device = dependency;
    ibmpc_hardware_test_board_base_rejection_reached = LIB_FALSE;
    ibmpc_hardware_test_board_base_destroyed_machines = &destroyed;
    status = ibmpc_hardware_board_base_create(&candidate, &machine, &board);
    ibmpc_hardware_test_board_base_destroyed_machines = LIB_NULL;
    ibmpc_hardware_test_board_base_rejected_device = 0u;
    failed = status != LIB_STATUS_NO_MEMORY || machine != LIB_NULL ||
        board != LIB_NULL || !ibmpc_hardware_test_board_base_rejection_reached || destroyed != 1u;
    if (status == LIB_STATUS_OK) x86_core_base_machine_destroy(machine);
    return failed;
}

lib_status ibmpc_hardware_test_board_base_constructor_failure(const ibmpc_hardware_board_base_config *config,
    x86_core_base_machine_context **out_machine, ibmpc_hardware_board_base_state **out_board,
    lib_size *out_attempts)
{
    lib_status status;

    *out_attempts = 0u;
    ibmpc_hardware_test_board_base_constructor_attempts = out_attempts;
    status = ibmpc_hardware_board_base_create(config, out_machine, out_board);
    ibmpc_hardware_test_board_base_constructor_attempts = LIB_NULL;
    return status;
}

lib_status ibmpc_hardware_test_board_base_binding_create(const ibmpc_hardware_board_base_config *config,
    x86_core_base_machine_context **out_machine, x86_core_base_machine_attachment *out_expected)
{
    ibmpc_hardware_board_base_state *board = LIB_NULL;
    lib_status status;
    if (out_expected == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(out_expected, 0, sizeof(*out_expected));
    ibmpc_hardware_board_base_refresh_nmi(LIB_NULL);
    ibmpc_hardware_test_board_base_captured_binding = out_expected;
    status = ibmpc_hardware_board_base_create(config, out_machine, &board);
    ibmpc_hardware_test_board_base_captured_binding = LIB_NULL;
    if (status != LIB_STATUS_OK) return status;
    if (board->core != *out_machine || out_expected->context != board ||
        out_expected->reset_devices != ibmpc_hardware_board_base_reset_devices ||
        out_expected->reset_clocks != ibmpc_hardware_board_base_reset_clocks ||
        out_expected->refresh_nmi != ibmpc_hardware_board_base_refresh_nmi ||
        out_expected->finalize_devices != ibmpc_hardware_board_base_finalize_devices) {
        x86_core_base_machine_destroy(*out_machine);
        *out_machine = LIB_NULL;
        return LIB_STATUS_INTERNAL_ERROR;
    }
    return LIB_STATUS_OK;
}
