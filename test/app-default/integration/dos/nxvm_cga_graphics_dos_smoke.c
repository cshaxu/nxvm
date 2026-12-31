#include "ibmpc-machine/media/media_interface.h"
#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "lib/types/memory_interface.h"
#include <ctype.h>
#include <stdio.h>

#include <windows.h>

#include "ibmpc-hardware/board-base/machine_board_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define APP_DEFAULT_TEST_INTEGRATION_DOS_CGA_DOS_BOOT_BUDGET 6000000u
#define APP_DEFAULT_TEST_INTEGRATION_DOS_CGA_DOS_RUN_BUDGET 400000u

static lib_i32 app_default_test_integration_dos_cga_dos_fat12_get(const lib_u8 *fat, lib_u16 cluster)
{
    lib_u32 offset = cluster + cluster / 2u;
    lib_u16 value = (lib_u16)(fat[offset] | ((lib_u16)fat[offset + 1u] << 8));

    return (cluster & 1u) != 0u ? value >> 4 : value & 0x0fffu;
}

static void app_default_test_integration_dos_cga_dos_fat12_set(lib_u8 *fat, lib_u16 cluster, lib_u16 value)
{
    lib_u32 offset = cluster + cluster / 2u;
    lib_u16 pair = (lib_u16)(fat[offset] | ((lib_u16)fat[offset + 1u] << 8));

    if ((cluster & 1u) != 0u) pair = (lib_u16)((pair & 0x000fu) | (value << 4));
    else pair = (lib_u16)((pair & 0xf000u) | value);
    fat[offset] = (lib_u8)pair;
    fat[offset + 1u] = (lib_u8)(pair >> 8);
}

static lib_i32 app_default_test_integration_dos_cga_dos_install_program(lib_u8 *image, DWORD image_size)
{
    static const lib_u8 program[] = {
        0xbau, 0xd8u, 0x03u, 0xb0u, 0x0au, 0xeeu,
        0xbau, 0xd9u, 0x03u, 0xb0u, 0x20u, 0xeeu,
        0xb8u, 0x00u, 0xb8u, 0x8eu, 0xc0u, 0x31u, 0xffu,
        0xb0u, 0x1bu, 0xaau, 0xbfu, 0x00u, 0x20u, 0xb0u,
        0xe4u, 0xaau, 0xb8u, 0x2au, 0x4cu, 0xcdu, 0x21u
    };
    lib_u32 bytes_per_sector;
    lib_u32 sectors_per_cluster;
    lib_u32 reserved_sectors;
    lib_u32 fat_count;
    lib_u32 root_entries;
    lib_u32 sectors_per_fat;
    lib_u32 root_start;
    lib_u32 root_bytes;
    lib_u32 data_start;
    lib_u32 clusters;
    lib_u32 cluster;
    lib_u32 root;
    lib_u8 *entry = LIB_NULL;
    if (image == LIB_NULL || image_size < 512u) return 0;
    bytes_per_sector = image[11u] | ((lib_u32)image[12u] << 8);
    sectors_per_cluster = image[13u];
    reserved_sectors = image[14u] | ((lib_u32)image[15u] << 8);
    fat_count = image[16u];
    root_entries = image[17u] | ((lib_u32)image[18u] << 8);
    sectors_per_fat = image[22u] | ((lib_u32)image[23u] << 8);
    if (bytes_per_sector == 0u || sectors_per_cluster == 0u || fat_count == 0u ||
        sectors_per_fat == 0u) return 0;
    root_start = (reserved_sectors + fat_count * sectors_per_fat) * bytes_per_sector;
    root_bytes = root_entries * 32u;
    data_start = root_start + ((root_bytes + bytes_per_sector - 1u) /
        bytes_per_sector) * bytes_per_sector;
    if (data_start >= image_size || root_start + root_bytes > image_size) return 0;
    for (root = 0u; root < root_entries; ++root) {
        lib_u8 *candidate = image + root_start + root * 32u;
        if (candidate[0] == 0u || candidate[0] == 0xe5u) {
            entry = candidate;
            break;
        }
    }
    if (entry == LIB_NULL) return 0;
    clusters = (image_size - data_start) / (bytes_per_sector * sectors_per_cluster);
    for (cluster = 2u; cluster < clusters + 2u; ++cluster) {
        if (app_default_test_integration_dos_cga_dos_fat12_get(image + reserved_sectors * bytes_per_sector,
                (lib_u16)cluster) == 0) break;
    }
    if (cluster >= clusters + 2u || sizeof(program) >
        bytes_per_sector * sectors_per_cluster) return 0;
    lib_memory_set(entry, 0, 32u);
    lib_memory_copy(entry, "CGAT228 COM", 11u);
    entry[11u] = 0x20u;
    entry[26u] = (lib_u8)cluster;
    entry[27u] = (lib_u8)(cluster >> 8);
    entry[28u] = (lib_u8)sizeof(program);
    entry[29u] = (lib_u8)(sizeof(program) >> 8);
    for (root = 0u; root < fat_count; ++root) {
        app_default_test_integration_dos_cga_dos_fat12_set(image + (reserved_sectors + root * sectors_per_fat) *
            bytes_per_sector, (lib_u16)cluster, 0x0fffu);
    }
    lib_memory_copy(image + data_start + (cluster - 2u) * bytes_per_sector *
        sectors_per_cluster, program, sizeof(program));
    return 1;
}

