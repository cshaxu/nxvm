#include "video_test.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"


static lib_u8 ibmpc_hardware_test_chips_video_vadp_read_crtc(ibmpc_hardware_chips_video_device *port, lib_u8 index)
{
    ibmpc_hardware_test_chips_video_test_write(port, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX, index);
    return ibmpc_hardware_test_chips_video_test_read(port, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA);
}

static lib_i32 ibmpc_hardware_test_chips_video_vadp_capture(ibmpc_hardware_chips_video_device *vadp, ibmpc_hardware_test_chips_video_test_backing *memory,
    ibmpc_hardware_chips_video_snapshot *snapshot)
{
    lib_memory_set(snapshot, 0, sizeof(*snapshot));
    const ibmpc_hardware_chips_video_memory_reader reader = { ibmpc_hardware_test_chips_video_test_backing_read, memory };

    return ibmpc_hardware_chips_video_capture_snapshot_from(vadp, &reader, snapshot) == LIB_STATUS_OK;
}

lib_i32 main(void)
{
    ibmpc_hardware_chips_video_text_timing timing = { 3u, 2u, 1u };
    ibmpc_hardware_chips_video_snapshot snapshot;
    ibmpc_hardware_test_chips_video_test_backing memory = {0};
    ibmpc_hardware_chips_video_device *vadp = LIB_NULL;
    lib_u8 value;
    lib_u8 initial_status;
    lib_i32 failed = 0;

    lib_memory_set(&memory, 0, sizeof(memory));
    if (ibmpc_hardware_chips_video_create(&vadp) != LIB_STATUS_OK) return 1;
    failed |= ibmpc_hardware_chips_video_configure_text_timing(vadp, &timing) !=
        LIB_STATUS_OK;
    ibmpc_hardware_chips_video_reset(vadp);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x0du);

    initial_status = ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS);
    failed |= initial_status != 0x00u ||
        ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != initial_status;

    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0au, 0xffu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0bu, 0xffu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0cu, 0xffu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0eu, 0xffu);
    failed |= ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x0au) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x0bu) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x0cu) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x0eu) != 0x3fu;

    value = 'P';
    failed |= ibmpc_hardware_test_chips_video_test_backing_write(&memory, 0x000b9000u,
        &value, sizeof(value)) != LIB_STATUS_OK;
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0cu, 0x08u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0du, 0x00u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0eu, 0x08u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0fu, 0x51u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0au, 0x06u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0bu, 0x06u);
    failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) ||
        snapshot.characters[0] != 'P' || !snapshot.cursor_visible ||
        snapshot.cursor_x != 1u || snapshot.cursor_y != 1u ||
        snapshot.cursor_top != 6u || snapshot.cursor_bottom != 6u;

    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0au, 0x26u);
    failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || snapshot.cursor_visible ||
        snapshot.cursor_top != 6u || snapshot.cursor_bottom != 6u;

    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0au, 0x06u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0eu, 0x0fu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0fu, 0xd0u);
    failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || snapshot.cursor_visible ||
        snapshot.cursor_x != 0u || snapshot.cursor_y != 0u;

    value = 'W';
    failed |= ibmpc_hardware_test_chips_video_test_backing_write(&memory, 0x000bbffeu,
        &value, sizeof(value)) != LIB_STATUS_OK;
    value = 'R';
    failed |= ibmpc_hardware_test_chips_video_test_backing_write(&memory, IBMPC_HARDWARE_CHIPS_VIDEO_TEXT_BASE,
        &value, sizeof(value)) != LIB_STATUS_OK;
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0cu, 0x1fu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0du, 0xffu);
    failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) ||
        snapshot.characters[0] != 'W' || snapshot.characters[1] != 'R';

    ibmpc_hardware_chips_video_advance(vadp, 2u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0x00u;
    ibmpc_hardware_chips_video_advance(vadp, 1u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0x01u ||
        ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0x01u;
    ibmpc_hardware_chips_video_advance(vadp, 2u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0x09u;
    ibmpc_hardware_chips_video_advance(vadp, 1u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0x00u;

    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0cu, 0u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0du, 0u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0eu, 0u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0fu, 0u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0bu, 6u);
    {
        lib_u8 mode;
        lib_u8 field;

        for (mode = 0u; mode < 4u; ++mode) {
            ibmpc_hardware_chips_video_reset(vadp);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x0du);
            ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0au, (lib_u8)((mode << 5u) | 6u));
            for (field = 0u; field < 32u; ++field) {
                const lib_bool visible = mode == 0u ||
                    (mode == 2u && field % 16u < 8u) ||
                    (mode == 3u && field < 16u);

                if (field != 0u) ibmpc_hardware_chips_video_advance(vadp, 6u);
                failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) ||
                    snapshot.cursor_visible != visible || snapshot.cursor_top != 6u ||
                    snapshot.cursor_bottom != 6u;
                failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) ||
                    snapshot.cursor_changed || snapshot.buffer_changed;
            }
        }
        /* Reset restores the visible logical phase; full-width elapsed ticks
         * count fields without narrowing. MAX/6 modulo 32 is ten. */
        ibmpc_hardware_chips_video_reset(vadp);
        ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x0du);
        ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0au, 0x46u);
        failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || !snapshot.cursor_visible;
        ibmpc_hardware_chips_video_advance(vadp, LIB_UINT64_MAX);
        failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || snapshot.cursor_visible;
        ibmpc_hardware_chips_video_advance(vadp, 36u);
        failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || !snapshot.cursor_visible;
    }

    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x00u, 0x04u);
    {
        lib_u16 attribute;
        lib_u8 blink;
        lib_u8 field;

        for (attribute = 0u; attribute < 256u; ++attribute) {
            memory.bytes[attribute * 2u] = 'B';
            memory.bytes[attribute * 2u + 1u] = (lib_u8)attribute;
        }
        for (blink = 0u; blink < 2u; ++blink) {
            ibmpc_hardware_chips_video_reset(vadp);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE,
                blink ? 0x2du : 0x0du);
            ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0au, 0x26u);
            for (field = 0u; field < 16u; ++field) {
                if (field != 0u) ibmpc_hardware_chips_video_advance(vadp, 6u);
                failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot);
                for (attribute = 0u; attribute < 256u; ++attribute) {
                    lib_u8 colour = (lib_u8)attribute;

                    if (blink) {
                        colour &= 0x7fu;
                        if (attribute >= 128u && field >= 8u)
                            colour = (lib_u8)((attribute & 0x70u) |
                                ((attribute >> 4u) & 7u));
                    }
                    failed |= snapshot.characters[attribute] != 'B' ||
                        snapshot.attributes[attribute] != colour ||
                        memory.bytes[attribute * 2u + 1u] != (lib_u8)attribute;
                }
                failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) ||
                    snapshot.buffer_changed || snapshot.cursor_changed;
            }
        }
        ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x0du);
    }
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x01u, 0x03u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x02u, 0x03u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x03u, 0x11u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x04u, 0xffu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x05u, 0xffu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x06u, 0xffu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x07u, 0xffu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x08u, 0xffu);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x09u, 0xffu);
    failed |= ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x00u) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x01u) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x02u) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x03u) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x04u) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x05u) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x06u) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x07u) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x08u) != 0u ||
        ibmpc_hardware_test_chips_video_vadp_read_crtc(vadp, 0x09u) != 0u;
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x04u, 0x02u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x05u, 0x01u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x06u, 0x02u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x07u, 0x02u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x09u, 0x03u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0cu, 0u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0du, 0u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0eu, 0u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0fu, 0u);
    ibmpc_hardware_chips_video_reset(vadp);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0x01u ||
        !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || snapshot.columns != 3u ||
        snapshot.rows != 2u;
    ibmpc_hardware_chips_video_advance(vadp, 65u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0x00u;
    ibmpc_hardware_chips_video_advance(vadp, 3u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0x01u;
    ibmpc_hardware_chips_video_advance(vadp, 37u);
    failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0x09u;

    /* Programmed MC6845 timing: 5 clocks * (3 rows * 4 rasters + 1) = 65.
     * Test each edge, not a presenter clock or a private counter assignment. */
    ibmpc_hardware_chips_video_reset(vadp);
    ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, 0x0du);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0au, 0x46u);
    ibmpc_hardware_test_chips_video_test_crtc_write(vadp, 0x0bu, 6u);
    ibmpc_hardware_chips_video_advance(vadp, 8u * 65u - 1u);
    failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || !snapshot.cursor_visible;
    ibmpc_hardware_chips_video_advance(vadp, 1u);
    failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || snapshot.cursor_visible ||
        !snapshot.cursor_changed;
    ibmpc_hardware_chips_video_advance(vadp, 8u * 65u - 1u);
    failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || snapshot.cursor_visible ||
        snapshot.cursor_changed;
    ibmpc_hardware_chips_video_advance(vadp, 1u);
    failed |= !ibmpc_hardware_test_chips_video_vadp_capture(vadp, &memory, &snapshot) || !snapshot.cursor_visible ||
        !snapshot.cursor_changed;

    {
        static const lib_u8 modes[] = {0x0du, 0x0cu, 0x0au, 0x1au};
        static const lib_u8 clocks[] = {1u, 2u, 2u, 2u};

        for (lib_size mode = 0u; mode < sizeof(modes); ++mode) {
            const lib_u32 scale = clocks[mode];

            ibmpc_hardware_chips_video_reset(vadp);
            ibmpc_hardware_test_chips_video_test_write(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE, modes[mode]);
            ibmpc_hardware_chips_video_advance(vadp, 65u * scale);
            failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0u;
            ibmpc_hardware_chips_video_advance(vadp, 3u * scale - 1u);
            failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0u;
            ibmpc_hardware_chips_video_advance(vadp, 1u);
            failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 1u;
            ibmpc_hardware_chips_video_advance(vadp, 2u * scale);
            failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 0u;
            ibmpc_hardware_chips_video_advance(vadp, 35u * scale - 1u);
            failed |= (ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) & 8u) != 0u;
            ibmpc_hardware_chips_video_advance(vadp, 1u);
            failed |= ibmpc_hardware_test_chips_video_test_read(vadp, IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS) != 9u;
        }
    }

    ibmpc_hardware_chips_video_destroy(vadp);
    if (failed) return 1;
    lib_c_printf("VADP-TEXT-STATUS:OK\n");
    lib_c_printf("MODEL339-CGA-CLOCK-RECONCILIATION:OK\n");
    lib_c_printf("CGA-LOGICAL-RASTER:OK\n");
    return 0;
}
