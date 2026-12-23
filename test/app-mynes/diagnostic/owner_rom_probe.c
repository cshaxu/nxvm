#include "lib/types/memory_interface.h"
#include "lib/kvm-base/console_frame_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "lib/storage/file_interface.h"
#include <stdlib.h>

#include "../unit/machine/rom_fixture_interface.h"

static kvm_console_text_frame console_frame;
static lib_bool frame_produced;

static void check_output(machine_driver *driver, lib_u8 mapper, lib_bool text_output, lib_u32 slice)
{
    static kvm_window_frame_storage frame;
    const core_machine *machine = test_driver_core(driver);

    lib_test_assert(machine_driver_copy_frame(driver, &frame, &console_frame, &frame_produced) == LIB_STATUS_OK);
    lib_test_assert(frame_produced && (frame.frame.graphics != LIB_NULL) == !text_output);
    if (text_output)
        lib_test_assert(frame.data.text->base.text_columns == 80u && frame.data.text->base.text_rows == 25u);
    else
        lib_test_assert(frame.data.graphics->width == 256u && frame.data.graphics->height == 240u);
    const core_observation state = test_core_state(machine);
    const test_core_counters counters = test_core_read_counters(machine);
    lib_c_printf("mapper=%u frame=%s slices=%u instructions=%llu frames=%u pcm=%u queued=%u dropped=%llu trap=%d reason=%u pc=%04x address=%04x opcode=%02x\n", mapper,
        text_output ? "text" : "graphics",
        slice, (unsigned long long)state.instructions,
        counters.frames, counters.samples,
        test_driver_audio_queued(driver),
        (unsigned long long)counters.dropped,
        state.trap_valid, state.trap_reason,
        state.pc, state.trap_address,
        state.trap_opcode);
    lib_test_assert(!state.trap_valid);
}

static void probe(const char *path, lib_u8 mapper, lib_bool text_output)
{
    machine_driver *driver = LIB_NULL;
    const char *limit_text = getenv("MYNES_OWNER_SLICES");
    lib_u32 limit = 20000u;
    lib_u32 slice;

    if (limit_text != LIB_NULL && limit_text[0] != '\0') {
        unsigned long value = strtoul(limit_text, LIB_NULL, 10);
        lib_test_assert(value != 0u && value <= LIB_UINT32_MAX);
        limit = (lib_u32)value;
    }
    lib_test_assert(machine_driver_create(&driver, &(machine_driver_options) { 0 }) == LIB_STATUS_OK);
    lib_test_assert(machine_driver_set_media(driver, path, LIB_STORAGE_MEDIUM_READONLY));
    core_machine *machine = test_driver_core(driver);
    lib_test_assert(machine != LIB_NULL && test_core_mapper(machine) == mapper);
    machine_driver_set_turbo(driver, LIB_TRUE);
    machine_driver_set_heartbeat(driver, LIB_TRUE);
    emulator_machine_driver execution;
    lib_test_assert(machine_driver_make_driver(driver, &execution) == LIB_STATUS_OK);
    for (slice = 0u; slice < limit; ++slice) {
        lib_test_assert(machine_driver_run(driver));
        lib_test_assert(!execution.take_debug_stop(execution.context));
    }
    check_output(driver, mapper, LIB_FALSE, slice);
    if (text_output) {
        /* Borrow the same PPU revision. Only the running driver owns the machine. */
        machine_driver *text = test_conversion_create(machine, LIB_TRUE);
        check_output(text, mapper, LIB_TRUE, slice);
        lib_release(text);
    }
    machine_driver_set_heartbeat(driver, LIB_FALSE);
    lib_test_assert(test_driver_audio_queued(driver) == 0u);
    lib_test_assert(machine_driver_destroy(driver) == LIB_STATUS_OK);
}

static void owner_local_header_load(void)
{
    const char *path = getenv("MYNES_OWNER_MMC1_ROM");
    core_machine *machine = LIB_NULL;
    core_machine_options options = { 0 };
    void *bytes = LIB_NULL;
    lib_size byte_count = 0u;

    if (path == LIB_NULL || path[0] == '\0') return;
    lib_test_assert(lib_storage_file_read_owned(path, 65552u, &bytes, &byte_count) == LIB_STATUS_OK);
    lib_test_assert(core_machine_create(&machine, bytes, byte_count, &options) == LIB_STATUS_OK);
    test_core_check_mmc1(machine);
    core_machine_destroy(machine);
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

    owner_local_header_load();
    for (index = 0u; index < sizeof(cases) / sizeof(cases[0]); ++index) {
        const char *path = getenv(cases[index].variable);
        if (path == LIB_NULL || path[0] == '\0') continue;
        probe(path, cases[index].mapper, text);
        ran = LIB_TRUE;
    }
    if (!ran) lib_c_fprintf(lib_c_stderr, "Supply a MYNES_OWNER_*_ROM path.\n");
    return ran ? 0 : 2;
}
