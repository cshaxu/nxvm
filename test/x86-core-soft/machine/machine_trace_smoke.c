#include "lib/types/scalar_interface.h"
#include "lib/types/file_interface.h"



#include "x86-core-base/machine/machine_interface.h"
#include "executor_fixture.h"

typedef struct x86_core_soft_test_machine_trace_fixture {
    x86_core_base_machine_trace_event events[8];
    lib_u32 count;
    lib_u32 port_value;
    lib_status read_status;
} x86_core_soft_test_machine_trace_fixture;

static void x86_core_soft_test_machine_trace_callback(void *context, const x86_core_base_machine_trace_event *event)
{
    x86_core_soft_test_machine_trace_fixture *fixture = (x86_core_soft_test_machine_trace_fixture *)context;

    if (fixture->count < 8u) {
        fixture->events[fixture->count++] = *event;
    }
}

static lib_status x86_core_soft_test_machine_trace_port_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    x86_core_soft_test_machine_trace_fixture *fixture = (x86_core_soft_test_machine_trace_fixture *)owner;

    (void)port;
    if (fixture->read_status != LIB_STATUS_OK) return fixture->read_status;
    *out_value = fixture->port_value;
    return LIB_STATUS_OK;
}

static lib_status x86_core_soft_test_machine_trace_port_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value)
{
    x86_core_soft_test_machine_trace_fixture *fixture = (x86_core_soft_test_machine_trace_fixture *)owner;

    (void)access_bytes;
    (void)port;
    fixture->port_value = value;
    return LIB_STATUS_OK;
}

static lib_i32 x86_core_soft_test_machine_expect_status(lib_status actual, lib_status expected)
{
    return actual == expected ? 0 : 1;
}

lib_i32 main(void)
{
    x86_core_base_machine_context *machine = LIB_NULL;
    x86_core_base_machine_trace_provider sink;
    x86_core_base_machine_port_provider port_ops = { x86_core_soft_test_machine_trace_port_read, x86_core_soft_test_machine_trace_port_write };
    x86_core_base_machine_run_budget budget = { 1u, 0u };
    x86_core_base_machine_run_result result;
    x86_core_soft_test_machine_trace_fixture fixture = { { { 0 } }, 0u, 0u, LIB_STATUS_OK };
    lib_u32 value;
    lib_i32 failed = 0;

    sink.callback = x86_core_soft_test_machine_trace_callback;
    sink.context = &fixture;
    failed |= x86_core_soft_test_machine_expect_status(x86_core_soft_test_machine_create_executor(16u * 1024u * 1024u, &machine),
                            LIB_STATUS_OK);
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_set_trace_provider(machine, &sink),
                            LIB_STATUS_OK);
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_install_port_provider(
                                machine, 0x3ffu, 0x3ffu, &port_ops, &fixture),
                            LIB_STATUS_OK);
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_freeze_execution_providers(machine),
                            LIB_STATUS_OK);
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_reset(machine), LIB_STATUS_OK);
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_bus_write(machine, 0x3ffu, 0x55u),
                            LIB_STATUS_OK);
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_bus_read(machine, 0x3ffu, &value),
                            LIB_STATUS_OK);
    failed |= value != 0x55u;
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_request_stop(machine),
                            LIB_STATUS_OK);
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_run(machine, budget, &result),
                            LIB_STATUS_OK);
    failed |= result.reason != X86_CORE_BASE_MACHINE_STOP_REQUESTED;
    failed |= fixture.count != 5u ||
              fixture.events[0].type != X86_CORE_BASE_MACHINE_TRACE_RESET ||
              fixture.events[1].type != X86_CORE_BASE_MACHINE_TRACE_PORT_WRITE ||
              fixture.events[1].address != 0x3ffu ||
              fixture.events[1].value != 0x55u ||
              fixture.events[2].type != X86_CORE_BASE_MACHINE_TRACE_PORT_READ ||
              fixture.events[3].type != X86_CORE_BASE_MACHINE_TRACE_RESET ||
              fixture.events[4].type != X86_CORE_BASE_MACHINE_TRACE_STOP ||
              fixture.events[4].detail != X86_CORE_BASE_MACHINE_STOP_REQUESTED ||
              fixture.events[4].sequence != 4u;
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_reset(machine), LIB_STATUS_OK);
    fixture.count = 0u;
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_report_fault(machine, 0x44u),
                            LIB_STATUS_OK);
    failed |= fixture.count != 1u ||
              fixture.events[0].type != X86_CORE_BASE_MACHINE_TRACE_FAULT ||
              fixture.events[0].detail != 0x44u;
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_reset(machine), LIB_STATUS_OK);
    fixture.count = 0u;
    fixture.read_status = LIB_STATUS_INTERNAL_ERROR;
    value = 0xdeadbeefu;
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_bus_read(machine, 0x3ffu, &value),
                            LIB_STATUS_INTERNAL_ERROR);
    failed |= value != 0xdeadbeefu || fixture.count != 1u ||
              fixture.events[0].type != X86_CORE_BASE_MACHINE_TRACE_PORT_READ ||
              fixture.events[0].address != 0x3ffu ||
              fixture.events[0].value != 0u ||
              fixture.events[0].detail != LIB_STATUS_INTERNAL_ERROR;
    fixture.read_status = LIB_STATUS_OK;
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_bus_read(machine, 0x3ffu, &value),
                            LIB_STATUS_OK) || fixture.count != 2u ||
              fixture.events[1].detail != LIB_STATUS_OK;
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_set_trace_provider(machine, LIB_NULL),
                            LIB_STATUS_OK);
    failed |= x86_core_soft_test_machine_expect_status(x86_core_base_machine_reset(machine), LIB_STATUS_OK);
    failed |= fixture.count != 2u;

    x86_core_base_machine_destroy(machine);
    if (failed != 0) return 1;

    lib_c_printf("TRACE:OK\n");
    return 0;
}
