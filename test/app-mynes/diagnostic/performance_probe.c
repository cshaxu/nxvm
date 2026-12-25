#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "../machine/rom_fixture_interface.h"
#include "core/snapshot_interface.h"
#include "lib/base/clock_interface.h"
#include "lib/storage/file_interface.h"
#include "lib/types/file_interface.h"

static lib_bool app_mynes_test_diagnostic_frame_produced;

enum { APP_MYNES_TEST_DIAGNOSTIC_PERF_ROUNDS = 5, APP_MYNES_TEST_DIAGNOSTIC_PERF_WARMUP_FRAMES = 60, APP_MYNES_TEST_DIAGNOSTIC_PERF_MEASURED_FRAMES = 120 };

typedef struct app_mynes_test_diagnostic_performance_result {
    lib_u64 execution_units, conversion_units, cycles, instructions;
    lib_u64 frame_hash, audio_hash, state_hash;
} app_mynes_test_diagnostic_performance_result;

static void app_mynes_test_diagnostic_hash_bytes(lib_u64 *hash, const void *data, lib_size count)
{
    const lib_u8 *bytes = data;
    for (lib_size index = 0u; index < count; ++index)
        *hash = (*hash ^ bytes[index]) * 1099511628211ull;
}

static lib_status app_mynes_test_diagnostic_hash_state(void *context, const lib_u8 *bytes, lib_size count)
{
    app_mynes_test_diagnostic_hash_bytes(context, bytes, count);
    return LIB_STATUS_OK;
}

static void app_mynes_test_diagnostic_hash_frame(lib_u64 *hash, const kvm_types_window_frame_storage *frame)
{
    if (frame->frame.graphics) {
        app_mynes_test_diagnostic_hash_bytes(hash, frame->data.graphics->pixels,
            APP_MYNES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY * sizeof(lib_u32));
    } else {
        app_mynes_test_diagnostic_hash_bytes(hash, frame->data.text->cells,
            80u * 25u * sizeof(frame->data.text->cells[0]));
    }
}

/* Timed intervals use the actual hardware and converter, without a host pacer.
 * PCM/state/frame fingerprints run outside them; no physical endpoint is used.
 * These are guest-computation costs, not native displayed FPS or CPU attribution. */
