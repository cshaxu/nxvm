#include "lib/types/test_interface.h"
#include "display_interface.h"
#include "../console/display_interface.h"

#define base_sync_mutex_create test_display_create_mutex
#define base_sync_mutex_destroy test_display_destroy_mutex
#include "lib/console-broker/console.c"
#undef base_sync_mutex_create
#undef base_sync_mutex_destroy

static void check_frame_extent(lib_i16 columns, lib_i16 rows, lib_i32 scrolled)
{
    console_broker *broker = LIB_NULL;
    lib_console *cooked, *raw;
    lib_console_cell cells[80u * 25u] = {0};
    lib_console_text_frame frame = {.stride=80u, .capacity=80u*25u,
        .cells = cells};
    lib_test_assert(lib_console_create(&cooked) == 0);
    lib_test_assert(lib_console_create(&raw) == 0);
    test_display_prepare(columns, rows, scrolled);
    lib_test_assert(console_broker_create(cooked, LIB_CONSOLE_COOKED_LINES, &broker) == 0);
    test_display_origin(broker->backend);
    lib_test_assert(lib_console_write_text(cooked, "cooked", 6u) == LIB_STATUS_OK);
    test_display_save(DISPLAY_BEFORE);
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
        lib_status status = console_broker_replace(broker, cooked, raw, LIB_CONSOLE_RAW_EVENTS);
        lib_test_assert(status == LIB_STATUS_OK);
        test_display_repair(broker->backend, &frame, round, !scrolled && rows == 13);
        lib_test_assert(lib_console_write_text_frame(raw, &frame) == 0);
        lib_test_assert(lib_console_write_text_frame(raw, &frame) == 0);
        test_display_check_frame(broker->backend, &frame);
        lib_test_assert(console_broker_replace(broker, raw, cooked, LIB_CONSOLE_COOKED_LINES) == 0);
        test_display_expect(DISPLAY_BEFORE);
        test_display_check_extent(broker->backend, columns, rows, round);
    }
    lib_test_assert(console_broker_destroy(broker) == 0);
    lib_console_release(raw); lib_console_release(cooked);
}

console_broker *test_display_monitor(lib_console *cooked)
{
    console_broker *broker;
    test_display_prepare(30, 30, 0);
    lib_test_assert(console_broker_create(cooked, LIB_CONSOLE_COOKED_LINES,
        &broker) == LIB_STATUS_OK);
    test_display_origin(broker->backend);
    lib_test_assert(lib_console_write_text(cooked, "monitor", 7u) == LIB_STATUS_OK);
    test_display_save(DISPLAY_BEFORE);
    test_display_arm();
    return broker;
}

void test_display_frame(console_broker *broker)
{
    test_display_read(broker->backend);
}

void test_display_restored(void)
{
    test_display_expect(DISPLAY_BEFORE);
}

void test_display_key(console_broker *broker, lib_u16 unit)
{
    test_display_submit(broker->backend, unit);
}

static void check_handoff(console_broker *broker, lib_console *old, lib_console *next,
    lib_console_mode mode)
{
    test_display_begin_input(broker->backend, old);
    lib_test_assert(console_broker_replace(broker, old, next, mode) == LIB_STATUS_OK);
    test_display_end_input(broker->backend, old);
}

