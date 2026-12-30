#include "lib/types/memory_interface.h"
#include "dll-ob300/ob300_card.h"
#include "x86-core-base/machine/memory_interface.h"

#define DLL_OB300_CARD_INDEX_BASE 0x26u
#define DLL_OB300_CARD_PAGE_SHIFT 14u
#define DLL_OB300_CARD_PAGE_BYTES (1u << DLL_OB300_CARD_PAGE_SHIFT)
#define DLL_OB300_CARD_LEGACY_START 0xd0000u
#define DLL_OB300_CARD_BOOT_START 0xf0000u
#define DLL_OB300_CARD_LEGACY_END 0xf8000u
#define DLL_OB300_CARD_PAGE_MASK 0x3fu
#define DLL_OB300_CARD_WINDOW_ENABLED 0x80u
#define DLL_OB300_CARD_COMMON_SELECT 0x40u
#define DLL_OB300_CARD_VIDEO_ROM_BASE 0xe0000u
#define DLL_OB300_CARD_VIDEO_ROM_OFFSET 0x7e0000u
#define DLL_OB300_CARD_OPTION_BASE 0xe8000u
#define DLL_OB300_CARD_OPTION_OFFSET 0x7e8000u
#define DLL_OB300_CARD_OPTION_BYTES 0x8000u
/* L1: the high half of the 24-bit bus exposes common card offsets.
 * ROM Windows reads this aperture beyond the first two MiB. */
#define DLL_OB300_CARD_HIGH_BASE 0x00800000u
#define DLL_OB300_CARD_HIGH_END 0x01000000u

lib_status dll_ob300_card_map_firmware(const dll_ob300_card_image *image,
    x86_core_base_machine_firmware_context *firmware)
{
    lib_status status;

    status = x86_core_base_machine_firmware_register_immutable_rom(firmware,
        DLL_OB300_CARD_VIDEO_ROM_BASE, image->data + DLL_OB300_CARD_VIDEO_ROM_OFFSET,
        DLL_OB300_CARD_OPTION_BYTES);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_firmware_register_immutable_rom(firmware,
        DLL_OB300_CARD_OPTION_BASE, image->data + DLL_OB300_CARD_OPTION_OFFSET,
        DLL_OB300_CARD_OPTION_BYTES);
}

