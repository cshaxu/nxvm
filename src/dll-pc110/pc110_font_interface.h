#ifndef DLL_PC110_FONT_INTERFACE_H
#define DLL_PC110_FONT_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include "x86-core-base/machine/machine_interface.h"

#define DLL_PC110_FONT_ROM_BYTES (1024u * 1024u)
#define DLL_PC110_FONT_BANK_BYTES (8u * 1024u)
#define DLL_PC110_FONT_BANK_COUNT 128u
#define DLL_PC110_FONT_PORT_START 0x1160u
#define DLL_PC110_FONT_BANK_PORT DLL_PC110_FONT_PORT_START
#define DLL_PC110_FONT_UNUSED_PORT (DLL_PC110_FONT_PORT_START + 1u)
#define DLL_PC110_FONT_SEGMENT_PORT (DLL_PC110_FONT_PORT_START + 2u)
#define DLL_PC110_FONT_ENABLE_PORT (DLL_PC110_FONT_PORT_START + 3u)
#define DLL_PC110_FONT_PORT_END (DLL_PC110_FONT_PORT_START + 4u)
#define DLL_PC110_FONT_SEGMENT 0xdeu
#define DLL_PC110_FONT_PHYSICAL_START 0x000de000u

/* The observed PC110 font device exposes one selected immutable 8 KiB bank
 * through an enableable DE000h aperture. The caller owns `bytes` for the
 * installed machine lifetime. */
typedef struct dll_pc110_font_rom {
    const lib_u8 *bytes;
    lib_u8 bank;
    lib_bool enabled;
} dll_pc110_font_rom;

lib_status dll_pc110_font_rom_create(const lib_u8 *bytes, lib_size byte_count,
    dll_pc110_font_rom *out_font);
lib_status dll_pc110_font_rom_install(x86_core_base_machine_context *machine,
    dll_pc110_font_rom *font);

#endif
