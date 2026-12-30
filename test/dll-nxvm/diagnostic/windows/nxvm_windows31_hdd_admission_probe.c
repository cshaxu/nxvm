#include "ibmpc-machine/media/media_interface.h"
#include "../../../ibmpc-machine/runtime/support/session_checks_interface.h"
#include "../../support/profile_interface.h"
#include "ibmpc-machine/runtime/machine_interface.h"
#include "../../../ibmpc-hardware/board-base/support/controller_fixture_interface.h"
#include "lib/types/memory_interface.h"
#include <stdio.h>

#include <windows.h>

#include "x86-core-base/machine/debug_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "test/ibmpc-machine/backend/setup/session_ini_interface.h"

#define DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_FDD_BYTES (1440u * 1024u)
#define DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_BUDGET 500000u
#define DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_MBR 0x1000u
#define DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_VBR 0x1200u
#define DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_RESULT 0x0500u

static lib_u8 dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_fdd[DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_FDD_BYTES];

static lib_i32 dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_build_fdd(lib_u8 **out_bytes, lib_size *out_count)
{
    static const lib_u8 boot_code[] = {
        0x31u, 0xc0u,                         /* xor ax,ax */
        0x8eu, 0xd0u,                         /* mov ss,ax */
        0xbcu, 0x00u, 0x7cu,                  /* mov sp,7c00h */
        0x8eu, 0xd8u,                         /* mov ds,ax */
        0x8eu, 0xc0u,                         /* mov es,ax */
        0xfcu,                                 /* cld */
        0xb4u, 0x08u, 0xb2u, 0x80u, 0xcdu, 0x13u, /* AH=08, DL=80 */
        0xa3u, 0x00u, 0x05u,                  /* [0500]=AX */
        0x89u, 0x0eu, 0x02u, 0x05u,            /* [0502]=CX */
        0x89u, 0x16u, 0x04u, 0x05u,            /* [0504]=DX */
        0x9cu, 0x58u, 0xa3u, 0x06u, 0x05u,      /* [0506]=FLAGS */
        0xb8u, 0x00u, 0x01u, 0x8eu, 0xc0u,    /* ES=0100, retain DS=0 */
        0xb8u, 0x01u, 0x02u,                  /* AH=02, AL=01 */
        0x31u, 0xdbu,                         /* BX=0000 (ES:BX=1000) */
        0xb9u, 0x01u, 0x00u,                  /* CHS 0/0/1 */
        0xbau, 0x80u, 0x00u,                  /* DH=0, DL=80 */
        0xcdu, 0x13u,
        0xa3u, 0x08u, 0x05u,                  /* [0508]=AX */
        0x9cu, 0x58u, 0xa3u, 0x0au, 0x05u,      /* [050A]=FLAGS */
        0xa1u, 0x00u, 0x10u,                  /* AX=[MBR+0] */
        0xa3u, 0x14u, 0x05u,                  /* [0514]=AX */
        0xa1u, 0x02u, 0x10u,                  /* AX=[MBR+2] */
        0xa3u, 0x16u, 0x05u,                  /* [0516]=AX */
        0x8au, 0x36u, 0xbfu, 0x11u,            /* DH=[MBR+1BF] */
        0x8au, 0x0eu, 0xc0u, 0x11u,            /* CL=[MBR+1C0] */
        0x8au, 0x2eu, 0xc1u, 0x11u,            /* CH=[MBR+1C1] */
        0xb2u, 0x80u,                         /* DL=80 */
        0xb8u, 0x20u, 0x01u, 0x8eu, 0xc0u,    /* ES=0120 (VBR=1200) */
        0xb8u, 0x01u, 0x02u,                  /* AH=02, AL=01 */
        0x31u, 0xdbu,                         /* BX=0000 */
        0xcdu, 0x13u,
        0xa3u, 0x0cu, 0x05u,                  /* [050C]=AX */
        0x9cu, 0x58u, 0xa3u, 0x0eu, 0x05u,      /* [050E]=FLAGS */
        0xc7u, 0x06u, 0x10u, 0x05u, 0x5au, 0xa5u, /* [0510]=A55A */
        0xf4u, 0xebu, 0xfeu                   /* hlt; jmp $ */
    };
    if (out_bytes == LIB_NULL || out_count == LIB_NULL) return 0;
    lib_memory_set(dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_fdd, 0, sizeof(dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_fdd));
    lib_memory_copy(dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_fdd, boot_code, sizeof(boot_code));
    dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_fdd[510u] = 0x55u;
    dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_fdd[511u] = 0xaau;
    *out_bytes = dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_fdd;
    *out_count = sizeof(dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_fdd);
    return 1;
}

static lib_status dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_install_boot_overlay(
    ibmpc_machine_test_backend_setup_ini_session *ini_session, void *opaque)
{
    lib_u8 *bytes;
    lib_size count;

    (void)opaque;
    return ini_session != LIB_NULL && dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_build_fdd(&bytes, &count) &&
        ibmpc_machine_test_backend_setup_ini_session_overlay_write(ini_session, IBMPC_MACHINE_MEDIA_FDD_ID,
            bytes, count) == LIB_STATUS_OK ? LIB_STATUS_OK : LIB_STATUS_INTERNAL_ERROR;
}