static lib_status app_mynes_test_diagnostic_measure_round(const lib_u8 *rom, lib_size rom_size,
    lib_bool text, app_mynes_test_diagnostic_performance_result *result, lib_u64 *frequency)
{
    app_mynes_core_machine *machine = LIB_NULL;
    kvm_types_window_frame_storage *frame = LIB_NULL;
    app_mynes_machine_driver *driver = LIB_NULL;
    lib_status status;
    lib_u64 start_cycles = 0u, start_instructions = 0u;
    lib_u64 begin, end, rate;
    enum { audio_batch_capacity = 512 };
    lib_i32 samples[audio_batch_capacity];

    *result = (app_mynes_test_diagnostic_performance_result) {
        .frame_hash = 14695981039346656037ull,
        .audio_hash = 14695981039346656037ull,
        .state_hash = 14695981039346656037ull
    };
    status = app_mynes_core_machine_create(&machine, rom, rom_size,
        &(app_mynes_core_machine_options){.initial_ram_byte = 0u});
    if (status != LIB_STATUS_OK) return status;
    frame = lib_allocate_zero(1u, sizeof(*frame));
    if (frame == LIB_NULL) { status = LIB_STATUS_NO_MEMORY; goto done; }
    driver = app_mynes_test_machine_conversion_create(machine, text);
    if (lib_base_clock_monotonic_counter(&begin, frequency) != LIB_STATUS_OK) {
        status = LIB_STATUS_IO_ERROR; goto done;
    }

    for (lib_u32 number = 0u; number < APP_MYNES_TEST_DIAGNOSTIC_PERF_WARMUP_FRAMES + APP_MYNES_TEST_DIAGNOSTIC_PERF_MEASURED_FRAMES;
            ++number) {
        const lib_bool measured = number >= APP_MYNES_TEST_DIAGNOSTIC_PERF_WARMUP_FRAMES;
        const lib_u32 previous = app_mynes_test_core_read_counters(machine).frames;
        lib_u32 quanta = 0u;
        lib_u8 buttons = number >= 60u && number < 66u ? 0x08u : 0u;
        if (number >= 120u) buttons = (lib_u8)(0x82u |
            (number % 120u < 20u ? 1u : 0u));
        (void)app_mynes_core_machine_set_buttons(machine, buttons);
        if (number == APP_MYNES_TEST_DIAGNOSTIC_PERF_WARMUP_FRAMES) {
            const app_mynes_core_observation start = app_mynes_test_core_state(machine);
            start_cycles = start.cycles;
            start_instructions = start.instructions;
        }
        while (app_mynes_test_core_read_counters(machine).frames == previous) {
            app_mynes_core_run_result run = {0};
            lib_u16 count;
            if (++quanta > 1000u) { status = LIB_STATUS_LIMIT_EXCEEDED; goto done; }
            if (lib_base_clock_monotonic_counter(&begin, &rate) != LIB_STATUS_OK || rate != *frequency) {
                status = LIB_STATUS_IO_ERROR; goto done;
            }
            status = app_mynes_core_machine_run(machine, 256u, 1024u, &run);
            if (lib_base_clock_monotonic_counter(&end, &rate) != LIB_STATUS_OK || rate != *frequency ||
                    end < begin) { status = LIB_STATUS_IO_ERROR; goto done; }
            if (status != LIB_STATUS_OK || run.trap_valid) {
                lib_c_fprintf(lib_c_stderr, "core trap at frame=%u pc=%04x reason=%u\n",
                    (unsigned)number, (unsigned)app_mynes_test_core_state(machine).pc, (unsigned)run.reason);
                if (status == LIB_STATUS_OK) status = LIB_STATUS_UNSUPPORTED;
                goto done;
            }
            if (measured) result->execution_units += end - begin;
            status = app_mynes_core_machine_take_audio(machine, samples, audio_batch_capacity, &count);
            if (status != LIB_STATUS_OK) goto done;
            if (measured) app_mynes_test_diagnostic_hash_bytes(&result->audio_hash, samples,
                (lib_size)count * sizeof(samples[0]));
        }
        if (app_mynes_test_core_read_counters(machine).frames != previous + 1u ||
                app_mynes_test_core_read_counters(machine).dropped != 0u) {
            status = LIB_STATUS_INVALID_STATE; goto done;
        }
        if (!measured) continue;
        if (lib_base_clock_monotonic_counter(&begin, &rate) != LIB_STATUS_OK) {
            status = LIB_STATUS_IO_ERROR; goto done;
        }
        status = app_mynes_machine_driver_copy_frame(driver, frame, &app_mynes_test_diagnostic_frame_produced);
        if (lib_base_clock_monotonic_counter(&end, &rate) != LIB_STATUS_OK || rate != *frequency ||
                end < begin) { status = LIB_STATUS_IO_ERROR; goto done; }
        if (status != LIB_STATUS_OK || !app_mynes_test_diagnostic_frame_produced) {
            if (status == LIB_STATUS_OK) status = LIB_STATUS_INVALID_STATE;
            goto done;
        }
        result->conversion_units += end - begin;
        app_mynes_test_diagnostic_hash_frame(&result->frame_hash, frame);
    }
    const app_mynes_core_observation finish = app_mynes_test_core_state(machine);
    result->cycles = finish.cycles - start_cycles;
    result->instructions = finish.instructions - start_instructions;
    status = app_mynes_core_snapshot_write(machine, app_mynes_test_diagnostic_hash_state, &result->state_hash);
done:
    lib_release(frame);
    lib_release(driver);
    app_mynes_core_machine_destroy(machine);
    return status;
}

