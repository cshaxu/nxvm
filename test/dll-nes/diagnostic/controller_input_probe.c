#include "../machine/rom_fixture_interface.h"
#include "kvm/base/input_interface.h"
#include "lib/types/file_interface.h"

/* Explicit owner-ROM diagnostic, never an automatic CTest. No native window,
 * pacing, audio endpoint or saved-media mutation is involved. The bounded
 * output contains controller observations, not cartridge bytes. */
static lib_bool dll_nes_test_diagnostic_deliver(void *context, const kvm_types_input_event *event)
{
    dll_nes_machine_driver_deliver_input(context, event);
    return LIB_TRUE;
}

static lib_status dll_nes_test_diagnostic_probe(const char *path, lib_bool character)
{
    dll_nes_machine_driver *driver = LIB_NULL;
    lib_status status = dll_nes_machine_driver_create(&driver,
        &(dll_nes_machine_driver_options){0});
    lib_u32 latches = 0u, nonzero = 0u, close_pairs = 0u;
    lib_bool start_seen = LIB_FALSE, release_seen = LIB_FALSE;
    lib_u32 reads = 0u, writes = 0u;
    lib_u64 previous_cycle = 0u;
    lib_bool injected = LIB_FALSE, released = LIB_FALSE;
    kvm_types_input_event key = {.type = KVM_TYPES_EVENT_KEY, .origin.identity = 1u,
        .data.key = {.key = LIB_KEY_ENTER, .pressed = LIB_TRUE}};

    if (status != LIB_STATUS_OK) return status;
    if (!dll_nes_machine_driver_set_media(driver, path, LIB_STORAGE_MEDIUM_READONLY)) {
        status = LIB_STATUS_IO_ERROR;
        goto done;
    }
    lib_c_printf("mode=%s\n", character ? "character-pulse" : "held-enter");
    dll_nes_core_machine *machine = dll_nes_test_machine_driver_core(driver);
    dll_nes_test_core_counters counters = dll_nes_test_core_read_counters(machine);
    for (lib_u32 step = 0u; step < 10000000u; ++step) {
        dll_nes_core_run_result result;
        lib_bool strobe = counters.strobe;

        if (!injected && counters.frames >= 180u) {
            if (character) {
                lib_base_keyboard_decoder normalizer = {0};
                const lib_base_keyboard_record record = {
                    .kind = LIB_BASE_KEYBOARD_CHARACTER, .utf16 = '\r',
                    .repeat_count = 1u};
                if (kvm_base_keyboard_submit_record(&normalizer,
                        &record, dll_nes_test_diagnostic_deliver, driver) != LIB_BASE_KEYBOARD_EMITTED) {
                    status = LIB_STATUS_INTERNAL_ERROR;
                    goto done;
                }
            } else dll_nes_machine_driver_deliver_input(driver, &key);
            injected = LIB_TRUE;
        }
        if (!character && !released && counters.frames >= 190u) {
            key.data.key.pressed = LIB_FALSE;
            dll_nes_machine_driver_deliver_input(driver, &key);
            released = LIB_TRUE;
        }
        status = dll_nes_core_machine_run(machine, 1u, 32u, &result);
        if (status != LIB_STATUS_OK || result.trap_valid) {
            if (status == LIB_STATUS_OK) status = LIB_STATUS_UNSUPPORTED;
            goto done;
        }
        counters = dll_nes_test_core_read_counters(machine);
        const dll_nes_core_observation state = dll_nes_test_core_state(machine);
        dll_nes_core_bus_transfer trace[DLL_NES_CORE_MACHINE_TRACE_CAPACITY];
        lib_u32 trace_count;
        status = dll_nes_core_machine_trace_copy(machine, trace, DLL_NES_CORE_MACHINE_TRACE_CAPACITY, &trace_count);
        if (status != LIB_STATUS_OK) goto done;
        for (lib_u32 i = 0u; i < trace_count; ++i) {
            const dll_nes_core_bus_transfer *transfer = &trace[i];
            if (injected && transfer->kind == DLL_NES_CORE_BUS_TRANSFER_READ &&
                transfer->address == 0x4016u) ++reads;
            if (reads >= 16u && counters.frames == 180u &&
                transfer->kind == DLL_NES_CORE_BUS_TRANSFER_WRITE &&
                transfer->address < 0x100u && writes < 24u) {
                lib_c_printf("post-poll pc=%04x ram=%02x value=%02x\n",
                    state.pc, transfer->address, transfer->value);
                ++writes;
            }
            if (transfer->kind != DLL_NES_CORE_BUS_TRANSFER_WRITE ||
                transfer->address != 0x4016u) continue;
            if (strobe && (transfer->value & 1u) == 0u && injected) {
                lib_u64 gap = state.cycles - previous_cycle;
                if (latches != 0u && gap < 1000u) ++close_pairs;
                if (counters.captured != 0u) ++nonzero;
                if (counters.captured == 0x08u) start_seen = LIB_TRUE;
                if (start_seen && counters.captured == 0u && (character || released))
                    release_seen = LIB_TRUE;
                if (latches < 12u)
                    lib_c_printf("latch=%u frame=%u gap_cycles=%llu buttons=%02x\n",
                        latches, counters.frames,
                        (unsigned long long)gap, counters.captured);
                previous_cycle = state.cycles;
                ++latches;
            }
            strobe = (transfer->value & 1u) != 0u;
        }
        if (counters.frames >= 200u) {
            lib_c_printf("latches=%u nonzero=%u close_pairs=%u\n",
                latches, nonzero, close_pairs);
            status = release_seen ? LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
            goto done;
        }
    }
    status = LIB_STATUS_LIMIT_EXCEEDED;
done:
    {
        lib_status cleanup = dll_nes_machine_driver_destroy(driver);
        if (status == LIB_STATUS_OK) status = cleanup;
    }
    return status;
}

int main(int argc, char **argv)
{
    lib_status status;
    if (argc != 2) return 2;
    status = dll_nes_test_diagnostic_probe(argv[1], LIB_FALSE);
    if (status == LIB_STATUS_OK) status = dll_nes_test_diagnostic_probe(argv[1], LIB_TRUE);
    if (status != LIB_STATUS_OK) lib_c_printf("probe_status=%u\n", status);
    return status == LIB_STATUS_OK ? 0 : 1;
}