void test_display_setup(void)
{
    console_broker *broker;
    lib_console *cooked, *raw, *other;
    lib_console_cell cells[80u * 50u] = {0};
    lib_console_text_frame frame = {.stride=80u, .capacity=80u*50u,
        .cells = cells};
    test_display_open();
    lib_test_assert(lib_console_create(&cooked) == 0);
    for (display_probe.fail_mutex = 1; display_probe.fail_mutex <= 2; ++display_probe.fail_mutex) {
        console_broker *failed = LIB_NULL;
        lib_u32 handles_before = test_display_handle_count();
        display_probe.mutex_creates = 0;
        lib_test_assert(console_broker_create(cooked, LIB_CONSOLE_COOKED_LINES,
            &failed) == LIB_STATUS_NO_MEMORY);
        lib_test_assert(failed == LIB_NULL && display_probe.live_mutexes == 0);
        lib_test_assert(handles_before == test_display_handle_count());
    }
    display_probe.fail_mutex = 0;
    lib_test_assert(lib_console_create(&raw) == 0);
    lib_test_assert(lib_console_create(&other) == 0);
    test_display_prepare(120, 60, 0);
    lib_test_assert(console_broker_create(cooked, LIB_CONSOLE_COOKED_LINES, &broker) == 0);
    test_display_history(broker->backend);
    lib_test_assert(lib_console_write_text(cooked, "history\r\nMonitor> start\r\n", 25) == 0);
    test_display_save(DISPLAY_BEFORE);

    /* Allocation failure happens in prepare, before any old reader/display changes. */
    lib_u32 generation = broker->current.generation;
    display_probe.fail_allocate = 1;
    lib_test_assert(console_broker_replace(broker, cooked, raw, LIB_CONSOLE_RAW_EVENTS) == LIB_STATUS_IO_ERROR);
    test_display_expect(DISPLAY_BEFORE);
    lib_test_assert(!broker->broken && broker->current.console == cooked &&
        broker->current.mode == LIB_CONSOLE_COOKED_LINES && broker->current.generation == generation);
    /* Both switch failure and reader failure restore the old display. */
    lib_i32 *const faults[] = {&display_probe.fail_select, &display_probe.fail_reader, &display_probe.fail_query};
    for (lib_size i = 0; i < sizeof(faults) / sizeof(faults[0]); ++i) {
        *faults[i] = 1;
        lib_test_assert(console_broker_replace(broker, cooked, raw, LIB_CONSOLE_RAW_EVENTS) != 0);
        lib_test_assert(*faults[i] == 0);
        test_display_expect(DISPLAY_BEFORE);
        lib_test_assert(!broker->broken && broker->current.console == cooked &&
            broker->current.mode == LIB_CONSOLE_COOKED_LINES && broker->current.generation == generation);
    }
    frame.columns = 80; frame.rows = 25; frame.font_height = 16;
    test_display_fit(&frame);
    frame.cursor_row = frame.rows - 2u; frame.cursor_column = 7;
    frame.cursor_bottom = 15; /* intentionally hidden */
    for (lib_u32 i = 0; i < 80 * 25; ++i) {
        frame.cells[i].character = '#';
        frame.cells[i].attribute = 0x1eu;
    }
    frame.palette[1] = 0x123456;
    for (lib_i32 round = 0; round < 3; ++round) {
        lib_test_assert(console_broker_replace(broker, cooked, raw, LIB_CONSOLE_RAW_EVENTS) == 0);
        generation = broker->current.generation;
        /* Prove saved raw contents before rewriting them. The separate extent
         * tests intentionally resize host geometry and test frame repair. */
        if (round != 0) test_display_expect(DISPLAY_RAW);
        lib_test_assert(lib_console_write_text_frame(raw, &frame) == 0);
        test_display_save(DISPLAY_RAW);
        test_display_check_raw(LIB_TRUE);
        if (round < 2) {
            display_probe.fail_select = round == 0;
            display_probe.fail_restore = round == 1;
            lib_test_assert(console_broker_replace(broker, raw, cooked, LIB_CONSOLE_COOKED_LINES) == LIB_STATUS_IO_ERROR);
            lib_test_assert(!broker->broken && broker->current.console == raw &&
                broker->current.mode == LIB_CONSOLE_RAW_EVENTS && broker->current.generation == generation);
            test_display_expect(DISPLAY_RAW);
        }
        check_handoff(broker, raw, cooked, LIB_CONSOLE_COOKED_LINES);
        test_display_expect(DISPLAY_BEFORE);
    }
    lib_test_assert(lib_console_write_text(cooked, "ok\r\n\r\nMonitor> ", 15) == 0);
    test_display_save(DISPLAY_AFTER);
    test_display_check_stream();
    /* Same-mode binding does not clear text, move the cursor or switch screens. */
    check_handoff(broker, cooked, other, LIB_CONSOLE_COOKED_LINES);
    test_display_expect(DISPLAY_AFTER);
    check_handoff(broker, other, raw, LIB_CONSOLE_RAW_EVENTS);
    lib_test_assert(lib_console_write_text_frame(raw, &frame) == 0);
    check_handoff(broker, raw, other, LIB_CONSOLE_RAW_EVENTS);
    test_display_save(DISPLAY_RAW);
    test_display_check_raw(LIB_FALSE);
    /* The last frame is invalid after handoff, but the raw buffer still
     * owns its previous rectangle. Clear any retained rows and columns. */
    lib_i16 old_columns = (lib_i16)frame.columns, old_rows = (lib_i16)frame.rows;
    frame.columns = frame.rows = 1;
    frame.cursor_column = 0;
    frame.cursor_row = 0;
    lib_test_assert(lib_console_write_text_frame(other, &frame) == 0);
    test_display_save(DISPLAY_RAW);
    test_display_check_clear(old_columns, old_rows);
    /* Closing while raw is active must restore the stream buffer as well. */
    lib_test_assert(console_broker_destroy(broker) == 0);
    test_display_expect(DISPLAY_AFTER);
    /* Initial raw creation has no preceding prepare/replace call. Its failed
     * reader startup must restore the original screen and release ownership. */
    display_probe.fail_reader = 1;
    broker = LIB_NULL;
    lib_test_assert(console_broker_create(raw, LIB_CONSOLE_RAW_EVENTS,
        &broker) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(broker == LIB_NULL);
    test_display_expect(DISPLAY_AFTER);
    lib_test_assert(console_broker_create(raw, LIB_CONSOLE_RAW_EVENTS, &broker) == 0);
    lib_test_assert(console_broker_destroy(broker) == 0);
    test_display_expect(DISPLAY_AFTER);
    lib_console_release(other); lib_console_release(raw); lib_console_release(cooked);
    check_frame_extent(30, 30, 0);
    check_frame_extent(30, 30, 2);
    check_frame_extent(80, 12, 0);
    check_frame_extent(80, 13, 0);
    check_frame_extent(120, 13, 0);
    check_frame_extent(120, 60, 1);
}
