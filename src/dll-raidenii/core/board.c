#include "lib/types/memory_interface.h"
#include "dll-raidenii/core/board_interface.h"
#include "dll-raidenii/core/cop.h"
#include "dll-raidenii/core/sound.h"
#include "dll-raidenii/core/sprite_buffer_interface.h"
#include "dll-raidenii/core/video.h"

struct dll_raidenii_core_board {
    x86_core_base_machine_context *machine;
    dll_raidenii_core_cop *cop;
    dll_raidenii_core_sprite_buffer *sprite_buffer;
    dll_raidenii_core_sound *sound;
    dll_raidenii_core_board_control_failure_observation control_failure;
    dll_raidenii_core_board_provider_failure_observation provider_failure;
    dll_raidenii_core_board_input_observation input_observation;
    dll_raidenii_core_video video;
    lib_u8 *program;
    lib_u8 bank_selected;
    lib_u8 main_interrupt_pending;
    lib_u64 vblank_events;
    lib_u64 sprite_latch_events;
    lib_u8 sound_command[2];
    lib_u8 sound_response[2];
    lib_u8 sprite_protection_upload[0x20u];
    lib_u8 tile_bank_01;
    lib_u16 sprite_protection_offset;
    lib_u16 sprite_protection_source_segment;
    lib_u16 sprite_protection_destination;
    lib_u16 sprite_protection_x;
    lib_u16 sprite_protection_y;
    lib_u16 sprite_protection_max_x;
    lib_u16 sprite_protection_source;
    lib_bool sprite_protection_pending;
    dll_raidenii_core_board_sprite_protection_observation sprite_protection_observation;
    lib_bool sound_command_pending;
    lib_bool sound_response_pending;
    lib_bool sound_interrupt_pending;
    lib_u16 tile_bank_2;
    lib_u16 dip_switches;
    lib_u16 player_inputs;
    lib_u16 system_inputs;
    lib_u8 coin_inputs;
    lib_u8 coin_held;
    lib_u8 coin_frames[2];
};

static lib_status dll_raidenii_core_board_sound_transport_command_get(void *context,
    lib_u8 index, lib_u8 *out_value)
{
    return dll_raidenii_core_board_sound_command_get(context, index, out_value);
}

static lib_status dll_raidenii_core_board_sound_transport_response_is_pending(
    void *context, lib_bool *out_pending)
{
    const dll_raidenii_core_board *board = context;

    if (board == LIB_NULL || out_pending == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_pending = board->sound_response_pending;
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_sound_transport_command_acknowledge(
    void *context)
{
    return dll_raidenii_core_board_sound_command_acknowledge(context);
}

static lib_status dll_raidenii_core_board_sound_transport_interrupt_is_pending(
    void *context, lib_bool *out_pending)
{
    return dll_raidenii_core_board_sound_interrupt_is_pending(context, out_pending);
}

static lib_status dll_raidenii_core_board_sound_transport_interrupt_accept(
    void *context)
{
    return dll_raidenii_core_board_sound_interrupt_acknowledge(context);
}

static lib_status dll_raidenii_core_board_sound_transport_response_set(void *context,
    lib_u8 index, lib_u8 value)
{
    return dll_raidenii_core_board_sound_response_set(context, index, value);
}

static lib_status dll_raidenii_core_board_sound_transport_coin_get(void *context,
    lib_u8 *out_value)
{
    dll_raidenii_core_board *board = context;
    lib_status status = dll_raidenii_core_board_get_coin_inputs(board, out_value);

    if (status == LIB_STATUS_OK) ++board->input_observation.coin_reads;
    return status;
}

enum {
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_HOLE_START = 0x43eu,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_HOLE_BYTES = 2u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_CONSTANT_START = 0x6c4u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_CONSTANT_BYTES = 2u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_OFFSET_START = 0x6c0u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_SOURCE_START = 0x6c2u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_DESTINATION_START = 0x6c6u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES = 2u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_X_START = 0x6d8u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_Y_START = 0x6dau,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_MAX_X_START = 0x6dcu,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_SOURCE_LATCH_START = 0x6deu,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_WINDOW_START = 0x6d8u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_WINDOW_BYTES = 8u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_DESTINATION_OUTPUT_START = 0x762u,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_NOOP_START = 0x6c8u,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_NOOP_BYTES = 2u,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_06CA = 0x6cau,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_0690 = 0x690u,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_0692 = 0x692u,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_0696 = 0x696u,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_069A = 0x69au,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_069C = 0x69cu,
    DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES = 2u,
    DLL_RAIDENII_CORE_TILE_BANK_2_ADDRESS = 0x470u,
    DLL_RAIDENII_CORE_TILE_BANK_2_BYTES = 2u,
    DLL_RAIDENII_CORE_TILE_BANK_01_ADDRESS = 0x6ccu,
    DLL_RAIDENII_CORE_TILE_BANK_01_NOOP_ADDRESS = 0x6cdu,
    DLL_RAIDENII_CORE_SPRITE_FLAGS_START = 0x6ceu,
    DLL_RAIDENII_CORE_SPRITE_FLAGS_BYTES = 2u,
    DLL_RAIDENII_CORE_CRTC_START = 0x600u,
    DLL_RAIDENII_CORE_CRTC_BYTES = DLL_RAIDENII_CORE_VIDEO_CRTC_BYTES,
    DLL_RAIDENII_CORE_CRTC_READABLE_BYTES = DLL_RAIDENII_CORE_VIDEO_CRTC_READABLE_BYTES,
    DLL_RAIDENII_CORE_SPRITE_RAM_START = 0x0c000u,
    DLL_RAIDENII_CORE_SPRITE_LATCH_TRIGGER_START = 0x068eu,
    DLL_RAIDENII_CORE_SPRITE_LATCH_TRIGGER_BYTES = 2u,
    DLL_RAIDENII_CORE_SPRITE_OBJECT_WRITE_START = 0x650u,
    DLL_RAIDENII_CORE_SPRITE_OBJECT_WRITE_BYTES = 0x50u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_UPLOAD_START = 0x6a0u,
    DLL_RAIDENII_CORE_SPRITE_PROTECTION_UPLOAD_BYTES = 0x20u
};

static lib_bool dll_raidenii_core_board_range_contains(lib_u32 first,
    lib_size capacity, lib_u32 physical, lib_uptr bytes)
{
    return bytes != 0u && physical >= first &&
        (lib_u64)physical - first + bytes <= capacity;
}

static lib_bool dll_raidenii_core_board_graphics_images_complete(
    const dll_raidenii_core_board_graphics_images *images)
{
    return images != LIB_NULL && images->characters != LIB_NULL &&
        images->background_1 != LIB_NULL && images->background_2 != LIB_NULL &&
        images->sprites_1 != LIB_NULL && images->sprites_2 != LIB_NULL &&
        images->sprites_3 != LIB_NULL && images->sprites_4 != LIB_NULL;
}

static lib_status dll_raidenii_core_board_bank_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    const dll_raidenii_core_board *board = owner;

    (void)access;
    if (board == LIB_NULL || board->program == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_PROGRAM_WINDOW_START,
        DLL_RAIDENII_CORE_PROGRAM_WINDOW_BYTES, physical, bytes) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_bank_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    const dll_raidenii_core_board *board = owner;
    lib_size offset;
    lib_size source;

    (void)observe_only;
    if (board == LIB_NULL || board->program == LIB_NULL || destination == 0u ||
        !dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_PROGRAM_WINDOW_START,
            DLL_RAIDENII_CORE_PROGRAM_WINDOW_BYTES, physical, bytes)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    offset = (lib_size)((lib_u64)physical - DLL_RAIDENII_CORE_PROGRAM_WINDOW_START);
    source = board->bank_selected ? offset : DLL_RAIDENII_CORE_PROGRAM_WINDOW_BYTES + offset;
    lib_memory_copy((void *)destination, board->program + source, bytes);
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_bank_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    const dll_raidenii_core_board *board = owner;

    if (board == LIB_NULL || source == 0u ||
        !dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_PROGRAM_WINDOW_START,
            DLL_RAIDENII_CORE_PROGRAM_WINDOW_BYTES, physical, bytes)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    /* Decoded program ROM consumes writes without changing its immutable bytes. */
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_select_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return physical == DLL_RAIDENII_CORE_PROGRAM_BANK_SELECT_ADDRESS && bytes == 1u &&
        access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_select_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    (void)owner;
    (void)physical;
    (void)destination;
    (void)bytes;
    (void)observe_only;
    return LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_select_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;

    if (board == LIB_NULL || source == 0u ||
        physical != DLL_RAIDENII_CORE_PROGRAM_BANK_SELECT_ADDRESS || bytes != 1u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    board->bank_selected = (*(const lib_u8 *)source & 0x80u) != 0u ? LIB_TRUE : LIB_FALSE;
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_control_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)physical;
    (void)access;
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    /* Wider mixed accesses must use Core's existing byte-route splitting. */
    return bytes == 1u ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static void dll_raidenii_core_board_control_failure_note(dll_raidenii_core_board *board,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (board == LIB_NULL || board->control_failure.valid) return;
    board->control_failure.valid = LIB_TRUE;
    board->control_failure.physical = physical;
    board->control_failure.bytes = (lib_u8)bytes;
    board->control_failure.access = access;
}

static void dll_raidenii_core_board_provider_failure_note(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access,
    lib_status status)
{
    dll_raidenii_core_board *board = owner;

    (void)physical;
    (void)bytes;
    if (board == LIB_NULL || board->provider_failure.valid) return;
    board->provider_failure.valid = LIB_TRUE;
    board->provider_failure.access = access;
    board->provider_failure.status = status;
}

static lib_status dll_raidenii_core_board_control_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    dll_raidenii_core_board *board = owner;

    dll_raidenii_core_board_control_failure_note(board, physical, bytes,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ);
    (void)destination;
    (void)observe_only;
    return LIB_STATUS_INVALID_STATE;
}

static lib_status dll_raidenii_core_board_control_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;

    dll_raidenii_core_board_control_failure_note(board, physical, bytes,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE);
    (void)source;
    return LIB_STATUS_INVALID_STATE;
}

