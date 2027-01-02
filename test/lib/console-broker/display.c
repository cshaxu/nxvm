#include "lib/types/file_interface.h"
#include "lib/types/test_interface.h"
#include "display_interface.h"
#include "../console/display_interface.h"

#define lib_base_sync_mutex_create(m) lib_fixtures_test_tracked_create(&lib_console_test_display_probe.mutex, m)
#define lib_base_sync_mutex_destroy(m) lib_fixtures_test_tracked_destroy(&lib_console_test_display_probe.mutex, m)
#include "lib/console-broker/console.c"
#undef lib_base_sync_mutex_create
#undef lib_base_sync_mutex_destroy

static void lib_console_broker_test_check_frame_extent(lib_i16 columns, lib_i16 rows, lib_i32 scrolled)
{
    lib_console_broker *broker = LIB_NULL;
    lib_console *cooked, *raw;
    lib_console_cell cells[80u * 25u] = {0};
    lib_console_text_frame frame = {.stride=80u, .capacity=80u*25u,
        .cells = cells};
    lib_test_assert(lib_console_create(&cooked) == 0);
    lib_test_assert(lib_console_create(&raw) == 0);
    lib_console_test_display_prepare(columns, rows, scrolled);
    lib_test_assert(lib_console_broker_create(cooked, LIB_CONSOLE_COOKED_LINES, &broker) == 0);
    lib_console_test_display_origin(broker->backend);
    lib_test_assert(lib_console_write_text(cooked, "cooked", 6u) == LIB_STATUS_OK);
    lib_console_test_display_save(LIB_CONSOLE_TEST_DISPLAY_BEFORE);
    frame.columns = 80; frame.rows = 25; frame.font_height = 16;
    frame.cursor_column = 7; frame.cursor_row = 8; frame.cursor_visible = LIB_TRUE;
    frame.cursor_bottom = 15;
    for (lib_u32 i=0; i<80u*25u; ++i) {
        frame.cells[i].character=(lib_u32)('A'+i%26u);
        frame.cells[i].attribute=0x1eu;
        frame.cells[i].underline=(lib_u8)(i % 3u == 0u);
    }
    /* Exercise UTF-16 at a viewport edge and the end of a logical row. */
    cells[19] = lib_console_project_cell(0x4e2du, 0x1eu, LIB_FALSE, &cells[20]);
    cells[78] = lib_console_project_cell(0x1f600u, 0x1eu, LIB_FALSE, &cells[79]);
    cells[80] = lib_console_project_cell(0x1f600u, 0x1eu, LIB_FALSE, LIB_NULL);
    for (lib_i32 round = 0; round < 3; ++round) {
        lib_status status = lib_console_broker_replace(broker, cooked, raw, LIB_CONSOLE_RAW_EVENTS);
        lib_test_assert(status == LIB_STATUS_OK);
        lib_console_test_display_repair(broker->backend, &frame, round, !scrolled && rows == 13);
        lib_test_assert(lib_console_write_text_frame(raw, &frame) == 0);
        lib_test_assert(lib_console_write_text_frame(raw, &frame) == 0);
        lib_console_test_display_check_frame(broker->backend, &frame);
        status = lib_console_broker_replace(broker, raw, cooked, LIB_CONSOLE_COOKED_LINES);
        if (status != LIB_STATUS_OK)
            lib_c_fprintf(lib_c_stderr, "raw to cooked %dx%d scrolled=%d round=%d status=%d\n",
                columns, rows, scrolled, round, status);
        lib_test_assert(status == LIB_STATUS_OK);
        lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_BEFORE);
        lib_console_test_display_check_extent(broker->backend, columns, rows, round);
    }
    lib_test_assert(lib_console_broker_destroy(broker) == 0);
    lib_console_release(raw); lib_console_release(cooked);
}

lib_console_broker *lib_console_broker_test_display_monitor(lib_console *cooked)
{
    lib_console_broker *broker;
    /* The integration driver supplies an exclusive hidden console. */
    lib_console_test_display_prepare(30, 30, 0);
    lib_test_assert(lib_console_broker_create(cooked, LIB_CONSOLE_COOKED_LINES,
        &broker) == LIB_STATUS_OK);
    lib_console_test_display_origin(broker->backend);
    lib_test_assert(lib_console_write_text(cooked, "monitor", 7u) == LIB_STATUS_OK);
    lib_console_test_display_save(LIB_CONSOLE_TEST_DISPLAY_BEFORE);
    lib_console_test_display_arm();
    return broker;
}