static int app_mynes_test_diagnostic_measure_conversion(lib_bool text)
{
    app_mynes_core_machine *machine = app_mynes_test_core_create_video_source();
    kvm_types_window_frame_storage *frame = lib_allocate_zero(1u, sizeof(*frame));
    app_mynes_machine_driver *driver = LIB_NULL;
    if (machine == LIB_NULL || frame == LIB_NULL) {
        lib_release(machine); lib_release(frame); return 1;
    }
    driver = app_mynes_test_machine_conversion_create(machine, text);
    lib_c_printf("scope,mode,scene,round,frames,conversion_ms,frame_hash\n");
    for (lib_u32 scene = 0u; scene < 4u; ++scene) {
        lib_u64 expected = 0u;
        lib_u16 *pixels = app_mynes_test_core_begin_frame(machine);
        for (lib_u32 index = 0u; index < APP_MYNES_CORE_MACHINE_VIDEO_SAMPLE_CAPACITY; ++index)
            pixels[index] = scene == 0u ? 0x20u :
                scene == 1u ? (lib_u16)((index / 8u) & 63u) :
                scene == 2u ? (lib_u16)((index * 73u + index / 256u * 17u) & 511u) :
                    (lib_u16)(0x800du | ((index & 7u) << 6u));
        for (lib_u32 round = 0u; round < APP_MYNES_TEST_DIAGNOSTIC_PERF_ROUNDS; ++round) {
            lib_u64 begin, end, frequency, rate;
            lib_u64 hash = 14695981039346656037ull;
            if (lib_base_clock_monotonic_counter(&begin, &frequency) != LIB_STATUS_OK) goto failure;
            for (lib_u32 number = 0u; number < 240u; ++number) {
                (void)app_mynes_test_core_begin_frame(machine);
                if (app_mynes_machine_driver_copy_frame(driver, frame, &app_mynes_test_diagnostic_frame_produced) != LIB_STATUS_OK ||
                        !app_mynes_test_diagnostic_frame_produced) goto failure;
            }
            if (lib_base_clock_monotonic_counter(&end, &rate) != LIB_STATUS_OK || rate != frequency ||
                    end < begin) goto failure;
            app_mynes_test_diagnostic_hash_frame(&hash, frame);
            if (round != 0u && hash != expected) goto failure;
            expected = hash;
            lib_c_printf("conversion-only,%s,%u,%u,240,%.6f,%016llx\n",
                text ? "text" : "graphics", (unsigned)scene, (unsigned)round,
                (double)(end - begin) * 1000.0 / (double)frequency / 240.0,
                (unsigned long long)hash);
        }
    }
    lib_release(driver); lib_release(frame); lib_release(machine); return 0;
failure:
    lib_release(driver); lib_release(frame); lib_release(machine); return 1;
}

int main(int argc, char **argv)
{
    void *rom = LIB_NULL;
    lib_size size = 0u;
    app_mynes_test_diagnostic_performance_result reference = {0};
    lib_bool text;
    lib_status status;

    if (argc != 3 || (lib_text_compare(argv[2], "graphics") != 0 &&
            lib_text_compare(argv[2], "text") != 0)) return 2;
    text = lib_text_compare(argv[2], "text") == 0;
    if (lib_text_compare(argv[1], "--conversion") == 0)
        return app_mynes_test_diagnostic_measure_conversion(text);
    status = lib_storage_file_read_owned(argv[1], app_mynes_core_machine_image_maximum_bytes(),
        &rom, &size);
    if (status != LIB_STATUS_OK || !app_mynes_core_machine_image_normalize_size(rom, &size)) {
        lib_release(rom); return 1;
    }
    lib_c_printf("scope,mode,round,frames,cycles,instructions,core_ms,conversion_ms,frame_hash,pcm_hash,state_hash\n");
    for (lib_u32 round = 0u; round < APP_MYNES_TEST_DIAGNOSTIC_PERF_ROUNDS; ++round) {
        app_mynes_test_diagnostic_performance_result result;
        lib_u64 frequency;
        status = app_mynes_test_diagnostic_measure_round(rom, size, text, &result, &frequency);
        if (status != LIB_STATUS_OK) break;
        if (round != 0u && (result.cycles != reference.cycles ||
                result.instructions != reference.instructions ||
                result.frame_hash != reference.frame_hash ||
                result.audio_hash != reference.audio_hash ||
                result.state_hash != reference.state_hash)) {
            status = LIB_STATUS_INVALID_STATE; break;
        }
        reference = result;
        lib_c_printf("core+conversion,%s,%u,%u,%llu,%llu,%.6f,%.6f,%016llx,%016llx,%016llx\n",
            text ? "text" : "graphics", (unsigned)round, (unsigned)APP_MYNES_TEST_DIAGNOSTIC_PERF_MEASURED_FRAMES,
            (unsigned long long)result.cycles, (unsigned long long)result.instructions,
            (double)result.execution_units * 1000.0 / (double)frequency / APP_MYNES_TEST_DIAGNOSTIC_PERF_MEASURED_FRAMES,
            (double)result.conversion_units * 1000.0 / (double)frequency / APP_MYNES_TEST_DIAGNOSTIC_PERF_MEASURED_FRAMES,
            (unsigned long long)result.frame_hash, (unsigned long long)result.audio_hash,
            (unsigned long long)result.state_hash);
    }
    lib_release(rom);
    if (status != LIB_STATUS_OK)
        lib_c_fprintf(lib_c_stderr, "performance probe rejected: status=%d\n", (int)status);
    return status == LIB_STATUS_OK ? 0 : 1;
}