static lib_bool dll_raidenii_core_board_selected_control_write_noop_contains(
    lib_u32 physical, lib_uptr bytes)
{
    return dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_HOLE_START,
        DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_HOLE_BYTES, physical, bytes) ||
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SPRITE_PROTECTION_CONSTANT_START,
            DLL_RAIDENII_CORE_SPRITE_PROTECTION_CONSTANT_BYTES, physical, bytes) ||
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_NOOP_START,
            DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_NOOP_BYTES, physical, bytes) ||
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_06CA,
            1u, physical, bytes) ||
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_0690,
            DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES, physical, bytes) ||
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_0692,
            DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES, physical, bytes) ||
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_0696,
            DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES, physical, bytes) ||
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_069A,
            DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES, physical, bytes) ||
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_069C,
            DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES, physical, bytes);
}

static lib_bool dll_raidenii_core_board_selected_control_write_noop_overlaps(
    lib_u32 physical, lib_uptr bytes)
{
    for (lib_uptr index = 0u; index < bytes; ++index)
        if (dll_raidenii_core_board_selected_control_write_noop_contains(physical + (lib_u32)index,
                1u)) return LIB_TRUE;
    return LIB_FALSE;
}

static lib_bool dll_raidenii_core_board_selected_control_write_noop_covers(
    lib_u32 physical, lib_uptr bytes)
{
    if (bytes == 0u) return LIB_FALSE;
    for (lib_uptr index = 0u; index < bytes; ++index)
        if (!dll_raidenii_core_board_selected_control_write_noop_contains(physical + (lib_u32)index,
                1u)) return LIB_FALSE;
    return LIB_TRUE;
}

