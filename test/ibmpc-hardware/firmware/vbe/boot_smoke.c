#include "lib/types/test_interface.h"
#include "x86-core-base/machine/machine_interface.h"
#include "ibmpc-hardware/chips/svga/svga_interface.h"
#include "ibmpc-hardware/firmware/vbe/vbe_interface.h"

typedef struct ibmpc_hardware_test_firmware_vbe_adapter {
    lib_u32 selector, identity;
    ibmpc_hardware_chips_svga_device chip;
} ibmpc_hardware_test_firmware_vbe_adapter;

static lib_status ibmpc_hardware_test_firmware_vbe_read_io(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *out_value)
{
    ibmpc_hardware_test_firmware_vbe_adapter *card = owner;
    (void)tick;
    if (port == 0xcf8) *out_value = card->selector;
    else if (port == 0xc000) *out_value = ibmpc_hardware_chips_svga_read(&card->chip, 0);
    else if (port >= 0xc020) *out_value = ibmpc_hardware_chips_svga_extended_read(&card->chip, port);
    else switch (card->selector) {
        case 0x80002800: *out_value = card->identity; break;
        case 0x80002804: *out_value = 3; break;
        case 0x80002810: *out_value = 0xe0000008; break;
        case 0x80002814: *out_value = 0xc001; break;
        case 0x80002818: *out_value = 0xc021; break;
        default: *out_value = LIB_UINT32_MAX; break;
    }
    return LIB_STATUS_OK;
}

static lib_status ibmpc_hardware_test_firmware_vbe_write_io(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    ibmpc_hardware_test_firmware_vbe_adapter *card = owner;
    if (port == 0xcf8) card->selector = value;
    if (port == 0xc000) ibmpc_hardware_chips_svga_write(&card->chip, 0, bytes, value);
    if (port >= 0xc020) ibmpc_hardware_chips_svga_extended_write(&card->chip, port, bytes, value);
    return LIB_STATUS_OK;
}

static void ibmpc_hardware_test_firmware_vbe_exercise(lib_u32 identity)
{
    /* 77 MiB fits more than 256 indexed pages, with a 128 MiB PCI aperture. */
    static lib_u32 pixels[77u * 1024u * 1024u / 4u];
    ibmpc_hardware_test_firmware_vbe_adapter card = {.identity = identity, .chip = {.bytes = sizeof(pixels), .pixels = pixels}};
    const x86_core_base_machine_executor_config config = {
        .memory_bytes = 0x200000u, .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .fpu_profile = X86_CORE_BASE_FPU_PROFILE_NONE
    };
    const x86_core_base_machine_port_provider io = {ibmpc_hardware_test_firmware_vbe_read_io, ibmpc_hardware_test_firmware_vbe_write_io};
    x86_core_base_machine_context *core;
    lib_test_assert(x86_core_base_machine_neutral_create(&config, &core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_install_port_provider(core, 0xcf8, 0xcff, &io, &card) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_install_port_provider(core, 0xc000, 0xc003, &io, &card) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_install_port_provider(core, 0xc020, 0xc03f, &io, &card) == LIB_STATUS_OK);
    const x86_core_base_machine_memory_alias_config reset = {0xfffffff0u, 0xffff0u, 16};
    lib_test_assert(x86_core_base_machine_install_memory_aliases(core, &reset, 1, LIB_FALSE) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(core) == LIB_STATUS_OK);
    const lib_u8 jump[] = {0xea,0,0x10,0,0};
    const lib_u8 program[] = {
        0xbc,0,0x80,                /* stack at 8000h */
        0x9a,3,0,0,0xc0,           /* call C000:0003 */
        0xbf,0,6,0xb8,0,0x4f,0xcd,0x10,              /* 4F00h at 0600h */
        0xbf,0,7,0xb9,1,1,0xb8,1,0x4f,0xcd,0x10,    /* 4F01h 640x480x8 at 0700h */
        0xbb,1,0x81,0xb8,2,0x4f,0xcd,0x10,           /* preserve, banked */
        0x31,0xdb,0xba,0xcf,4,0xb8,5,0x4f,0xcd,0x10, /* last bank 1231 */
        0xa3,2,5,0x42,0xb8,5,0x4f,0xcd,0x10,0xa3,4,5, /* record AX for 1231 and 1232 */
        0xb8,2,0x4f,0xbb,0x41,0xc1, /* preserve, linear 800x600x32 */
        0xcd,0x10,0xa3,0,5,0xf4     /* INT 10h, record AX, halt */
    };
    lib_u32 vector = 0;
    lib_u16 result = 0;
    lib_test_assert(x86_core_base_machine_memory_write(core, 0xffff0, jump, sizeof(jump)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0xc0000, ibmpc_hardware_firmware_vbe_rom, sizeof(ibmpc_hardware_firmware_vbe_rom)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(core, 0x1000, program, sizeof(program)) == LIB_STATUS_OK);
    const lib_u8 halt = 0xf4;
    if (identity != 0x00101234)
        lib_test_assert(x86_core_base_machine_memory_write(core, 0x1008, &halt, 1) == LIB_STATUS_OK);
    const x86_core_base_machine_run_budget budget = {4096, 0};
    x86_core_base_machine_run_result run;
    lib_test_assert(x86_core_base_machine_run(core, budget, &run) == LIB_STATUS_OK);
    lib_test_assert(run.reason == X86_CORE_BASE_MACHINE_STOP_WAITING_FOR_INTERRUPT);
    lib_test_assert(x86_core_base_machine_memory_read(core, 0x40, &vector, sizeof(vector)) == LIB_STATUS_OK);
    if (identity == 0x00101234) {
        lib_u8 layout[256];
        lib_test_assert((vector >> 16) == 0xc000);
        lib_test_assert(x86_core_base_machine_memory_read(core, 0x612, &result, 2) == LIB_STATUS_OK && result == 1232);
        lib_test_assert(x86_core_base_machine_memory_read(core, 0x700, layout, sizeof(layout)) == LIB_STATUS_OK);
        lib_test_assert(layout[29] == 255 && layout[52] == 255 && layout[53] == 255);
        lib_test_assert(x86_core_base_machine_memory_read(core, 0x502, &result, 2) == LIB_STATUS_OK && result == 0x4f);
        lib_test_assert(x86_core_base_machine_memory_read(core, 0x504, &result, 2) == LIB_STATUS_OK && result == 0x14f);
        lib_test_assert(x86_core_base_machine_memory_read(core, 0x500, &result, 2) == LIB_STATUS_OK && result == 0x4f);
        lib_test_assert(ibmpc_hardware_chips_svga_read(&card.chip, 0) == (32u << 24 | 600u << 12 | 800u));
    } else lib_test_assert(!vector);
    lib_test_assert(x86_core_base_machine_destroy(core) == LIB_STATUS_OK);
}

lib_i32 main(void)
{
    ibmpc_hardware_test_firmware_vbe_exercise(LIB_UINT32_MAX);
    ibmpc_hardware_test_firmware_vbe_exercise(0x00045255);
    ibmpc_hardware_test_firmware_vbe_exercise(0x00101234);
    return 0;
}