static lib_status app_default_test_integration_dos_cga_dos_install_on_overlay(ibmpc_machine_test_backend_setup_ini_session *session,
    void *opaque)
{
    lib_u8 *image = LIB_NULL;
    lib_size image_size = 0u;
    lib_i32 installed;

    (void)opaque;
    if (ibmpc_machine_test_backend_setup_ini_session_overlay_read(session, IBMPC_MACHINE_MEDIA_FDD_ID,
            (void **)&image, &image_size) != LIB_STATUS_OK || image_size > MAXDWORD) {
        return LIB_STATUS_INTERNAL_ERROR;
    }
    installed = app_default_test_integration_dos_cga_dos_install_program(image, (DWORD)image_size) &&
        ibmpc_machine_test_backend_setup_ini_session_overlay_write(session, IBMPC_MACHINE_MEDIA_FDD_ID,
            image, image_size) == LIB_STATUS_OK;
    lib_release(image);
    return installed ? LIB_STATUS_OK : LIB_STATUS_INTERNAL_ERROR;
}

static lib_i32 app_default_test_integration_dos_cga_dos_has_prompt(const ibmpc_hardware_chips_video_snapshot *snapshot)
{
    lib_size cell;

    if (snapshot == LIB_NULL || snapshot->kind != IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT) {
        return 0;
    }
    for (cell = 0u; cell + 3u < 80u * 25u; ++cell) {
        if (isalpha(snapshot->characters[cell]) &&
            snapshot->characters[cell + 1u] == ':' &&
            snapshot->characters[cell + 2u] == '\\' &&
            snapshot->characters[cell + 3u] == '>') return 1;
    }
    return 0;
}

static lib_i32 app_default_test_integration_dos_cga_dos_run_until(ibmpc_machine_runtime_instance *session, lib_u32 limit,
    lib_i32 want_graphics)
{
    x86_core_base_machine_run_budget budget = { 128u, 0u };
    x86_core_base_machine_run_result result;
    ibmpc_hardware_chips_video_snapshot snapshot = {0};
    lib_u32 executed = 0u;

    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    while (executed < limit) {
        lib_status capture_status;

        if (x86_core_base_machine_run(view.core, budget, &result) != LIB_STATUS_OK ||
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT) return 0;
        capture_status = ibmpc_hardware_board_base_capture_display_snapshot(view.board, &snapshot);
        if (capture_status != LIB_STATUS_OK && capture_status != LIB_STATUS_UNSUPPORTED) return 0;
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            lib_bool advanced = LIB_FALSE;

            if (ibmpc_machine_test_runtime_support_session_advance_wait(session, &result, &advanced) != LIB_STATUS_OK ||
                !advanced) return 0;
        }
        if (capture_status == LIB_STATUS_OK && !want_graphics && app_default_test_integration_dos_cga_dos_has_prompt(&snapshot)) {
            printf("CGA DOS prompt: instruction budget used=%u\n", executed);
            return 1;
        }
        if (capture_status == LIB_STATUS_OK && want_graphics && snapshot.kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_CGA_320X200X4 &&
            snapshot.pixels[0] == 0u && snapshot.pixels[1] == 1u &&
            snapshot.pixels[2] == 2u && snapshot.pixels[3] == 3u &&
            snapshot.pixels[320u] == 3u && snapshot.pixels[321u] == 2u &&
            snapshot.pixels[322u] == 1u && snapshot.pixels[323u] == 0u) return 1;
        executed += budget.instructions;
    }
    fprintf(stderr, "CGA DOS budget exhausted: stage=%s instructions=%u\n",
        want_graphics ? "program" : "boot", executed);
    if (snapshot.kind == IBMPC_HARDWARE_CHIPS_VIDEO_KIND_TEXT) {
        lib_size cell;
        for (cell = 0u; cell < 2000u; ++cell) {
            fputc(snapshot.characters[cell] ? snapshot.characters[cell] : ' ', stderr);
            if (cell % 80u == 79u) fputc('\n', stderr);
        }
    }
    return 0;
}

lib_i32 main(lib_i32 argc, char **argv)
{
    static const lib_u8 command[] = { 0x21u, 0x34u, 0x1cu, 0x2cu, 0x1eu,
        0x1eu, 0x3eu, 0x5au };
    ibmpc_machine_test_backend_setup_ini_session ini_session;
    ibmpc_machine_runtime_instance *session;
    lib_size index;
    lib_i32 passed = 0;

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open_with_overlay_transform(argv[1], argv[2],
            app_default_test_integration_dos_cga_dos_install_on_overlay, LIB_NULL, &ini_session) != LIB_STATUS_OK) {
        return 77;
    }
    session = ini_session.session;
    if (
        !app_default_test_integration_dos_cga_dos_run_until(session, APP_DEFAULT_TEST_INTEGRATION_DOS_CGA_DOS_BOOT_BUDGET, 0)) goto done;
    for (index = 0u; index < sizeof(command); ++index) {
        if (ibmpc_machine_test_runtime_support_session_receive_key(session,
                command[index]) != LIB_STATUS_OK) goto done;
    }
    passed = app_default_test_integration_dos_cga_dos_run_until(session, APP_DEFAULT_TEST_INTEGRATION_DOS_CGA_DOS_RUN_BUDGET, 1);

done:
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    if (!passed) return 1;
    printf("NXVM:CGA:DOS:OK\n");
    return 0;
}