static lib_u32 dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_lba(const lib_u8 *entry)
{
    return (lib_u32)entry[8] | ((lib_u32)entry[9] << 8u) |
        ((lib_u32)entry[10] << 16u) | ((lib_u32)entry[11] << 24u);
}

lib_i32 main(lib_i32 argc, char **argv)
{
    const x86_core_base_machine_run_budget budget = {1u, 0u};
    ibmpc_machine_test_backend_setup_ini_session ini_session = {0};
    x86_core_base_machine_run_result result = {0};
    x86_core_base_cpu_state cpu = {0};
    ibmpc_machine_runtime_instance *session = LIB_NULL;
    lib_u8 host_mbr[512] = {0};
    lib_u8 host_vbr[512] = {0};
    lib_u8 guest_mbr[512] = {0};
    lib_u8 guest_vbr[512] = {0};
    lib_u8 *hdd_overlay = LIB_NULL;
    lib_size hdd_overlay_count = 0u;
    lib_u16 values[12] = {0};
    lib_u16 int13_vector[2] = {0};
    const lib_u8 *entry = LIB_NULL;
    lib_u32 lba = 0u;
    lib_u32 sectors_per_track = 0u;
    lib_u32 heads = 0u;
    lib_u32 cylinder = 0u;
    lib_u32 head = 0u;
    lib_u32 sector = 0u;
    lib_u32 instruction;
    lib_u8 first_sector_number = 0u;
    lib_u8 first_cylinder_low = 0u;
    lib_u8 first_cylinder_high = 0u;
    lib_u8 first_drive_head = 0u;
    lib_u32 first_command_count = 0u;
    lib_i32 passed = 0;
    lib_size mbr_mismatch = sizeof(guest_mbr);
    lib_size vbr_mismatch = sizeof(guest_vbr);

    if (argc != 3 || ibmpc_machine_test_backend_setup_ini_session_open_with_overlay_transform(argv[1], argv[2],
            dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_install_boot_overlay, LIB_NULL, &ini_session) != LIB_STATUS_OK) {
        return 77;
    }
    session = ini_session.session;
    if (session == LIB_NULL || ibmpc_machine_test_backend_setup_ini_session_overlay_read(&ini_session,
            IBMPC_MACHINE_MEDIA_HDD_ID, (void **)&hdd_overlay, &hdd_overlay_count) !=
            LIB_STATUS_OK || hdd_overlay_count < 1024u * 1024u) goto done;
    lib_memory_copy(host_mbr, hdd_overlay, sizeof(host_mbr));
    entry = host_mbr + 446u;
    lba = dll_nxvm_test_diagnostic_windows_windows31_hdd_admission_probe_lba(entry);
    if (lba == 0u || lba > (MAXDWORD / 512u) || (lib_size)lba * 512u +
            sizeof(host_vbr) > hdd_overlay_count) goto done;
    lib_memory_copy(host_vbr, hdd_overlay + (lib_size)lba * 512u, sizeof(host_vbr));
    const ibmpc_machine_test_runtime_support_session_view view = ibmpc_machine_test_runtime_support_session_observe(session);
    if (x86_core_base_machine_debug_read_memory(view.core, 0x004cu, int13_vector,
            sizeof(int13_vector)) != LIB_STATUS_OK) goto done;
    for (instruction = 0u; instruction < DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_BUDGET; ++instruction) {
        if (x86_core_base_machine_run(view.core, budget, &result) != LIB_STATUS_OK ||
            result.reason == X86_CORE_BASE_MACHINE_STOP_FAULT || x86_core_base_machine_debug_read_memory(
                view.core, DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_RESULT, values,
                sizeof(values)) != LIB_STATUS_OK) goto done;
        if (result.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT) {
            lib_bool advanced = LIB_FALSE;

            if (ibmpc_machine_test_runtime_support_session_advance_wait(session, &result, &advanced) != LIB_STATUS_OK ||
                !advanced) goto done;
        }
        if (values[10] != 0u && first_command_count == 0u) {
            first_sector_number = ibmpc_hardware_test_board_base_support_hdc_observe(view.board).sector_number;
            first_cylinder_low = ibmpc_hardware_test_board_base_support_hdc_observe(view.board).cylinder_low;
            first_cylinder_high = ibmpc_hardware_test_board_base_support_hdc_observe(view.board).cylinder_high;
            first_drive_head = ibmpc_hardware_test_board_base_support_hdc_observe(view.board).drive_head;
            first_command_count = ibmpc_hardware_test_board_base_support_hdc_observe(view.board).command_count;
        }
        if (values[8] == 0xa55au) break;
    }
    if (values[8] != 0xa55au || x86_core_base_machine_debug_read_memory(view.core,
            DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_MBR, guest_mbr, sizeof(guest_mbr)) != LIB_STATUS_OK ||
        x86_core_base_machine_debug_read_memory(view.core, DLL_NXVM_TEST_DIAGNOSTIC_WINDOWS_WINDOWS31_HDD_ADMISSION_PROBE_VBR,
            guest_vbr, sizeof(guest_vbr)) != LIB_STATUS_OK) goto done;
    sectors_per_track = values[1] & 0x3fu;
    heads = (values[2] >> 8u) + 1u;
    if ((values[3] & 1u) != 0u || sectors_per_track == 0u || heads == 0u) goto done;
    cylinder = lba / (heads * sectors_per_track);
    head = (lba / sectors_per_track) % heads;
    sector = lba % sectors_per_track + 1u;
    while (mbr_mismatch > 0u && guest_mbr[mbr_mismatch - 1u] ==
        host_mbr[mbr_mismatch - 1u]) --mbr_mismatch;
    while (vbr_mismatch > 0u && guest_vbr[vbr_mismatch - 1u] ==
        host_vbr[vbr_mismatch - 1u]) --vbr_mismatch;
    passed = (values[5] & 1u) == 0u && (values[7] & 1u) == 0u &&
        lib_memory_compare(guest_mbr, host_mbr, sizeof(guest_mbr)) == 0 &&
        guest_mbr[510] == 0x55u && guest_mbr[511] == 0xaau &&
        (entry[4] == 1u || entry[4] == 4u || entry[4] == 6u) &&
        cylinder < 1024u && entry[1] == head && entry[2] ==
            (lib_u8)(sector | ((cylinder >> 2u) & 0xc0u)) && entry[3] ==
            (lib_u8)cylinder && lib_memory_compare(guest_vbr, host_vbr,
                sizeof(guest_vbr)) == 0;

done:
    if (session != LIB_NULL) (void)x86_core_base_machine_get_cpu_state(ibmpc_machine_test_runtime_support_session_observe(session).core,
        &cpu);
    if (passed) {
        printf("NXVM:HDD-ADMISSION:OK lba=%u chs=%u/%u/%u spt=%u heads=%u "
            "ata_commands=%u\n", lba, cylinder, head, sector, sectors_per_track,
            heads, ibmpc_hardware_test_board_base_support_hdc_observe(ibmpc_machine_test_runtime_support_session_observe(session).board).command_count);
    } else {
        fprintf(stderr,
            "NXVM:HDD-ADMISSION:FAIL done=%04X ah08=%04X/%04X/%04X/%04X "
            "mbr=%04X/%04X vbr=%04X/%04X lba=%u chs=%u/%u/%u type=%02X "
            "mismatch=%u/%u int13=%04X:%04X external_rom=%04X bx=%04X first=%04X/%04X task=%02X/%02X%02X/%02X reads=%u bytes=%02X%02X%02X%02X/%02X%02X%02X%02X/%02X%02X%02X%02X cpu=%04X:%08X halt=%u reason=%u hdc=%u/%u/%02X reads=%u\n", values[8], values[0], values[1], values[2],
            values[3], values[4], values[5], values[6], values[7], lba, cylinder,
            head, sector, entry == LIB_NULL ? 0u : entry[4], (lib_u32)mbr_mismatch,
            (lib_u32)vbr_mismatch, int13_vector[1], int13_vector[0],
            session == LIB_NULL ? 0u : (lib_u32)(ibmpc_machine_test_runtime_support_session_observe(session).construction->firmware_provider != LIB_NULL), values[9],
            values[10], values[11], first_sector_number,
            first_cylinder_low, first_cylinder_high, first_drive_head, first_command_count,
            guest_mbr[0], guest_mbr[1], guest_mbr[2], guest_mbr[3],
            host_mbr[0], host_mbr[1], host_mbr[2], host_mbr[3], guest_vbr[0], guest_vbr[1],
            guest_vbr[2], guest_vbr[3], cpu.cs, cpu.eip, cpu.halted, (lib_u32)result.reason,
            (lib_u32)(session == LIB_NULL ? 0u : ibmpc_hardware_test_board_base_support_hdc_observe(ibmpc_machine_test_runtime_support_session_observe(session).board).phase),
            (lib_u32)(session == LIB_NULL ? 0u : ibmpc_hardware_test_board_base_support_hdc_observe(ibmpc_machine_test_runtime_support_session_observe(session).board).data_index),
            session == LIB_NULL ? 0u : ibmpc_hardware_test_board_base_support_hdc_observe(ibmpc_machine_test_runtime_support_session_observe(session).board).status,
            session == LIB_NULL ? 0u : ibmpc_hardware_test_board_base_support_hdc_observe(ibmpc_machine_test_runtime_support_session_observe(session).board).command_count);
    }
    lib_release(hdd_overlay);
    ibmpc_machine_test_backend_setup_ini_session_close(&ini_session);
    return passed ? 0 : 1;
}