static lib_status dll_raidenii_core_board_selected_control_write_noop_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE &&
        dll_raidenii_core_board_selected_control_write_noop_contains(physical, bytes) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_selected_control_write_noop_write(void *owner,
    lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    if (owner == LIB_NULL || source == 0u ||
        !dll_raidenii_core_board_selected_control_write_noop_contains(physical, bytes)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    /* Selected no-op writes have no state or readback. */
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_sprite_flags_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE &&
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SPRITE_FLAGS_START,
            DLL_RAIDENII_CORE_SPRITE_FLAGS_BYTES, physical, bytes) && bytes == 1u ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

/* L2 Board ownership of the mapped tile-bank-2 register.  Rendering meaning
 * remains a future Video concern; this endpoint only preserves bus state. */
static lib_status dll_raidenii_core_board_tile_bank_2_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_TILE_BANK_2_ADDRESS,
        DLL_RAIDENII_CORE_TILE_BANK_2_BYTES, physical, bytes) &&
        (access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ ||
         access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_tile_bank_2_read(void *owner,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    const dll_raidenii_core_board *board = owner;
    lib_u8 *out = (lib_u8 *)destination;
    lib_size offset;

    (void)observe_only;
    if (board == LIB_NULL || destination == 0u ||
        dll_raidenii_core_board_tile_bank_2_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    offset = (lib_size)(physical - DLL_RAIDENII_CORE_TILE_BANK_2_ADDRESS);
    for (lib_size index = 0u; index < bytes; ++index)
        out[index] = (lib_u8)(board->tile_bank_2 >> ((offset + index) * 8u));
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_tile_bank_2_write(void *owner,
    lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;
    const lib_u8 *in = (const lib_u8 *)source;
    lib_size offset;

    if (board == LIB_NULL || source == 0u ||
        dll_raidenii_core_board_tile_bank_2_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    offset = (lib_size)(physical - DLL_RAIDENII_CORE_TILE_BANK_2_ADDRESS);
    for (lib_size index = 0u; index < bytes; ++index) {
        lib_u16 shift = (lib_u16)((offset + index) * 8u);
        lib_u16 mask = (lib_u16)(0xffu << shift);

        board->tile_bank_2 = (lib_u16)((board->tile_bank_2 & (lib_u16)~mask) |
            ((lib_u16)in[index] << shift));
    }
    return LIB_STATUS_OK;
}

static lib_bool dll_raidenii_core_board_tile_bank_01_overlaps(lib_u32 physical,
    lib_uptr bytes)
{
    return bytes != 0u && physical <= DLL_RAIDENII_CORE_TILE_BANK_01_NOOP_ADDRESS &&
        (lib_u64)physical + bytes >
        DLL_RAIDENII_CORE_TILE_BANK_01_ADDRESS;
}

static lib_bool dll_raidenii_core_board_sprite_protection_window_overlaps(
    lib_u32 physical, lib_uptr bytes)
{
    return bytes != 0u && physical < DLL_RAIDENII_CORE_SPRITE_PROTECTION_WINDOW_START +
        DLL_RAIDENII_CORE_SPRITE_PROTECTION_WINDOW_BYTES && (lib_u64)physical + bytes >
        DLL_RAIDENII_CORE_SPRITE_PROTECTION_WINDOW_START;
}

static lib_status dll_raidenii_core_board_tile_bank_01_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return physical == DLL_RAIDENII_CORE_TILE_BANK_01_ADDRESS && bytes == 1u &&
        access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_tile_bank_01_read(void *owner,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    (void)owner;
    (void)physical;
    (void)destination;
    (void)bytes;
    (void)observe_only;
    return LIB_STATUS_INVALID_STATE;
}

static lib_status dll_raidenii_core_board_tile_bank_01_write(void *owner,
    lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;

    if (board == LIB_NULL || source == 0u ||
        dll_raidenii_core_board_tile_bank_01_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    board->tile_bank_01 = *(const lib_u8 *)source;
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_tile_bank_01_noop_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return physical == DLL_RAIDENII_CORE_TILE_BANK_01_NOOP_ADDRESS && bytes == 1u &&
        access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_tile_bank_01_noop_read(void *owner,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    (void)owner;
    (void)physical;
    (void)destination;
    (void)bytes;
    (void)observe_only;
    return LIB_STATUS_INVALID_STATE;
}

static lib_status dll_raidenii_core_board_tile_bank_01_noop_write(void *owner,
    lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    if (owner == LIB_NULL || source == 0u ||
        dll_raidenii_core_board_tile_bank_01_noop_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_sprite_protection_latch_get(
    dll_raidenii_core_board *board, lib_u32 physical, lib_u16 **out_value,
    lib_bool *out_readable)
{
    lib_u32 first = physical & ~1u;

    if (board == LIB_NULL || out_value == LIB_NULL || out_readable == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    switch (first) {
    case DLL_RAIDENII_CORE_SPRITE_PROTECTION_OFFSET_START:
        *out_value = &board->sprite_protection_offset;
        *out_readable = LIB_TRUE;
        return LIB_STATUS_OK;
    case DLL_RAIDENII_CORE_SPRITE_PROTECTION_SOURCE_START:
        *out_value = &board->sprite_protection_source_segment;
        *out_readable = LIB_TRUE;
        return LIB_STATUS_OK;
    case DLL_RAIDENII_CORE_SPRITE_PROTECTION_DESTINATION_START:
        *out_value = &board->sprite_protection_destination;
        *out_readable = LIB_FALSE;
        return LIB_STATUS_OK;
    case DLL_RAIDENII_CORE_SPRITE_PROTECTION_X_START:
        *out_value = &board->sprite_protection_x;
        *out_readable = LIB_FALSE;
        return LIB_STATUS_OK;
    case DLL_RAIDENII_CORE_SPRITE_PROTECTION_Y_START:
        *out_value = &board->sprite_protection_y;
        *out_readable = LIB_FALSE;
        return LIB_STATUS_OK;
    case DLL_RAIDENII_CORE_SPRITE_PROTECTION_MAX_X_START:
        *out_value = &board->sprite_protection_max_x;
        *out_readable = LIB_TRUE;
        return LIB_STATUS_OK;
    case DLL_RAIDENII_CORE_SPRITE_PROTECTION_SOURCE_LATCH_START:
        *out_value = &board->sprite_protection_source;
        *out_readable = LIB_FALSE;
        return LIB_STATUS_OK;
    case DLL_RAIDENII_CORE_SPRITE_PROTECTION_DESTINATION_OUTPUT_START:
        *out_value = &board->sprite_protection_destination;
        *out_readable = LIB_TRUE;
        return LIB_STATUS_OK;
    default:
        return LIB_STATUS_UNSUPPORTED;
    }
}

static lib_status dll_raidenii_core_board_sprite_protection_latch_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    dll_raidenii_core_board *board = owner;
    lib_u16 *value;
    lib_bool readable;
    lib_u32 first = physical & ~1u;

    if (board == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    if (dll_raidenii_core_board_sprite_protection_latch_get(board, physical, &value, &readable) !=
            LIB_STATUS_OK ||
        !dll_raidenii_core_board_range_contains(first,
            DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES, physical, bytes) ||
        (first == DLL_RAIDENII_CORE_SPRITE_PROTECTION_DESTINATION_OUTPUT_START &&
         access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) ||
        (access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ && !readable)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    (void)value;
    return access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ ||
        access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_sprite_protection_latch_read(void *owner,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    dll_raidenii_core_board *board = owner;
    lib_u16 *value;
    lib_bool readable;
    lib_u32 first = physical & ~1u;

    (void)observe_only;
    if (destination == 0u ||
        dll_raidenii_core_board_sprite_protection_latch_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK ||
        dll_raidenii_core_board_sprite_protection_latch_get(board, physical, &value, &readable) !=
            LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    for (lib_uptr index = 0u; index < bytes; ++index)
        ((lib_u8 *)destination)[index] = (lib_u8)(*value >> ((physical + index - first) * 8u));
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_sprite_protection_latch_write(void *owner,
    lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;
    lib_u16 *value;
    lib_bool readable;
    lib_u32 first = physical & ~1u;

    if (source == 0u ||
        dll_raidenii_core_board_sprite_protection_latch_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK ||
        dll_raidenii_core_board_sprite_protection_latch_get(board, physical, &value, &readable) !=
            LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    for (lib_uptr index = 0u; index < bytes; ++index) {
        lib_u16 shift = (lib_u16)((physical + index - first) * 8u);
        lib_u16 mask = (lib_u16)(0xffu << shift);

        *value = (lib_u16)((*value & (lib_u16)~mask) |
            ((lib_u16)((const lib_u8 *)source)[index] << shift));
    }
    if (first == DLL_RAIDENII_CORE_SPRITE_PROTECTION_SOURCE_LATCH_START)
        board->sprite_protection_pending = LIB_TRUE;
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_sprite_ram_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)access;
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SPRITE_RAM_START,
        DLL_RAIDENII_CORE_SPRITE_BUFFER_BYTES, physical, bytes) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_sprite_ram_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    const dll_raidenii_core_board *board = owner;

    (void)observe_only;
    if (board == LIB_NULL || destination == 0u ||
        dll_raidenii_core_board_sprite_ram_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    return dll_raidenii_core_sprite_buffer_read(board->sprite_buffer,
        (lib_size)(physical - DLL_RAIDENII_CORE_SPRITE_RAM_START), (void *)destination, bytes);
}

static lib_status dll_raidenii_core_board_sprite_ram_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;

    if (board == LIB_NULL || source == 0u ||
        dll_raidenii_core_board_sprite_ram_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    return dll_raidenii_core_sprite_buffer_write(board->sprite_buffer,
        (lib_size)(physical - DLL_RAIDENII_CORE_SPRITE_RAM_START), (const void *)source, bytes);
}

static lib_status dll_raidenii_core_board_sprite_latch_trigger_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)access;
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SPRITE_LATCH_TRIGGER_START,
        DLL_RAIDENII_CORE_SPRITE_LATCH_TRIGGER_BYTES, physical, bytes) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_sprite_latch_trigger_read(void *owner,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    (void)owner;
    (void)physical;
    (void)destination;
    (void)bytes;
    (void)observe_only;
    return LIB_STATUS_INVALID_STATE;
}

static lib_status dll_raidenii_core_board_sprite_latch_trigger_write(void *owner,
    lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;
    lib_status status;

    if (board == LIB_NULL || source == 0u ||
        dll_raidenii_core_board_sprite_latch_trigger_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    status = dll_raidenii_core_sprite_buffer_latch(board->sprite_buffer);

    if (status == LIB_STATUS_OK) ++board->sprite_latch_events;
    return status;
}

/* L2 object ownership at the exact selected-set write. No object register
 * meaning, readback or frame effect is established yet. */
static lib_status dll_raidenii_core_board_sprite_object_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SPRITE_OBJECT_WRITE_START,
        DLL_RAIDENII_CORE_SPRITE_OBJECT_WRITE_BYTES, physical, bytes) &&
        !dll_raidenii_core_board_selected_control_write_noop_covers(physical, bytes) &&
        !dll_raidenii_core_board_tile_bank_01_overlaps(physical, bytes) &&
        !dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SPRITE_LATCH_TRIGGER_START,
            DLL_RAIDENII_CORE_SPRITE_LATCH_TRIGGER_BYTES, physical, bytes) &&
        !dll_raidenii_core_board_sprite_protection_window_overlaps(physical, bytes) &&
        (access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ ||
         access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) ? LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_sprite_object_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    if (owner == LIB_NULL || destination == 0u ||
        dll_raidenii_core_board_sprite_object_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    (void)observe_only;
    return LIB_STATUS_INVALID_STATE;
}

static lib_status dll_raidenii_core_board_sprite_object_write(void *owner,
    lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    if (owner == LIB_NULL || source == 0u ||
        dll_raidenii_core_board_sprite_object_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    return dll_raidenii_core_board_selected_control_write_noop_overlaps(physical, bytes) ?
        LIB_STATUS_INVALID_STATE : LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_sprite_flags_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    (void)owner;
    (void)physical;
    (void)destination;
    (void)bytes;
    (void)observe_only;
    return LIB_STATUS_INVALID_STATE;
}

static lib_status dll_raidenii_core_board_sprite_flags_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;

    if (board == LIB_NULL || source == 0u || bytes != 1u ||
        !dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SPRITE_FLAGS_START,
            DLL_RAIDENII_CORE_SPRITE_FLAGS_BYTES, physical, bytes)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    return dll_raidenii_core_video_sprite_flags_write(&board->video,
        (lib_u8)(physical - DLL_RAIDENII_CORE_SPRITE_FLAGS_START), *(const lib_u8 *)source);
}

static lib_status dll_raidenii_core_board_crtc_query(void *owner, lib_u32 physical,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    if (!dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_CRTC_START,
            DLL_RAIDENII_CORE_CRTC_BYTES, physical, bytes)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    if (access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE &&
        !dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_CRTC_START,
            DLL_RAIDENII_CORE_CRTC_READABLE_BYTES, physical, bytes)) {
        return LIB_STATUS_UNSUPPORTED;
    }
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_crtc_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    const dll_raidenii_core_board *board = owner;

    (void)observe_only;
    if (board == LIB_NULL || destination == 0u ||
        dll_raidenii_core_board_crtc_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    for (lib_uptr index = 0u; index < bytes; ++index) {
        lib_status status = dll_raidenii_core_video_crtc_read(&board->video,
            (lib_u8)(physical + index - DLL_RAIDENII_CORE_CRTC_START),
            (lib_u8 *)destination + index);

        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_crtc_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;

    if (board == LIB_NULL || source == 0u ||
        dll_raidenii_core_board_crtc_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    for (lib_uptr index = 0u; index < bytes; ++index) {
        lib_status status = dll_raidenii_core_video_crtc_write(&board->video,
            (lib_u8)(physical + index - DLL_RAIDENII_CORE_CRTC_START),
            ((const lib_u8 *)source)[index]);

        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_sprite_protection_upload_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (owner == LIB_NULL) return LIB_STATUS_INTERNAL_ERROR;
    return access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE &&
        dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SPRITE_PROTECTION_UPLOAD_START,
            DLL_RAIDENII_CORE_SPRITE_PROTECTION_UPLOAD_BYTES, physical, bytes) ?
        LIB_STATUS_OK : LIB_STATUS_UNSUPPORTED;
}

static lib_status dll_raidenii_core_board_sprite_protection_upload_read(void *owner,
    lib_u32 physical, lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    (void)owner;
    (void)physical;
    (void)destination;
    (void)bytes;
    (void)observe_only;
    return LIB_STATUS_INVALID_STATE;
}

static lib_status dll_raidenii_core_board_sprite_protection_upload_write(void *owner,
    lib_u32 physical, lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;

    if (board == LIB_NULL || source == 0u ||
        !dll_raidenii_core_board_range_contains(DLL_RAIDENII_CORE_SPRITE_PROTECTION_UPLOAD_START,
            DLL_RAIDENII_CORE_SPRITE_PROTECTION_UPLOAD_BYTES, physical, bytes)) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    lib_memory_copy(board->sprite_protection_upload +
        physical - DLL_RAIDENII_CORE_SPRITE_PROTECTION_UPLOAD_START, (const void *)source, bytes);
    return LIB_STATUS_OK;
}

static lib_bool dll_raidenii_core_board_interrupt_pending(void *owner)
{
    const dll_raidenii_core_board *board = owner;

    return board != LIB_NULL && board->main_interrupt_pending;
}

static lib_status dll_raidenii_core_board_sprite_protection_word(
    dll_raidenii_core_board *board, lib_u32 physical,
    x86_core_base_machine_memory_access access, lib_u16 *in_out_value)
{
    return x86_core_base_machine_dma_memory_cycle(board->machine, physical, 2u, 0u,
        access, in_out_value, LIB_NULL, LIB_NULL, board);
}

static lib_status dll_raidenii_core_board_sprite_protection_service(
    dll_raidenii_core_board *board)
{
    lib_u32 source;
    lib_u16 source_flags = 0u;
    lib_u16 head_1 = 0u;
    lib_u16 head_2 = 0u;
    lib_u16 source_x = 0u;
    lib_u16 source_y = 0u;
    lib_i32 width;
    lib_i32 height;
    lib_i32 left;
    lib_i32 top;
    lib_bool visible;
    lib_status status;

    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    source = ((lib_u32)board->sprite_protection_source_segment << 4u) +
        board->sprite_protection_source;
    if (source > LIB_UINT32_MAX - 10u ||
        source > LIB_UINT32_MAX - board->sprite_protection_offset - 2u) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    ++board->sprite_protection_observation.services;
    status = dll_raidenii_core_board_sprite_protection_word(board, source,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &source_flags);
    if (status == LIB_STATUS_OK) {
        status = dll_raidenii_core_board_sprite_protection_word(board,
            source + board->sprite_protection_offset,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &head_1);
    }
    if (status == LIB_STATUS_OK) {
        status = dll_raidenii_core_board_sprite_protection_word(board,
            source + board->sprite_protection_offset + 2u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &head_2);
    }
    if (status == LIB_STATUS_OK) {
        status = dll_raidenii_core_board_sprite_protection_word(board, source + 6u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &source_y);
    }
    if (status == LIB_STATUS_OK) {
        status = dll_raidenii_core_board_sprite_protection_word(board, source + 10u,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ, &source_x);
    }
    if (status != LIB_STATUS_OK) return status;

    width = ((head_1 >> 8u & 7u) + 1u) << 4u;
    height = ((head_1 >> 12u & 7u) + 1u) << 4u;
    left = (lib_i16)source_x - (lib_i16)board->sprite_protection_x - width / 2;
    top = (lib_i16)source_y - (lib_i16)board->sprite_protection_y - height / 2;
    visible = left > -width && left < (lib_i32)board->sprite_protection_max_x + width &&
        top > -height && top < 256 + height;
    source_flags = (lib_u16)((source_flags & (lib_u16)~1u) | (visible ? 1u : 0u));
    status = dll_raidenii_core_board_sprite_protection_word(board, source,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &source_flags);
    if (status != LIB_STATUS_OK) return status;
    if (!visible) {
        ++board->sprite_protection_observation.rejected;
        return LIB_STATUS_OK;
    }

    status = dll_raidenii_core_board_sprite_protection_word(board,
        board->sprite_protection_destination, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &head_1);
    if (status == LIB_STATUS_OK) {
        status = dll_raidenii_core_board_sprite_protection_word(board,
            (lib_u16)(board->sprite_protection_destination + 2u),
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &head_2);
    }
    if (status == LIB_STATUS_OK) {
        lib_u16 value = (lib_u16)left;

        status = dll_raidenii_core_board_sprite_protection_word(board,
            (lib_u16)(board->sprite_protection_destination + 4u),
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &value);
    }
    if (status == LIB_STATUS_OK) {
        lib_u16 value = (lib_u16)top;

        status = dll_raidenii_core_board_sprite_protection_word(board,
            (lib_u16)(board->sprite_protection_destination + 6u),
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE, &value);
    }
    if (status == LIB_STATUS_OK) {
        board->sprite_protection_destination =
            (lib_u16)(board->sprite_protection_destination + 8u);
        ++board->sprite_protection_observation.accepted;
    }
    return status;
}

static void dll_raidenii_core_board_deadline(void *owner, lib_u64 now,
    x86_core_base_machine_attachment_deadline_observation *out_observation)
{
    const dll_raidenii_core_board *board = owner;

    (void)now;
    out_observation->source_ticks = dll_raidenii_core_video_ticks_until_vblank(&board->video);
}

static void dll_raidenii_core_board_advance(void *owner, lib_u64 ticks, lib_u64 due_tick)
{
    dll_raidenii_core_board *board = owner;
    lib_status status;

    (void)due_tick;
    if (board->sprite_protection_pending) {
        board->sprite_protection_pending = LIB_FALSE;
        status = dll_raidenii_core_board_sprite_protection_service(board);
        if (status != LIB_STATUS_OK) {
            (void)x86_core_base_machine_report_fault(board->machine, (lib_u32)status);
            return;
        }
    }
    status = dll_raidenii_core_sound_advance(board->sound, ticks);
    if (status != LIB_STATUS_OK) {
        (void)x86_core_base_machine_report_fault(board->machine, (lib_u32)status);
        return;
    }
    if (dll_raidenii_core_video_advance(&board->video, ticks)) {
        board->main_interrupt_pending = LIB_TRUE;
        ++board->vblank_events;
        for (lib_u8 index = 0u; index < 2u; ++index) {
            if (board->coin_frames[index] != 0u && --board->coin_frames[index] == 0u)
                board->coin_inputs |= (lib_u8)(1u << index);
        }
    }
    status = dll_raidenii_core_cop_advance(board->cop);

    if (status != LIB_STATUS_OK) {
        (void)x86_core_base_machine_report_fault(board->machine, (lib_u32)status);
    }
}

static lib_u8 dll_raidenii_core_board_interrupt_acknowledge(void *owner)
{
    dll_raidenii_core_board *board = owner;

    if (board != LIB_NULL) board->main_interrupt_pending = LIB_FALSE;
    return DLL_RAIDENII_CORE_MAIN_INTERRUPT_VECTOR;
}

static lib_status dll_raidenii_core_board_input_value(const dll_raidenii_core_board *board,
    lib_u32 physical, lib_u16 *out_value)
{
    if (board == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    switch (physical) {
    case DLL_RAIDENII_CORE_DIP_SWITCHES_ADDRESS:
        *out_value = board->dip_switches;
        return LIB_STATUS_OK;
    case DLL_RAIDENII_CORE_PLAYER_INPUTS_ADDRESS:
        *out_value = board->player_inputs;
        return LIB_STATUS_OK;
    case DLL_RAIDENII_CORE_SYSTEM_INPUTS_ADDRESS:
        *out_value = board->system_inputs;
        return LIB_STATUS_OK;
    default:
        return LIB_STATUS_UNSUPPORTED;
    }
}

static lib_status dll_raidenii_core_board_input_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    lib_u16 value;
    lib_u32 first = physical & ~1u;

    (void)access;
    if (bytes == 0u || bytes > 2u || physical + bytes > first + 2u)
        return LIB_STATUS_UNSUPPORTED;
    return dll_raidenii_core_board_input_value(owner, first, &value);
}

static void dll_raidenii_core_board_input_read_note(dll_raidenii_core_board *board,
    lib_u32 physical)
{
    switch (physical & ~1u) {
    case DLL_RAIDENII_CORE_DIP_SWITCHES_ADDRESS: ++board->input_observation.dip_reads; break;
    case DLL_RAIDENII_CORE_PLAYER_INPUTS_ADDRESS: ++board->input_observation.player_reads; break;
    case DLL_RAIDENII_CORE_SYSTEM_INPUTS_ADDRESS: ++board->input_observation.system_reads; break;
    }
}

static lib_status dll_raidenii_core_board_input_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    dll_raidenii_core_board *board = owner;
    lib_u16 value;
    lib_u32 first = physical & ~1u;
    lib_status status;

    (void)observe_only;
    if (destination == 0u || bytes == 0u || bytes > 2u || physical + bytes > first + 2u)
        return LIB_STATUS_INVALID_ARGUMENT;
    status = dll_raidenii_core_board_input_value(owner, first, &value);
    if (status != LIB_STATUS_OK) return status;
    if (!observe_only) dll_raidenii_core_board_input_read_note(board, physical);
    for (lib_uptr index = 0u; index < bytes; ++index)
        ((lib_u8 *)destination)[index] = (lib_u8)(value >> ((physical + index - first) * 8u));
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_input_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    (void)source;
    return dll_raidenii_core_board_input_query(owner, physical, bytes,
        X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE);
}

static lib_status dll_raidenii_core_board_sound_query(void *owner,
    lib_u32 physical, lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    (void)owner;
    (void)access;
    if (bytes == 0u || bytes > 2u || physical < DLL_RAIDENII_CORE_SOUND_START ||
        physical >= DLL_RAIDENII_CORE_SOUND_START + DLL_RAIDENII_CORE_SOUND_BYTES ||
        physical + bytes > DLL_RAIDENII_CORE_SOUND_START + DLL_RAIDENII_CORE_SOUND_BYTES)
        return LIB_STATUS_UNSUPPORTED;
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_sound_read(void *owner, lib_u32 physical,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    const dll_raidenii_core_board *board = owner;

    (void)observe_only;
    if (board == LIB_NULL || destination == 0u ||
        dll_raidenii_core_board_sound_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ) != LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_uptr index = 0u; index < bytes; ++index) {
        /* A1 mirrors the low lane; each latch occupies four physical bytes. */
        lib_u8 offset = (lib_u8)((physical + index - DLL_RAIDENII_CORE_SOUND_START) >> 2u);
        lib_u8 value = 0u;

        if (((physical + index) & 1u) == 0u) {
            value = 0xffu;
            if (offset == 2u || offset == 3u) value = board->sound_response[offset - 2u];
            else if (offset == 5u) value = board->sound_command_pending ? 1u : 0u;
        }
        ((lib_u8 *)destination)[index] = value;
    }
    return LIB_STATUS_OK;
}

static lib_status dll_raidenii_core_board_sound_write(void *owner, lib_u32 physical,
    lib_uptr source, lib_uptr bytes)
{
    dll_raidenii_core_board *board = owner;

    if (board == LIB_NULL || source == 0u ||
        dll_raidenii_core_board_sound_query(owner, physical, bytes,
            X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) != LIB_STATUS_OK) return LIB_STATUS_INVALID_ARGUMENT;
    for (lib_uptr index = 0u; index < bytes; ++index) {
        lib_u8 offset = (lib_u8)((physical + index - DLL_RAIDENII_CORE_SOUND_START) >> 2u);

        if (((physical + index) & 1u) == 0u) {
            if (offset < 2u) board->sound_command[offset] = ((const lib_u8 *)source)[index];
            else if (offset == 4u) board->sound_interrupt_pending = LIB_TRUE;
            else if (offset == 2u || offset == 6u) {
                board->sound_command_pending = LIB_TRUE;
                board->sound_response_pending = LIB_FALSE;
            }
        }
    }
    return LIB_STATUS_OK;
}

static void dll_raidenii_core_board_reset(void *owner)
{
    dll_raidenii_core_board *board = owner;

    if (board != LIB_NULL) {
        board->bank_selected = LIB_FALSE;
        board->main_interrupt_pending = LIB_FALSE;
        board->vblank_events = 0u;
        board->sprite_latch_events = 0u;
        board->sound_command[0] = 0u;
        board->sound_command[1] = 0u;
        board->sound_response[0] = 0u;
        board->sound_response[1] = 0u;
        board->tile_bank_01 = 0u;
        board->sprite_protection_offset = 0u;
        board->sprite_protection_source_segment = 0u;
        board->sprite_protection_destination = 0u;
        board->sprite_protection_x = 0u;
        board->sprite_protection_y = 0u;
        board->sprite_protection_max_x = 0u;
        board->sprite_protection_source = 0u;
        board->sprite_protection_pending = LIB_FALSE;
        lib_memory_set(&board->sprite_protection_observation, 0,
            sizeof(board->sprite_protection_observation));
        board->sound_command_pending = LIB_FALSE;
        board->sound_response_pending = LIB_FALSE;
        board->sound_interrupt_pending = LIB_FALSE;
        board->tile_bank_2 = 0u;
        board->dip_switches = 0xffffu;
        board->player_inputs = 0xffffu;
        board->system_inputs = 0xffffu;
        board->coin_inputs = 0xffu;
        board->coin_held = 0u;
        board->coin_frames[0] = 0u;
        board->coin_frames[1] = 0u;
        dll_raidenii_core_sound_reset(board->sound);
        lib_memory_set(board->sprite_protection_upload, 0, sizeof(board->sprite_protection_upload));
        lib_memory_set(&board->control_failure, 0, sizeof(board->control_failure));
        lib_memory_set(&board->provider_failure, 0, sizeof(board->provider_failure));
        lib_memory_set(&board->input_observation, 0, sizeof(board->input_observation));
        dll_raidenii_core_sprite_buffer_reset(board->sprite_buffer);
        dll_raidenii_core_cop_reset(board->cop);
        dll_raidenii_core_video_reset(&board->video);
    }
}

static void dll_raidenii_core_board_finalize(void *owner)
{
    (void)owner;
}

lib_status dll_raidenii_core_board_create(const dll_raidenii_core_board_config *config,
    dll_raidenii_core_board **out_board)
{
    const x86_core_base_machine_executor_config machine_config = {
        .memory_bytes = 0x100000u,
        .cpu_profile = X86_CORE_BASE_CPU_PROFILE_V30,
        .time_axis = {X86_CORE_BASE_MACHINE_TIME_AXIS_MACRO_PROPORTIONAL, 16000000u}
    };
    x86_core_base_machine_attachment attachment = {
        .deadline = dll_raidenii_core_board_deadline,
        .before_internal_advance = dll_raidenii_core_board_advance,
        .interrupt_pending = dll_raidenii_core_board_interrupt_pending,
        .interrupt_acknowledge = dll_raidenii_core_board_interrupt_acknowledge,
        .reset_devices = dll_raidenii_core_board_reset,
        .finalize_devices = dll_raidenii_core_board_finalize
    };
    const x86_core_base_machine_memory_device_callbacks bank_callbacks = {
        dll_raidenii_core_board_bank_read, dll_raidenii_core_board_bank_write,
        dll_raidenii_core_board_bank_query
    };
    const x86_core_base_machine_memory_device_callbacks select_callbacks = {
        dll_raidenii_core_board_select_read, dll_raidenii_core_board_select_write,
        dll_raidenii_core_board_select_query
    };
    const x86_core_base_machine_memory_device_callbacks input_callbacks = {
        dll_raidenii_core_board_input_read, dll_raidenii_core_board_input_write,
        dll_raidenii_core_board_input_query
    };
    const x86_core_base_machine_memory_device_callbacks sound_callbacks = {
        dll_raidenii_core_board_sound_read, dll_raidenii_core_board_sound_write,
        dll_raidenii_core_board_sound_query
    };
    const x86_core_base_machine_memory_device_callbacks selected_control_write_noop_callbacks = {
        dll_raidenii_core_board_control_read, dll_raidenii_core_board_selected_control_write_noop_write,
        dll_raidenii_core_board_selected_control_write_noop_query
    };
    const x86_core_base_machine_memory_device_callbacks sprite_flags_callbacks = {
        dll_raidenii_core_board_sprite_flags_read, dll_raidenii_core_board_sprite_flags_write,
        dll_raidenii_core_board_sprite_flags_query
    };
    const x86_core_base_machine_memory_device_callbacks tile_bank_2_callbacks = {
        dll_raidenii_core_board_tile_bank_2_read, dll_raidenii_core_board_tile_bank_2_write,
        dll_raidenii_core_board_tile_bank_2_query
    };
    const x86_core_base_machine_memory_device_callbacks tile_bank_01_callbacks = {
        dll_raidenii_core_board_tile_bank_01_read, dll_raidenii_core_board_tile_bank_01_write,
        dll_raidenii_core_board_tile_bank_01_query
    };
    const x86_core_base_machine_memory_device_callbacks tile_bank_01_noop_callbacks = {
        dll_raidenii_core_board_tile_bank_01_noop_read,
        dll_raidenii_core_board_tile_bank_01_noop_write,
        dll_raidenii_core_board_tile_bank_01_noop_query
    };
    const x86_core_base_machine_memory_device_callbacks sprite_protection_latch_callbacks = {
        dll_raidenii_core_board_sprite_protection_latch_read,
        dll_raidenii_core_board_sprite_protection_latch_write,
        dll_raidenii_core_board_sprite_protection_latch_query
    };
    const x86_core_base_machine_memory_device_callbacks sprite_object_write_callbacks = {
        dll_raidenii_core_board_sprite_object_read, dll_raidenii_core_board_sprite_object_write,
        dll_raidenii_core_board_sprite_object_query
    };
    const x86_core_base_machine_memory_device_callbacks sprite_ram_callbacks = {
        dll_raidenii_core_board_sprite_ram_read, dll_raidenii_core_board_sprite_ram_write,
        dll_raidenii_core_board_sprite_ram_query
    };
    const x86_core_base_machine_memory_device_callbacks sprite_latch_trigger_callbacks = {
        dll_raidenii_core_board_sprite_latch_trigger_read,
        dll_raidenii_core_board_sprite_latch_trigger_write,
        dll_raidenii_core_board_sprite_latch_trigger_query
    };
    const x86_core_base_machine_memory_device_callbacks crtc_callbacks = {
        dll_raidenii_core_board_crtc_read, dll_raidenii_core_board_crtc_write,
        dll_raidenii_core_board_crtc_query
    };
    const x86_core_base_machine_memory_device_callbacks sprite_protection_upload_callbacks = {
        dll_raidenii_core_board_sprite_protection_upload_read,
        dll_raidenii_core_board_sprite_protection_upload_write,
        dll_raidenii_core_board_sprite_protection_upload_query
    };
    dll_raidenii_core_board *board;
    dll_raidenii_core_sound_config sound_config;
    x86_core_base_machine_memory_device_route routes[33] = {
        {.physical_start = DLL_RAIDENII_CORE_PROGRAM_WINDOW_START,
            .bytes = DLL_RAIDENII_CORE_PROGRAM_WINDOW_BYTES,
            .callbacks = bank_callbacks},
        {.physical_start = DLL_RAIDENII_CORE_PROGRAM_BANK_SELECT_ADDRESS,
            .bytes = 1u, .callbacks = select_callbacks},
        {.physical_start = DLL_RAIDENII_CORE_SOUND_START,
            .bytes = DLL_RAIDENII_CORE_SOUND_BYTES, .callbacks = sound_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_DIP_SWITCHES_ADDRESS,
            .bytes = 2u, .callbacks = input_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_PLAYER_INPUTS_ADDRESS,
            .bytes = 2u, .callbacks = input_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SYSTEM_INPUTS_ADDRESS,
            .bytes = 2u, .callbacks = input_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_TILE_BANK_2_ADDRESS,
            .bytes = DLL_RAIDENII_CORE_TILE_BANK_2_BYTES, .callbacks = tile_bank_2_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_RAM_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_BUFFER_BYTES, .callbacks = sprite_ram_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_HOLE_START,
            .bytes = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_HOLE_BYTES,
            .callbacks = selected_control_write_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_CONSTANT_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_CONSTANT_BYTES,
            .callbacks = selected_control_write_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_OFFSET_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES,
            .callbacks = sprite_protection_latch_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_SOURCE_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES,
            .callbacks = sprite_protection_latch_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_DESTINATION_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES,
            .callbacks = sprite_protection_latch_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_X_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES,
            .callbacks = sprite_protection_latch_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_Y_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES,
            .callbacks = sprite_protection_latch_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_MAX_X_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES,
            .callbacks = sprite_protection_latch_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_SOURCE_LATCH_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES,
            .callbacks = sprite_protection_latch_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_DESTINATION_OUTPUT_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_LATCH_BYTES,
            .callbacks = sprite_protection_latch_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_0690,
            .bytes = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES,
            .callbacks = selected_control_write_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_0692,
            .bytes = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES,
            .callbacks = selected_control_write_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_0696,
            .bytes = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES,
            .callbacks = selected_control_write_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_069A,
            .bytes = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES,
            .callbacks = selected_control_write_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_069C,
            .bytes = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_BYTES,
            .callbacks = selected_control_write_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_NOOP_START,
            .bytes = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_NOOP_BYTES,
            .callbacks = selected_control_write_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SELECTED_CONTROL_WRITE_ADDRESS_06CA,
            .bytes = 1u, .callbacks = selected_control_write_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_FLAGS_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_FLAGS_BYTES,
            .callbacks = sprite_flags_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_TILE_BANK_01_ADDRESS,
            .bytes = 1u, .callbacks = tile_bank_01_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_TILE_BANK_01_NOOP_ADDRESS,
            .bytes = 1u, .callbacks = tile_bank_01_noop_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_LATCH_TRIGGER_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_LATCH_TRIGGER_BYTES,
            .callbacks = sprite_latch_trigger_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_OBJECT_WRITE_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_OBJECT_WRITE_BYTES,
            .callbacks = sprite_object_write_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_CRTC_START,
            .bytes = DLL_RAIDENII_CORE_CRTC_BYTES, .callbacks = crtc_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = DLL_RAIDENII_CORE_SPRITE_PROTECTION_UPLOAD_START,
            .bytes = DLL_RAIDENII_CORE_SPRITE_PROTECTION_UPLOAD_BYTES,
            .callbacks = sprite_protection_upload_callbacks,
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT},
        {.physical_start = 0x400u, .bytes = 0x400u,
            .callbacks = {dll_raidenii_core_board_control_read,
                dll_raidenii_core_board_control_write, dll_raidenii_core_board_control_query},
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_FALLBACK}
    };
    lib_size index;
    lib_status status;

    if (out_board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_board = LIB_NULL;
    if (config == LIB_NULL || config->program_even == LIB_NULL ||
        config->program_odd == LIB_NULL ||
        config->program_lane_bytes != DLL_RAIDENII_CORE_PROGRAM_LANE_BYTES ||
        (config->sound_program == LIB_NULL && config->sound_program_bytes != 0u) ||
        (config->sound_samples_1 == LIB_NULL &&
            config->sound_samples_1_bytes != 0u) ||
        (config->sound_samples_2 == LIB_NULL &&
            config->sound_samples_2_bytes != 0u) ||
        (config->graphics_images != LIB_NULL &&
            !dll_raidenii_core_board_graphics_images_complete(config->graphics_images))) {
        return LIB_STATUS_INVALID_ARGUMENT;
    }
    board = lib_allocate_zero(1u, sizeof(*board));
    if (board == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    board->program = lib_allocate(DLL_RAIDENII_CORE_PROGRAM_LANE_BYTES * 2u);
    if (board->program == LIB_NULL) {
        lib_release(board);
        return LIB_STATUS_NO_MEMORY;
    }
    for (index = 0u; index < DLL_RAIDENII_CORE_PROGRAM_LANE_BYTES; ++index) {
        board->program[index * 2u] = config->program_even[index];
        board->program[index * 2u + 1u] = config->program_odd[index];
    }
    sound_config = (dll_raidenii_core_sound_config){
        .program = config->sound_program,
        .program_bytes = config->sound_program_bytes,
        .samples_1 = config->sound_samples_1,
        .samples_1_bytes = config->sound_samples_1_bytes,
        .samples_2 = config->sound_samples_2,
        .samples_2_bytes = config->sound_samples_2_bytes,
        .transport = {
            .context = board,
            .command_get = dll_raidenii_core_board_sound_transport_command_get,
            .response_is_pending =
                dll_raidenii_core_board_sound_transport_response_is_pending,
            .command_acknowledge =
                dll_raidenii_core_board_sound_transport_command_acknowledge,
            .interrupt_is_pending =
                dll_raidenii_core_board_sound_transport_interrupt_is_pending,
            .interrupt_accept = dll_raidenii_core_board_sound_transport_interrupt_accept,
            .response_set = dll_raidenii_core_board_sound_transport_response_set,
            .coin_get = dll_raidenii_core_board_sound_transport_coin_get
        }
    };
    status = dll_raidenii_core_sound_create(&sound_config, &board->sound);
    if (status == LIB_STATUS_OK)
        status = dll_raidenii_core_sprite_buffer_create(&board->sprite_buffer);
    if (status == LIB_STATUS_OK && config->graphics_images != LIB_NULL) {
        status = dll_raidenii_core_video_graphics_images_load(&board->video,
            config->graphics_images->characters, config->graphics_images->background_1,
            config->graphics_images->background_2, config->graphics_images->sprites_1,
            config->graphics_images->sprites_2, config->graphics_images->sprites_3,
            config->graphics_images->sprites_4);
    } else if (status == LIB_STATUS_OK) {
        status = LIB_STATUS_OK;
    }
    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_neutral_create(&machine_config, &board->machine);
    if (status == LIB_STATUS_OK) {
        attachment.context = board;
        status = x86_core_base_machine_bind_attachment(board->machine, &attachment);
    }
    if (status == LIB_STATUS_OK)
        status = dll_raidenii_core_cop_create(&board->video, &board->cop);
    if (status == LIB_STATUS_OK) {
        for (index = 0u; index < sizeof(routes) / sizeof(routes[0]); ++index)
            routes[index].failure = dll_raidenii_core_board_provider_failure_note;
    }
    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_install_memory_device_routes(board->machine, routes,
            sizeof(routes) / sizeof(routes[0]), LIB_NULL, LIB_NULL, board);
    if (status == LIB_STATUS_OK)
        status = dll_raidenii_core_cop_install(board->cop, board->machine);
    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_register_immutable_rom_mapping(board->machine,
            DLL_RAIDENII_CORE_STATIC_PROGRAM_START,
            board->program + DLL_RAIDENII_CORE_STATIC_PROGRAM_START,
            DLL_RAIDENII_CORE_STATIC_PROGRAM_BYTES);
    if (status == LIB_STATUS_OK)
        status = x86_core_base_machine_freeze_execution_providers(board->machine);
    if (status == LIB_STATUS_OK) status = x86_core_base_machine_reset(board->machine);
    if (status != LIB_STATUS_OK) {
        lib_status cleanup = dll_raidenii_core_board_destroy(board);

        if (cleanup == LIB_STATUS_OK) return status;
        *out_board = board;
        return cleanup;
    }
    *out_board = board;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_release_machine(dll_raidenii_core_board *board)
{
    lib_status status;

    if (board == LIB_NULL || board->machine == LIB_NULL) return LIB_STATUS_OK;
    status = x86_core_base_machine_destroy(board->machine);
    if (status == LIB_STATUS_OK) board->machine = LIB_NULL;
    return status;
}

lib_status dll_raidenii_core_board_destroy(dll_raidenii_core_board *board)
{
    lib_status status = dll_raidenii_core_board_release_machine(board);

    if (status != LIB_STATUS_OK || board == LIB_NULL) return status;
    dll_raidenii_core_cop_destroy(board->cop);
    dll_raidenii_core_video_graphics_images_release(&board->video);
    dll_raidenii_core_sprite_buffer_destroy(board->sprite_buffer);
    dll_raidenii_core_sound_destroy(board->sound);
    lib_release(board->program);
    lib_release(board);
    return LIB_STATUS_OK;
}

x86_core_base_machine_context *dll_raidenii_core_board_machine_get(dll_raidenii_core_board *board)
{
    return board == LIB_NULL ? LIB_NULL : board->machine;
}

lib_status dll_raidenii_core_board_cop_failure_get(const dll_raidenii_core_board *board,
    dll_raidenii_core_cop_failure_observation *out_observation)
{
    if (board == LIB_NULL || out_observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return dll_raidenii_core_cop_failure_get(board->cop, out_observation);
}

lib_status dll_raidenii_core_board_cop_provider_failure_get(
    const dll_raidenii_core_board *board,
    dll_raidenii_core_cop_provider_failure_observation *out_observation)
{
    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return dll_raidenii_core_cop_provider_failure_get(board->cop, out_observation);
}

lib_status dll_raidenii_core_board_control_failure_get(const dll_raidenii_core_board *board,
    dll_raidenii_core_board_control_failure_observation *out_observation)
{
    if (board == LIB_NULL || out_observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_observation = board->control_failure;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_provider_failure_get(const dll_raidenii_core_board *board,
    dll_raidenii_core_board_provider_failure_observation *out_observation)
{
    if (board == LIB_NULL || out_observation == LIB_NULL)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_observation = board->provider_failure;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_input_observation_get(const dll_raidenii_core_board *board,
    dll_raidenii_core_board_input_observation *out_observation)
{
    if (board == LIB_NULL || out_observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_observation = board->input_observation;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_set_control(dll_raidenii_core_board *board,
    dll_raidenii_core_board_control control, lib_bool pressed)
{
    lib_u16 *register_value;
    lib_u16 mask;

    if (board == LIB_NULL || control >= DLL_RAIDENII_CORE_BOARD_CONTROL_COUNT)
        return LIB_STATUS_INVALID_ARGUMENT;
    if (control <= DLL_RAIDENII_CORE_BOARD_CONTROL_PLAYER_1_BUTTON_2) {
        register_value = &board->player_inputs;
        mask = (lib_u16)(1u << control);
    } else if (control <= DLL_RAIDENII_CORE_BOARD_CONTROL_PLAYER_2_BUTTON_2) {
        register_value = &board->player_inputs;
        mask = (lib_u16)(1u << (control + 2u));
    } else if (control <= DLL_RAIDENII_CORE_BOARD_CONTROL_SERVICE) {
        register_value = &board->system_inputs;
        mask = (lib_u16)(1u << (control == DLL_RAIDENII_CORE_BOARD_CONTROL_SERVICE ? 3u :
            control - DLL_RAIDENII_CORE_BOARD_CONTROL_START_1));
    } else {
        const lib_u8 index = (lib_u8)(control - DLL_RAIDENII_CORE_BOARD_CONTROL_COIN_1);
        const lib_u8 coin_mask = (lib_u8)(1u << index);

        if (pressed && (board->coin_held & coin_mask) == 0u) {
            board->coin_held |= coin_mask;
            board->coin_inputs &= (lib_u8)~coin_mask;
            board->coin_frames[index] = 4u;
        } else if (!pressed) board->coin_held &= (lib_u8)~coin_mask;
        return LIB_STATUS_OK;
    }
    if (pressed) *register_value &= (lib_u16)~mask;
    else *register_value |= mask;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_set_dip_switches(dll_raidenii_core_board *board,
    lib_u16 value)
{
    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    board->dip_switches = value;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_get_coin_inputs(const dll_raidenii_core_board *board,
    lib_u8 *out_value)
{
    if (board == LIB_NULL || out_value == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_value = board->coin_inputs;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_request_main_interrupt(dll_raidenii_core_board *board)
{
    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    board->main_interrupt_pending = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_frame_copy(const dll_raidenii_core_board *board,
    lib_u32 *out_pixels, lib_size pixel_count)
{
    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return dll_raidenii_core_video_frame_copy(&board->video, board->tile_bank_01,
        board->tile_bank_2, board->sprite_buffer, out_pixels, pixel_count);
}

lib_status dll_raidenii_core_board_pcm_copy(dll_raidenii_core_board *board,
    lib_i16 *out_samples, lib_u32 out_frame_capacity, lib_u32 *out_frames,
    lib_u64 *out_dropped_frames)
{
    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return dll_raidenii_core_sound_pcm_copy(board->sound, out_samples,
        out_frame_capacity, out_frames, out_dropped_frames);
}

lib_status dll_raidenii_core_board_sound_observation_get(const dll_raidenii_core_board *board,
    dll_raidenii_core_board_sound_observation *out_observation)
{
    dll_raidenii_core_sound_observation observation;
    lib_status status;

    if (board == LIB_NULL || out_observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    status = dll_raidenii_core_sound_observation_get(board->sound, &observation);
    if (status != LIB_STATUS_OK) return status;
    out_observation->transport_command_reads[0u] = observation.transport_command_reads[0u];
    out_observation->transport_command_reads[1u] = observation.transport_command_reads[1u];
    out_observation->transport_command_acknowledgements =
        observation.transport_command_acknowledgements;
    out_observation->transport_interrupt_accepts = observation.transport_interrupt_accepts;
    out_observation->ym_address_writes = observation.ym_address_writes;
    out_observation->ym_data_writes = observation.ym_data_writes;
    out_observation->oki_writes[0u] = observation.oki_writes[0u];
    out_observation->oki_writes[1u] = observation.oki_writes[1u];
    out_observation->oki_sample_commands[0u] = observation.oki_sample_commands[0u];
    out_observation->oki_sample_commands[1u] = observation.oki_sample_commands[1u];
    out_observation->oki_voice_selections[0u] = observation.oki_voice_selections[0u];
    out_observation->oki_voice_selections[1u] = observation.oki_voice_selections[1u];
    out_observation->oki_stops[0u] = observation.oki_stops[0u];
    out_observation->oki_stops[1u] = observation.oki_stops[1u];
    out_observation->oki_rejected_selections[0u] = observation.oki_rejected_selections[0u];
    out_observation->oki_rejected_selections[1u] = observation.oki_rejected_selections[1u];
    out_observation->oki_ignored_controls[0u] = observation.oki_ignored_controls[0u];
    out_observation->oki_ignored_controls[1u] = observation.oki_ignored_controls[1u];
    out_observation->oki_voice_starts[0u] = observation.oki_voice_starts[0u];
    out_observation->oki_voice_starts[1u] = observation.oki_voice_starts[1u];
    out_observation->pcm_nonzero_frames = observation.pcm_nonzero_frames;
    out_observation->unsupported_category = observation.unsupported_category;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_video_observation_get(const dll_raidenii_core_board *board,
    dll_raidenii_core_board_video_observation *out_observation)
{
    if (board == LIB_NULL || out_observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    out_observation->vblank_events = board->vblank_events;
    out_observation->crtc_byte_writes = board->video.crtc_byte_writes;
    out_observation->sprite_flag_byte_writes = board->video.sprite_flag_byte_writes;
    out_observation->sprite_latch_events = board->sprite_latch_events;
    out_observation->palette_commits = board->video.palette_commits;
    out_observation->tilemap_commits = board->video.tilemap_commits;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_sprite_protection_observation_get(
    const dll_raidenii_core_board *board,
    dll_raidenii_core_board_sprite_protection_observation *out_observation)
{
    if (board == LIB_NULL || out_observation == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_observation = board->sprite_protection_observation;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_sound_command_get(const dll_raidenii_core_board *board,
    lib_u8 index, lib_u8 *out_value)
{
    if (board == LIB_NULL || out_value == LIB_NULL || index >= 2u)
        return LIB_STATUS_INVALID_ARGUMENT;
    *out_value = board->sound_command[index];
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_sound_command_acknowledge(dll_raidenii_core_board *board)
{
    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    board->sound_command_pending = LIB_FALSE;
    board->sound_response_pending = LIB_TRUE;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_sound_interrupt_is_pending(
    const dll_raidenii_core_board *board, lib_bool *out_pending)
{
    if (board == LIB_NULL || out_pending == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_pending = board->sound_interrupt_pending;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_sound_interrupt_acknowledge(dll_raidenii_core_board *board)
{
    if (board == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    board->sound_interrupt_pending = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_status dll_raidenii_core_board_sound_response_set(dll_raidenii_core_board *board,
    lib_u8 index, lib_u8 value)
{
    if (board == LIB_NULL || index >= 2u) return LIB_STATUS_INVALID_ARGUMENT;
    board->sound_response[index] = value;
    return LIB_STATUS_OK;
}