/* Each maximal run of claimed pages is one existing board memory lease. */
lib_status dll_ob300_card_sync_ranges(dll_ob300_card *card)
{
    const lib_u32 page_first = DLL_OB300_CARD_LEGACY_START >> DLL_OB300_CARD_PAGE_SHIFT;
    const lib_u32 page_end = DLL_OB300_CARD_LEGACY_END >> DLL_OB300_CARD_PAGE_SHIFT;
    const lib_u32 page_boot = DLL_OB300_CARD_BOOT_START >> DLL_OB300_CARD_PAGE_SHIFT;
    lib_u32 page = page_first;
    lib_u32 active = card->common.data == LIB_NULL ? 0u :
        ((1u << (page_end - page_boot)) - 1u) << (page_boot - page_first);

    if (card->core == LIB_NULL) return LIB_STATUS_OK;
    for (lib_size i = 0u; i < DLL_OB300_CARD_WINDOW_COUNT; ++i) {
        const lib_u8 route = card->windows[i * DLL_OB300_CARD_WINDOW_REGISTER_COUNT];
        const lib_u32 bank = route & DLL_OB300_CARD_PAGE_MASK;

        if ((route & DLL_OB300_CARD_WINDOW_ENABLED) != 0u && bank >= page_first && bank < page_end)
            active |= 1u << (bank - page_first);
    }
    for (lib_size i = 0u; i < DLL_OB300_CARD_LEGACY_ROUTE_COUNT; ++i) {
        lib_u32 start;
        lib_status status;

        while (page < page_end && (active & (1u << (page - page_first))) == 0u)
            ++page;
        start = page;
        while (page < page_end && (active & (1u << (page - page_first))) != 0u)
            ++page;
        status = x86_core_base_machine_reindex_memory_device_range(card->core,
            &card->legacy_routes[i], start << DLL_OB300_CARD_PAGE_SHIFT,
            (lib_size)(page - start) << DLL_OB300_CARD_PAGE_SHIFT);
        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

void dll_ob300_card_reset(dll_ob300_card *card)
{
    for (lib_size i = 0u; i < DLL_OB300_CARD_WINDOW_COUNT; ++i) {
        lib_u8 *window = card->windows + i * DLL_OB300_CARD_WINDOW_REGISTER_COUNT;
        window[0] = (lib_u8)(0xf4u + i);
        window[1] = 0x80u;
        window[2] = 0u;
    }
}

lib_status dll_ob300_card_register_read(const dll_ob300_card *card, lib_u8 index,
    lib_u32 *out_value)
{
    if (index < DLL_OB300_CARD_INDEX_BASE ||
        index - DLL_OB300_CARD_INDEX_BASE >= sizeof(card->windows)) return LIB_STATUS_UNSUPPORTED;
    *out_value = card->windows[index - DLL_OB300_CARD_INDEX_BASE];
    return LIB_STATUS_OK;
}

lib_status dll_ob300_card_register_write(dll_ob300_card *card, lib_u8 index, lib_u8 value)
{
    if (index < DLL_OB300_CARD_INDEX_BASE ||
        index - DLL_OB300_CARD_INDEX_BASE >= sizeof(card->windows)) return LIB_STATUS_UNSUPPORTED;
    const lib_u8 slot = index - DLL_OB300_CARD_INDEX_BASE;
    const lib_u8 previous = card->windows[slot];

    if (previous == value) return LIB_STATUS_OK;
    card->windows[slot] = value;
    const lib_u8 route = card->windows[slot - slot % DLL_OB300_CARD_WINDOW_REGISTER_COUNT];
    if (slot % DLL_OB300_CARD_WINDOW_REGISTER_COUNT == 0u &&
        ((previous ^ value) & (DLL_OB300_CARD_WINDOW_ENABLED | DLL_OB300_CARD_PAGE_MASK)) != 0u) {
        lib_status status = dll_ob300_card_sync_ranges(card);
        if (status != LIB_STATUS_OK) return status;
        /* Another window may still claim the old page with different bytes. */
        if (card->core != LIB_NULL && (previous & DLL_OB300_CARD_WINDOW_ENABLED) != 0u)
            x86_core_base_machine_signal_memory_decode_change(card->core,
                (previous & DLL_OB300_CARD_PAGE_MASK) << DLL_OB300_CARD_PAGE_SHIFT,
                DLL_OB300_CARD_PAGE_BYTES);
    }
    if (card->core != LIB_NULL && (route & DLL_OB300_CARD_WINDOW_ENABLED) != 0u)
        x86_core_base_machine_signal_memory_decode_change(card->core,
            (route & DLL_OB300_CARD_PAGE_MASK) << DLL_OB300_CARD_PAGE_SHIFT,
            DLL_OB300_CARD_PAGE_BYTES);
    return LIB_STATUS_OK;
}

/* ROM 1.0 ABA reads common space through both F4/81/FD and BC/C2/00.
 * Selection priority and the complementary attribute mode are modeled. */
static lib_bool dll_ob300_card_resolve(const dll_ob300_card *card, lib_u32 address,
    lib_uptr *bytes, const lib_u8 **out_byte)
{
    const lib_u32 guest_page = address >> DLL_OB300_CARD_PAGE_SHIFT;
    const lib_u32 page_offset = address & (DLL_OB300_CARD_PAGE_BYTES - 1u);
    const lib_u32 remaining = DLL_OB300_CARD_PAGE_BYTES - page_offset;
    lib_size offset;

    if (*bytes > remaining) *bytes = remaining;
    *out_byte = LIB_NULL;
    for (lib_size i = 0u; i < DLL_OB300_CARD_WINDOW_COUNT; ++i) {
        const lib_u8 *window = card->windows + i * DLL_OB300_CARD_WINDOW_REGISTER_COUNT;
        const dll_ob300_card_image *image;
        const lib_bool common = ((window[0] | window[1]) & DLL_OB300_CARD_COMMON_SELECT) != 0u;

        if ((window[0] & DLL_OB300_CARD_WINDOW_ENABLED) == 0u ||
            (window[0] & DLL_OB300_CARD_PAGE_MASK) != guest_page) continue;
        offset = (((lib_u32)(window[1] & DLL_OB300_CARD_PAGE_MASK) << 8u) | window[2]) *
            DLL_OB300_CARD_PAGE_BYTES + page_offset;
        image = common ? &card->common : &card->attribute;
        if (!common) {
            *bytes = 1u;
            if ((offset & 1u) != 0u) return LIB_TRUE;
            offset >>= 1u;
        }
        if (offset < image->bytes) {
            *out_byte = image->data + offset;
            if (*bytes > image->bytes - offset) *bytes = image->bytes - offset;
        }
        return LIB_TRUE;
    }
    if (address >= DLL_OB300_CARD_BOOT_START && card->common.data != LIB_NULL) {
        offset = DLL_OB300_CARD_BOOT_OFFSET + address - DLL_OB300_CARD_BOOT_START;
        *out_byte = card->common.data + offset;
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

static const lib_u8 *dll_ob300_card_high_span(const dll_ob300_card *card,
    lib_u32 physical, lib_size bytes)
{
    const lib_u32 offset = physical - DLL_OB300_CARD_HIGH_BASE;
    if (physical < DLL_OB300_CARD_HIGH_BASE || physical >= DLL_OB300_CARD_HIGH_END ||
        bytes == 0u || bytes > DLL_OB300_CARD_HIGH_END - physical ||
        card->common.data == LIB_NULL || offset + bytes > card->common.bytes)
        return LIB_NULL;
    return card->common.data + offset;
}

static lib_status dll_ob300_card_transfer(const dll_ob300_card *card, lib_u32 physical,
    lib_uptr bytes, lib_u8 *destination)
{
    const lib_u8 *source;

    /* The high common window starts at card offset zero. */
    if (physical >= DLL_OB300_CARD_HIGH_BASE && physical < DLL_OB300_CARD_HIGH_END) {
        source = dll_ob300_card_high_span(card, physical, bytes);
        if (source == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
        if (destination != LIB_NULL) lib_memory_copy(destination, source, bytes);
        return LIB_STATUS_OK;
    }
    if (physical < DLL_OB300_CARD_LEGACY_START || physical >= DLL_OB300_CARD_LEGACY_END ||
        bytes == 0u || bytes > DLL_OB300_CARD_LEGACY_END - physical)
        return LIB_STATUS_UNSUPPORTED;
    for (lib_uptr i = 0u; i < bytes;) {
        lib_uptr span = bytes - i;

        if (!dll_ob300_card_resolve(card, physical + (lib_u32)i, &span, &source))
            return LIB_STATUS_UNSUPPORTED;
        if (destination != LIB_NULL) {
            if (source == LIB_NULL) lib_memory_set(destination + i, 0xffu, span);
            else {
                for (lib_uptr j = 0u; j < span; ++j)
                    destination[i + j] = source[j];
            }
        }
        i += span;
    }
    return LIB_STATUS_OK;
}

static lib_status dll_ob300_card_query(void *owner, lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    const dll_ob300_card *card = *(dll_ob300_card *const *)owner;

    (void)access;
    /* A legacy route covers exactly the pages claimed by the card. */
    if (owner != &card->high_route) return LIB_STATUS_OK;
    return dll_ob300_card_transfer(card, physical, bytes, LIB_NULL);
}

static lib_status dll_ob300_card_read(void *owner, lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    (void)observe_only;
    return dll_ob300_card_transfer(*(dll_ob300_card *const *)owner, physical, bytes, (lib_u8 *)destination);
}

static const lib_u8 *dll_ob300_card_read_span(void *owner, lib_u32 physical, lib_size bytes)
{
    const dll_ob300_card *card = *(dll_ob300_card *const *)owner;
    const lib_u8 *source;
    lib_uptr span = bytes;

    if (owner == &card->high_route) return dll_ob300_card_high_span(card, physical, bytes);
    if (physical < DLL_OB300_CARD_LEGACY_START || physical >= DLL_OB300_CARD_LEGACY_END ||
        bytes > DLL_OB300_CARD_LEGACY_END - physical ||
        !dll_ob300_card_resolve(card, physical, &span, &source) || span != bytes)
        return LIB_NULL;
    return source;
}

static lib_status dll_ob300_card_write(void *owner, lib_u32 physical, lib_uptr source,
    lib_uptr bytes)
{
    (void)source;
    return dll_ob300_card_query(owner, physical, bytes, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE);
}

void dll_ob300_card_uninstall(dll_ob300_card *card, x86_core_base_machine_context *core)
{
    for (lib_size i = 0u; i < DLL_OB300_CARD_LEGACY_ROUTE_COUNT; ++i)
        (void)x86_core_base_machine_remove_memory_device_routes(core, &card->legacy_routes[i]);
    (void)x86_core_base_machine_remove_memory_device_routes(core, &card->high_route);
    card->core = LIB_NULL;
}

lib_status dll_ob300_card_install(dll_ob300_card *card, x86_core_base_machine_context *core)
{
    const x86_core_base_machine_memory_device_route high = {
        DLL_OB300_CARD_HIGH_BASE, DLL_OB300_CARD_HIGH_END - DLL_OB300_CARD_HIGH_BASE,
        {dll_ob300_card_read, dll_ob300_card_write, dll_ob300_card_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL
    };
    const x86_core_base_machine_memory_device_route placeholder = {
        0u, 1u, {dll_ob300_card_read, dll_ob300_card_write, dll_ob300_card_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT_PARTIAL, LIB_NULL
    };
    lib_status status;

    if (card->core != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    card->high_route = card;
    status = x86_core_base_machine_install_memory_device_routes(core,
        &high, 1u, LIB_NULL, LIB_NULL, &card->high_route);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_set_memory_read_span(core, &card->high_route, dll_ob300_card_read_span);
    for (lib_size i = 0u; status == LIB_STATUS_OK && i < DLL_OB300_CARD_LEGACY_ROUTE_COUNT; ++i) {
        card->legacy_routes[i] = card;
        status = x86_core_base_machine_install_memory_device_routes(core, &placeholder, 1u,
            LIB_NULL, LIB_NULL, &card->legacy_routes[i]);
        if (status == LIB_STATUS_OK)
            status = x86_core_base_machine_set_memory_read_span(core, &card->legacy_routes[i],
                dll_ob300_card_read_span);
    }
    if (status == LIB_STATUS_OK) {
        card->core = core;
        dll_ob300_card_reset(card);
        status = dll_ob300_card_sync_ranges(card);
    }
    if (status != LIB_STATUS_OK) dll_ob300_card_uninstall(card, core);
    return status;
}
