#include "lib/kvm-console/frame_interface.h"
#include "lib/types/test.h"
#include "lib/types/file.h"
#include "lib/storage/file_interface.h"
#include <stdlib.h>

#include "machine/driver.h"
#include "core/machine.h"

static kvm_console_text_frame console_frame;
static lib_bool frame_produced;

static lib_u32 probe_audio_queued(const machine_driver *driver)
{
    lib_u32 queued;
    lib_u32 writable;

    lib_test_assert(driver != LIB_NULL);
    if (driver->audio == LIB_NULL) return 0u;
    lib_test_assert(lib_audio_pcm_stream_query(driver->audio, &queued, &writable) == LIB_STATUS_OK);
    return queued;
}

static void probe(const char *path, lib_u8 mapper, lib_bool text_output)
{
    machine_driver *driver = LIB_NULL;
    const char *limit_text = getenv("MYNES_OWNER_SLICES");
    lib_u32 limit = 20000u;
    lib_u32 slice;
    static kvm_window_frame_storage frame;

    if (limit_text != LIB_NULL && limit_text[0] != '\0') {
        unsigned long value = strtoul(limit_text, LIB_NULL, 10);
        lib_test_assert(value != 0u && value <= LIB_UINT32_MAX);
        limit = (lib_u32)value;
    }
    lib_test_assert(machine_driver_create(&driver, &(machine_driver_options) {
        .text_output = text_output }) == LIB_STATUS_OK);
    lib_test_assert(machine_driver_set_media(driver, path, LIB_STORAGE_MEDIUM_READONLY));
    lib_test_assert(driver->machine != LIB_NULL && driver->machine->cartridge->mapper == mapper);
    machine_driver_set_heartbeat(driver, LIB_TRUE);
    for (slice = 0u; slice < limit && !driver->machine->trap.trap_valid; ++slice)
        lib_test_assert(machine_driver_run(driver));
    lib_test_assert(machine_driver_copy_frame(driver, &frame, &console_frame, &frame_produced) == LIB_STATUS_OK);
    lib_test_assert(frame_produced && (frame.frame.graphics != LIB_NULL) == !text_output);
    lib_c_printf("mapper=%u frame=%s slices=%u instructions=%llu frames=%u pcm=%u queued=%u dropped=%llu trap=%d reason=%u pc=%04x address=%04x opcode=%02x\n", mapper,
        text_output ? "text" : "graphics",
        slice, (unsigned long long)driver->machine->instructions,
        driver->machine->ppu.frame_revision, driver->machine->apu.sample_count,
        probe_audio_queued(driver),
        (unsigned long long)driver->machine->apu.dropped_samples,
        driver->machine->trap.trap_valid, driver->machine->trap.trap_reason,
        driver->machine->pc, driver->machine->trap.trap_address,
        driver->machine->trap.trap_opcode);
    lib_test_assert(!driver->machine->trap.trap_valid);
    machine_driver_set_heartbeat(driver, LIB_FALSE);
    lib_test_assert(probe_audio_queued(driver) == 0u);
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
    lib_test_assert(machine->cartridge->mapper == 1u);
    lib_test_assert(machine->cartridge->prg_bytes == 32768u && machine->cartridge->chr_bytes == 32768u);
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
        probe(path, cases[index].mapper, LIB_FALSE);
        if (text) probe(path, cases[index].mapper, LIB_TRUE);
        ran = LIB_TRUE;
    }
    if (!ran) lib_c_fprintf(lib_c_stderr, "Supply a MYNES_OWNER_*_ROM path.\n");
    return ran ? 0 : 2;
}