void lib_console_broker_test_display_frame(lib_console_broker *broker)
{
    lib_console_test_display_read(broker->backend);
}

void lib_console_broker_test_display_restored(void)
{
    lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_BEFORE);
}

void lib_console_broker_test_display_key(lib_console_broker *broker, lib_u16 unit)
{
    lib_console_test_display_submit(broker->backend, unit);
}

static void lib_console_broker_test_check_handoff(lib_console_broker *broker, lib_console *old, lib_console *next,
    lib_console_mode mode)
{
    lib_console_test_display_begin_input(broker->backend, old);
    lib_test_assert(lib_console_broker_replace(broker, old, next, mode) == LIB_STATUS_OK);
    lib_console_test_display_end_input(broker->backend, old);
}

void lib_console_broker_test_display_check(void)
{
    lib_console_broker *broker;
    lib_console *cooked, *raw, *other;
    lib_console_cell cells[80u * 50u] = {0};
    lib_console_text_frame frame = {.stride=80u, .capacity=80u*50u,
        .cells = cells};
    /* The integration driver supplies an exclusive hidden console. */
    lib_test_assert(lib_console_create(&cooked) == 0);
    for (lib_console_test_display_probe.mutex.fail_at = 1; lib_console_test_display_probe.mutex.fail_at <= 2; ++lib_console_test_display_probe.mutex.fail_at) {
        lib_console_broker *failed = LIB_NULL;
        lib_u32 handles_before = lib_console_test_display_handle_count();
        lib_console_test_display_probe.mutex.creates = 0;
        lib_test_assert(lib_console_broker_create(cooked, LIB_CONSOLE_COOKED_LINES,
            &failed) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(failed == LIB_NULL && lib_console_test_display_probe.mutex.live == 0);
        lib_test_assert(handles_before == lib_console_test_display_handle_count());
    }
    lib_console_test_display_probe.mutex.fail_at = 0;
    lib_test_assert(lib_console_create(&raw) == 0);
    lib_test_assert(lib_console_create(&other) == 0);
    lib_console_test_display_prepare(120, 60, 0);
    lib_test_assert(lib_console_broker_create(cooked, LIB_CONSOLE_COOKED_LINES, &broker) == 0);
    lib_console_test_display_history(broker->backend);
    lib_test_assert(lib_console_write_text(cooked, "history\r\nMonitor> start\r\n", 25) == 0);
    lib_console_test_display_save(LIB_CONSOLE_TEST_DISPLAY_BEFORE);

    /* Allocation failure happens in prepare, before any old reader/display changes. */
    lib_u32 generation = broker->current.generation;
    lib_console_test_display_probe.fail_allocate = 1;
    lib_test_assert(lib_console_broker_replace(broker, cooked, raw, LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_IO_ERROR);
    lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_BEFORE);
    lib_test_assert(!broker->broken && broker->current.console == cooked &&
        broker->current.mode == LIB_CONSOLE_COOKED_LINES && broker->current.generation == generation);
    /* Both switch failure and reader failure restore the old display. */
    lib_i32 *const faults[] = {&lib_console_test_display_probe.fail_select, &lib_console_test_display_probe.fail_reader, &lib_console_test_display_probe.fail_query};
    for (lib_size i = 0; i < sizeof(faults) / sizeof(faults[0]); ++i) {
        *faults[i] = 1;
        lib_test_assert(lib_console_broker_replace(broker, cooked, raw, LIB_CONSOLE_RAW_EVENTS) != 0);
        lib_test_assert(*faults[i] == 0);
        lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_BEFORE);
        lib_test_assert(!broker->broken && broker->current.console == cooked &&
            broker->current.mode == LIB_CONSOLE_COOKED_LINES && broker->current.generation == generation);
    }
    frame.columns = 80; frame.rows = 25; frame.font_height = 16;
    lib_console_test_display_fit(&frame);
    frame.cursor_row = frame.rows - 2u; frame.cursor_column = 7;
    frame.cursor_bottom = 15; /* intentionally hidden */
    for (lib_u32 i = 0; i < 80 * 25; ++i) {
        frame.cells[i].character = '#';
        frame.cells[i].attribute = 0x1eu;
    }
    frame.palette[1] = 0x123456;
    for (lib_i32 round = 0; round < 3; ++round) {
        lib_test_assert(lib_console_broker_replace(broker, cooked, raw, LIB_CONSOLE_RAW_EVENTS) == 0);
        generation = broker->current.generation;
        /* Prove saved raw contents before rewriting them. The separate extent
         * tests intentionally resize host geometry and test frame repair. */
        if (round != 0) lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_RAW);
        lib_test_assert(lib_console_write_text_frame(raw, &frame) == 0);
        lib_console_test_display_save(LIB_CONSOLE_TEST_DISPLAY_RAW);
        lib_console_test_display_check_raw(LIB_TRUE);
        if (round < 2) {
            lib_console_test_display_probe.fail_select = round == 0;
            lib_console_test_display_probe.fail_restore = round == 1;
            lib_test_assert(lib_console_broker_replace(broker, raw, cooked, LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
            lib_test_assert(!broker->broken && broker->current.console == raw &&
                broker->current.mode == LIB_CONSOLE_RAW_EVENTS && broker->current.generation == generation);
            lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_RAW);
        }
        lib_console_broker_test_check_handoff(broker, raw, cooked, LIB_CONSOLE_COOKED_LINES);
        lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_BEFORE);
    }
    lib_test_assert(lib_console_write_text(cooked, "ok\r\n\r\nMonitor> ", 15) == 0);
    lib_console_test_display_save(LIB_CONSOLE_TEST_DISPLAY_AFTER);
    lib_console_test_display_check_stream();
    /* Same-mode binding does not clear text, move the cursor or switch screens. */
    lib_console_broker_test_check_handoff(broker, cooked, other, LIB_CONSOLE_COOKED_LINES);
    lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_AFTER);
    lib_console_broker_test_check_handoff(broker, other, raw, LIB_CONSOLE_RAW_EVENTS);
    lib_test_assert(lib_console_write_text_frame(raw, &frame) == 0);
    lib_console_broker_test_check_handoff(broker, raw, other, LIB_CONSOLE_RAW_EVENTS);
    lib_console_test_display_save(LIB_CONSOLE_TEST_DISPLAY_RAW);
    lib_console_test_display_check_raw(LIB_FALSE);
    /* The last frame is invalid after handoff, but the raw buffer still
     * owns its previous rectangle. Clear any retained rows and columns. */
    lib_i16 old_columns = (lib_i16)frame.columns, old_rows = (lib_i16)frame.rows;
    frame.columns = frame.rows = 1;
    frame.cursor_column = 0;
    frame.cursor_row = 0;
    lib_test_assert(lib_console_write_text_frame(other, &frame) == 0);
    lib_console_test_display_save(LIB_CONSOLE_TEST_DISPLAY_RAW);
    lib_console_test_display_check_clear(old_columns, old_rows);
    /* Closing while raw is active must restore the stream buffer as well. */
    lib_test_assert(lib_console_broker_destroy(broker) == 0);
    lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_AFTER);
    /* Initial raw creation has no preceding prepare/replace call. Its failed
     * reader startup must restore the original screen and release ownership. */
    lib_console_test_display_probe.fail_reader = 1;
    broker = LIB_NULL;
    lib_test_assert(lib_console_broker_create(raw, LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(broker == LIB_NULL);
    lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_AFTER);
    lib_test_assert(lib_console_broker_create(raw, LIB_CONSOLE_RAW_EVENTS, &broker) == 0);
    lib_test_assert(lib_console_broker_destroy(broker) == 0);
    lib_console_test_display_expect(LIB_CONSOLE_TEST_DISPLAY_AFTER);
    lib_console_release(other); lib_console_release(raw); lib_console_release(cooked);
    lib_console_broker_test_check_frame_extent(30, 30, 0);
    lib_console_broker_test_check_frame_extent(30, 30, 2);
    lib_console_broker_test_check_frame_extent(80, 12, 0);
    lib_console_broker_test_check_frame_extent(80, 13, 0);
    lib_console_broker_test_check_frame_extent(120, 13, 0);
    lib_console_broker_test_check_frame_extent(120, 60, 1);
}
