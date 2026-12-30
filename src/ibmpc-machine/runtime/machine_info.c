/* Copyright 2012-2014 Neko. */
#include "lib/types/memory_interface.h"


#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-machine/runtime/machine_private.h"
#include "ibmpc-machine/media/fdd_interface.h"
#include "ibmpc-machine/media/hdd_interface.h"
#include "ibmpc-machine/runtime/control.h"
#include "ibmpc-machine/runtime/fault.h"

lib_status ibmpc_machine_runtime_get_information(const ibmpc_machine_runtime_instance *session,
    ibmpc_machine_runtime_information *out_information)
{
    x86_core_base_cpu_profile cpu_profile;
    const ibmpc_machine_runtime_fault_outcome *fault;
    lib_size memory_bytes = 0u;
    lib_status status;

    if (session == LIB_NULL || out_information == LIB_NULL) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    if (session->x86_core_base_machine_context == LIB_NULL) return LIB_STATUS_INVALID_STATE;
    status = x86_core_base_machine_get_memory_bytes(session->x86_core_base_machine_context, &memory_bytes);
    if (status != LIB_STATUS_OK) return status;
    const lib_bool service = session->construction.core_config.retirement_time_contract ==
        X86_CORE_BASE_MACHINE_RETIREMENT_TIME_HOST_SERVICE;
    if (service && session->construction.configured_cpu != X86_CORE_BASE_CPU_PROFILE_DEFAULT) {
        cpu_profile = session->construction.configured_cpu;
    } else {
        status = x86_core_base_machine_get_cpu_profile(session->x86_core_base_machine_context, &cpu_profile);
        if (status != LIB_STATUS_OK) return status;
    }
    lib_memory_set(out_information, 0, sizeof(*out_information));
    out_information->cpu_profile = cpu_profile;
    out_information->cpu_name = x86_core_base_cpu_profile_name(cpu_profile);
    out_information->host_service = service;
    out_information->configured_fpu = service ? session->construction.configured_fpu :
        session->construction.core_config.fpu_profile;
    out_information->memory_bytes = memory_bytes;
    if (session->construction.floppy_slot_count != 0u) {
        out_information->floppy_image_bytes = ibmpc_machine_media_fdd_image_size(
            session->floppy[0u]);
        out_information->floppy_media_inserted = ibmpc_machine_media_fdd_has_media(
            session->floppy[0u]);
    }
    out_information->fixed_disk_present = session->construction.hdc_present;
    if (session->construction.hdc_present) {
        out_information->fixed_disk_cylinders = ibmpc_machine_media_hdd_cylinders(
            session->fixed_disk[0u]);
        out_information->fixed_disk_image_bytes = ibmpc_machine_media_hdd_image_size(
            session->fixed_disk[0u]);
        out_information->fixed_disk_media_connected = ibmpc_machine_media_hdd_has_media(
            session->fixed_disk[0u]);
    }
    out_information->external_firmware = session->construction.firmware_provider != LIB_NULL;
    out_information->active = ibmpc_machine_runtime_executor_state_is_active(
        &session->control);
    fault = &session->fault_outcome;
    out_information->fault_valid = fault->valid;
    if (fault->valid) {
        out_information->fault_detail = fault->run.detail;
        out_information->fault_linear_pc = fault->run.linear_pc;
        out_information->fault_exception_valid = fault->diagnostic.first_fault.valid;
        out_information->fault_exception_mask = fault->diagnostic.first_fault.exception_mask;
        out_information->fault_exception_code = fault->diagnostic.first_fault.exception_code;
        out_information->fault_exception_cs = fault->diagnostic.first_fault.point.cs;
        out_information->fault_exception_eip = fault->diagnostic.first_fault.point.eip;
    }
    return LIB_STATUS_OK;
}
