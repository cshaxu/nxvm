#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/storage/file_interface.h"
#include <stdlib.h>

#include "../machine/rom_fixture_interface.h"

static lib_bool app_mynes_test_diagnostic_frame_produced;

static void app_mynes_test_diagnostic_check_output(app_mynes_machine_driver *driver, lib_u8 mapper, lib_bool text_output, lib_u32 slice)
{
    static kvm_types_window_frame_storage frame;
    const app_mynes_core_machine *machine = app_mynes_test_machine_driver_core(driver);

    lib_test_assert(app_mynes_machine_driver_copy_frame(driver, &frame, &app_mynes_test_diagnostic_frame_produced) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_test_diagnostic_frame_produced && (frame.frame.graphics != LIB_NULL) == !text_output);
    if (text_output)
        lib_test_assert(frame.data.text->text_columns == 80u && frame.data.text->text_rows == 25u);
    else
        lib_test_assert(frame.data.graphics->width == 256u && frame.data.graphics->height == 240u);
    const app_mynes_core_observation state = app_mynes_test_core_state(machine);
    const app_mynes_test_core_counters counters = app_mynes_test_core_read_counters(machine);
    lib_c_printf("mapper=%u frame=%s slices=%u instructions=%llu frames=%u pcm=%u queued=%u dropped=%llu trap=%d reason=%u pc=%04x address=%04x opcode=%02x\n", mapper,
        text_output ? "text" : "graphics",
        slice, (unsigned long long)state.instructions,
        counters.frames, counters.samples,
        app_mynes_test_machine_driver_audio_queued(driver),
        (unsigned long long)counters.dropped,
        state.trap_valid, state.trap_reason,
        state.pc, state.trap_address,
        state.trap_opcode);
    lib_test_assert(!state.trap_valid);
}

static void app_mynes_test_diagnostic_probe(const char *path, lib_u8 mapper, lib_bool text_output)
{
    app_mynes_machine_driver *driver = LIB_NULL;
    const char *limit_text = getenv("MYNES_OWNER_SLICES");
    lib_u32 limit = 20000u;
    lib_u32 slice;

    if (limit_text != LIB_NULL && limit_text[0] != '\0') {
        unsigned long value = strtoul(limit_text, LIB_NULL, 10);
        lib_test_assert(value != 0u && value <= LIB_UINT32_MAX);
        limit = (lib_u32)value;
    }
    lib_test_assert(app_mynes_machine_driver_create(&driver, &(app_mynes_machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_machine_driver_set_media(driver, path, LIB_STORAGE_MEDIUM_READONLY));
    app_mynes_core_machine *machine = app_mynes_test_machine_driver_core(driver);
    lib_test_assert(machine != LIB_NULL && app_mynes_test_core_mapper(machine) == mapper);
    app_mynes_machine_driver_set_turbo(driver, LIB_TRUE);
    app_mynes_machine_driver_set_heartbeat(driver, LIB_TRUE);
    emulator_machine_driver execution;
    lib_test_assert(app_mynes_machine_driver_make_driver(driver, &execution) == LIB_STATUS_OK);
    for (slice = 0u; slice < limit; ++slice) {
        lib_test_assert(app_mynes_machine_driver_run(driver));
        lib_test_assert(!execution.take_debug_stop(execution.context));
    }
    app_mynes_test_diagnostic_check_output(driver, mapper, LIB_FALSE, slice);
    if (text_output) {
        /* Borrow the same PPU revision. Only the running driver owns the machine. */
        app_mynes_machine_driver *text = app_mynes_test_machine_conversion_create(machine, LIB_TRUE);
        app_mynes_test_diagnostic_check_output(text, mapper, LIB_TRUE, slice);
        lib_release(text);
    }
    app_mynes_machine_driver_set_heartbeat(driver, LIB_FALSE);
    lib_test_assert(app_mynes_test_machine_driver_audio_queued(driver) == 0u);
    lib_test_assert(app_mynes_machine_driver_destroy(driver) == LIB_STATUS_OK);
}

static void app_mynes_test_diagnostic_owner_local_header_load(void)
{
    const char *path = getenv("MYNES_OWNER_MMC1_ROM");
    app_mynes_core_machine *machine = LIB_NULL;
    app_mynes_core_machine_options options = { 0 };
    void *bytes = LIB_NULL;
    lib_size byte_count = 0u;

    if (path == LIB_NULL || path[0] == '\0') return;
    lib_test_assert(lib_storage_file_read_owned(path, 65552u, &bytes, &byte_count) == LIB_STATUS_OK);
    lib_test_assert(app_mynes_core_machine_create(&machine, bytes, byte_count, &options) == LIB_STATUS_OK);
    app_mynes_test_core_check_mmc1(machine);
    app_mynes_core_machine_destroy(machine);
    lib_release(bytes);
}

int main(void)
{
    static const struct {
        const char *variable;
        lib_u8 mapper;
    } cases[] = {
        {"MYNES_OWNER_NROM_ROM", 0u},
        {"MYNES_OWNER_MMC1_ROM", 1u},
        {"MYNES_OWNER_UXROM_ROM", 2u},
        {"MYNES_OWNER_MMC3_ROM", 4u},
        {"MYNES_OWNER_MMC3_SMB3_ROM", 4u},
        {"MYNES_OWNER_MMC3_TMNT3_ROM", 4u}
    };
    lib_size index;
    lib_bool text = getenv("MYNES_OWNER_TEXT_FRAMES") != LIB_NULL;
    lib_bool ran = LIB_FALSE;

    app_mynes_test_diagnostic_owner_local_header_load();
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        const char *path = getenv(cases[index].variable);
        if (path == LIB_NULL || path[0] == '\0') continue;
        app_mynes_test_diagnostic_probe(path, cases[index].mapper, text);
        ran = LIB_TRUE;
    }
    if (!ran) lib_c_fprintf(lib_c_stderr, "Supply a MYNES_OWNER_*_ROM path.\n");
    return ran ? 0 : 2;
}
