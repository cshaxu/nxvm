#include "lib/types/memory_interface.h"
#include "ibmpc-hardware/board-at/parity_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "x86-core-base/machine/port_interface.h"

struct ibmpc_hardware_board_at_parity {
    x86_core_base_machine_context *core;
    ibmpc_hardware_chips_pit825x_device *pit;
    ibmpc_hardware_board_at_planar_parity_config config;
    ibmpc_hardware_board_at_speaker_lines speaker;
    void *speaker_context;
    lib_u8 port_b;
    lib_bool latched;
    lib_bool nmi_signaled;
};

void ibmpc_hardware_board_at_parity_refresh_nmi(ibmpc_hardware_board_at_parity *parity)
{
    if (parity != LIB_NULL && parity->config.memory_bytes != 0u &&
        parity->latched && (parity->port_b & 0x04u) != 0u &&
        !parity->nmi_signaled && x86_core_base_machine_signal_nmi(parity->core))
        parity->nmi_signaled = LIB_TRUE;
}

lib_status ibmpc_hardware_board_at_parity_report_fault(ibmpc_hardware_board_at_parity *parity)
{
    if (parity == LIB_NULL || !x86_core_base_machine_mutable_operation_is_allowed(parity->core) ||
        parity->config.memory_bytes == 0u) return LIB_STATUS_INVALID_STATE;
    parity->latched = LIB_TRUE;
    ibmpc_hardware_board_at_parity_refresh_nmi(parity);
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_board_at_parity_memory_fault(void *context, lib_u32 physical)
{
    (void)physical;
    (void)ibmpc_hardware_board_at_parity_report_fault(context);
}

static lib_status ibmpc_hardware_board_at_parity_port_read(void *context, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    const ibmpc_hardware_board_at_parity *parity = context;
    lib_u8 timer = 0u;
    if (parity == LIB_NULL || out_value == LIB_NULL || port != parity->config.port)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (parity->config.refresh_status_source ==
        IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_ELAPSED_TICK_TOGGLE) {
        if (((tick / parity->config.refresh_status_toggle_ticks) & 1u) != 0u)
            timer |= 0x10u;
    } else if (ibmpc_hardware_chips_pit825x_get_output(parity->pit, 1u)) timer |= 0x10u;
    if (ibmpc_hardware_chips_pit825x_get_output(parity->pit, 2u)) timer |= 0x20u;
    *out_value = (parity->port_b & 0x0fu) | timer | (parity->latched ? 0x80u : 0u);
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_board_at_parity_port_write(void *context, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    (void)access_bytes;
    ibmpc_hardware_board_at_parity *parity = context;
    if (parity == LIB_NULL || port != parity->config.port)
        return LIB_STATUS_INVALID_ARGUMENT;
    parity->port_b = (lib_u8)value & 0x0fu;
    if (parity->speaker != LIB_NULL) parity->speaker(parity->speaker_context, parity->port_b);
    if ((parity->port_b & 0x04u) == 0u) {
        parity->latched = LIB_FALSE;
        parity->nmi_signaled = LIB_FALSE;
    } else ibmpc_hardware_board_at_parity_refresh_nmi(parity);
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_at_parity_reset(ibmpc_hardware_board_at_parity *parity)
{
    if (parity == LIB_NULL) return;
    parity->port_b = 0x04u;
    parity->latched = LIB_FALSE;
    parity->nmi_signaled = LIB_FALSE;
    if (parity->speaker != LIB_NULL) parity->speaker(parity->speaker_context, parity->port_b);
}

void ibmpc_hardware_board_at_parity_destroy(ibmpc_hardware_board_at_parity *parity)
{
    if (parity == LIB_NULL) return;
    (void)x86_core_base_machine_remove_port_routes(parity->core, parity);
    if (parity->config.memory_bytes != 0u)
        (void)x86_core_base_machine_remove_memory_device_routes(parity->core, parity);
    lib_release(parity);
}

lib_status ibmpc_hardware_board_at_parity_create(x86_core_base_machine_context *machine, ibmpc_hardware_chips_pit825x_device *pit,
    const ibmpc_hardware_board_at_planar_parity_config *config,
    ibmpc_hardware_board_at_speaker_lines speaker, void *speaker_context,
    ibmpc_hardware_board_at_parity **out_parity)
{
    ibmpc_hardware_board_at_parity *parity;
    x86_core_base_machine_port_route route;
    lib_status status;
    if (out_parity == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_parity = LIB_NULL;
    if (machine == LIB_NULL || !x86_core_base_machine_configuration_is_open(machine))
        return LIB_STATUS_INVALID_STATE;
    if (pit == LIB_NULL || config == LIB_NULL || config->port != 0x61u ||
        (config->refresh_status_source != IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_PIT_COUNTER_1 &&
        config->refresh_status_source != IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_ELAPSED_TICK_TOGGLE) ||
        (config->refresh_status_source == IBMPC_HARDWARE_BOARD_AT_PLANAR_PARITY_REFRESH_STATUS_ELAPSED_TICK_TOGGLE &&
        config->refresh_status_toggle_ticks == 0u)) return LIB_STATUS_INVALID_ARGUMENT;
    parity = lib_allocate_zero(1u, sizeof(*parity));
    if (parity == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    parity->core = machine;
    parity->pit = pit;
    parity->config = *config;
    parity->speaker = speaker;
    parity->speaker_context = speaker_context;
    if (config->memory_bytes != 0u) {
        const x86_core_base_machine_memory_parity_config memory = {
            config->memory_bytes, ibmpc_hardware_board_at_parity_memory_fault
        };
        status = x86_core_base_machine_install_memory_device_routes(machine, LIB_NULL, 0u,
            LIB_NULL, &memory, parity);
        if (status != LIB_STATUS_OK) {
            lib_release(parity);
            return status;
        }
    }
    route = (x86_core_base_machine_port_route) {
        .address = config->port, .read = ibmpc_hardware_board_at_parity_port_read,
        .write = ibmpc_hardware_board_at_parity_port_write, .owner = parity
    };
    status = x86_core_base_machine_install_port_routes(machine, &route, 1u);
    if (status != LIB_STATUS_OK) {
        if (config->memory_bytes != 0u) {
            lib_status rollback = x86_core_base_machine_remove_memory_device_routes(machine, parity);
            if (rollback != LIB_STATUS_OK) status = rollback;
        }
        lib_release(parity);
        return status == LIB_STATUS_INVALID_STATE ? LIB_STATUS_INVALID_ARGUMENT : status;
    }
    ibmpc_hardware_board_at_parity_reset(parity);
    *out_parity = parity;
    return LIB_STATUS_OK;
}

void ibmpc_hardware_board_at_parity_observe(const ibmpc_hardware_board_at_parity *parity,
    ibmpc_hardware_board_at_planar_parity_observation *out_observation)
{
    if (out_observation == LIB_NULL) return;
    *out_observation = (ibmpc_hardware_board_at_planar_parity_observation){0};
    if (parity == LIB_NULL) return;
    out_observation->configured = parity->config.memory_bytes != 0u;
    out_observation->enabled = out_observation->configured && (parity->port_b & 0x04u) != 0u;
    out_observation->latched = parity->latched;
    out_observation->nmi_signaled = parity->nmi_signaled;
}
