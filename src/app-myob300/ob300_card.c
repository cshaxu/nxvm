#include "lib/types/memory_interface.h"
#include "app-myob300/ob300_card.h"
#include "x86-core-base/machine/memory_interface.h"

#define APP_MYOB300_CARD_INDEX_BASE 0x26u
#define APP_MYOB300_CARD_PAGE_SHIFT 14u
#define APP_MYOB300_CARD_PAGE_BYTES (1u << APP_MYOB300_CARD_PAGE_SHIFT)
#define APP_MYOB300_CARD_LEGACY_START 0xd0000u
#define APP_MYOB300_CARD_BOOT_START 0xf0000u
#define APP_MYOB300_CARD_LEGACY_END 0xf8000u
#define APP_MYOB300_CARD_PAGE_MASK 0x3fu
#define APP_MYOB300_CARD_WINDOW_ENABLED 0x80u
#define APP_MYOB300_CARD_COMMON_SELECT 0x40u
#define APP_MYOB300_CARD_VIDEO_ROM_BASE 0xe0000u
#define APP_MYOB300_CARD_VIDEO_ROM_OFFSET 0x7e0000u
#define APP_MYOB300_CARD_OPTION_BASE 0xe8000u
#define APP_MYOB300_CARD_OPTION_OFFSET 0x7e8000u
#define APP_MYOB300_CARD_OPTION_BYTES 0x8000u
/* L1: the high half of the 24-bit bus exposes common card offsets.
 * ROM Windows reads this aperture beyond the first two MiB. */
#define APP_MYOB300_CARD_HIGH_BASE 0x00800000u
#define APP_MYOB300_CARD_HIGH_END 0x01000000u

lib_status app_myob300_card_map_firmware(const app_myob300_card_image *image,
    x86_core_base_machine_firmware_context *firmware)
{
    lib_status status;

    status = x86_core_base_machine_firmware_register_immutable_rom(firmware,
        APP_MYOB300_CARD_VIDEO_ROM_BASE, image->data + APP_MYOB300_CARD_VIDEO_ROM_OFFSET,
        APP_MYOB300_CARD_OPTION_BYTES);
    if (status != LIB_STATUS_OK) return status;
    return x86_core_base_machine_firmware_register_immutable_rom(firmware,
        APP_MYOB300_CARD_OPTION_BASE, image->data + APP_MYOB300_CARD_OPTION_OFFSET,
        APP_MYOB300_CARD_OPTION_BYTES);
}

/* Each maximal run of claimed pages is one existing board memory lease. */
lib_status app_myob300_card_sync_ranges(app_myob300_card *card)
{
    const lib_u32 page_first = APP_MYOB300_CARD_LEGACY_START >> APP_MYOB300_CARD_PAGE_SHIFT;
    const lib_u32 page_end = APP_MYOB300_CARD_LEGACY_END >> APP_MYOB300_CARD_PAGE_SHIFT;
    const lib_u32 page_boot = APP_MYOB300_CARD_BOOT_START >> APP_MYOB300_CARD_PAGE_SHIFT;
    lib_u32 page = page_first;
    lib_u32 active = card->common.data == LIB_NULL ? 0u :
        ((1u << (page_end - page_boot)) - 1u) << (page_boot - page_first);

    if (card->core == LIB_NULL) return LIB_STATUS_OK;
    for (lib_size i = 0u; i < APP_MYOB300_CARD_WINDOW_COUNT; ++i) {
        const lib_u8 route = card->windows[i * APP_MYOB300_CARD_WINDOW_REGISTER_COUNT];
        const lib_u32 bank = route & APP_MYOB300_CARD_PAGE_MASK;

        if ((route & APP_MYOB300_CARD_WINDOW_ENABLED) != 0u && bank >= page_first && bank < page_end)
            active |= 1u << (bank - page_first);
    }
    for (lib_size i = 0u; i < APP_MYOB300_CARD_LEGACY_ROUTE_COUNT; ++i) {
        lib_u32 start;
        lib_status status;

        while (page < page_end && (active & (1u << (page - page_first))) == 0u)
            ++page;
        start = page;
        while (page < page_end && (active & (1u << (page - page_first))) != 0u)
            ++page;
        status = x86_core_base_machine_reindex_memory_device_range(card->core,
            &card->legacy_routes[i], start << APP_MYOB300_CARD_PAGE_SHIFT,
            (lib_size)(page - start) << APP_MYOB300_CARD_PAGE_SHIFT);
        if (status != LIB_STATUS_OK) return status;
    }
    return LIB_STATUS_OK;
}

void app_myob300_card_reset(app_myob300_card *card)
{
    for (lib_size i = 0u; i < APP_MYOB300_CARD_WINDOW_COUNT; ++i) {
        lib_u8 *window = card->windows + i * APP_MYOB300_CARD_WINDOW_REGISTER_COUNT;
        window[0] = (lib_u8)(0xf4u + i);
        window[1] = 0x80u;
        window[2] = 0u;
    }
}

lib_status app_myob300_card_register_read(const app_myob300_card *card, lib_u8 index,
    lib_u32 *out_value)
{
    if (index < APP_MYOB300_CARD_INDEX_BASE ||
        index - APP_MYOB300_CARD_INDEX_BASE >= sizeof(card->windows)) return LIB_STATUS_UNSUPPORTED;
    *out_value = card->windows[index - APP_MYOB300_CARD_INDEX_BASE];
    return LIB_STATUS_OK;
}

lib_status app_myob300_card_register_write(app_myob300_card *card, lib_u8 index, lib_u8 value)
{
    if (index < APP_MYOB300_CARD_INDEX_BASE ||
        index - APP_MYOB300_CARD_INDEX_BASE >= sizeof(card->windows)) return LIB_STATUS_UNSUPPORTED;
    const lib_u8 slot = index - APP_MYOB300_CARD_INDEX_BASE;
    const lib_u8 previous = card->windows[slot];

    if (previous == value) return LIB_STATUS_OK;
    card->windows[slot] = value;
    const lib_u8 route = card->windows[slot - slot % APP_MYOB300_CARD_WINDOW_REGISTER_COUNT];
    if (slot % APP_MYOB300_CARD_WINDOW_REGISTER_COUNT == 0u &&
        ((previous ^ value) & (APP_MYOB300_CARD_WINDOW_ENABLED | APP_MYOB300_CARD_PAGE_MASK)) != 0u) {
        lib_status status = app_myob300_card_sync_ranges(card);
        if (status != LIB_STATUS_OK) return status;
        /* Another window may still claim the old page with different bytes. */
        if (card->core != LIB_NULL && (previous & APP_MYOB300_CARD_WINDOW_ENABLED) != 0u)
            x86_core_base_machine_signal_memory_decode_change(card->core,
                (previous & APP_MYOB300_CARD_PAGE_MASK) << APP_MYOB300_CARD_PAGE_SHIFT,
                APP_MYOB300_CARD_PAGE_BYTES);
    }
    if (card->core != LIB_NULL && (route & APP_MYOB300_CARD_WINDOW_ENABLED) != 0u)
        x86_core_base_machine_signal_memory_decode_change(card->core,
            (route & APP_MYOB300_CARD_PAGE_MASK) << APP_MYOB300_CARD_PAGE_SHIFT,
            APP_MYOB300_CARD_PAGE_BYTES);
    return LIB_STATUS_OK;
}

/* ROM 1.0 ABA reads common space through both F4/81/FD and BC/C2/00.
 * Selection priority and the complementary attribute mode are modeled. */
static lib_bool app_myob300_card_resolve(const app_myob300_card *card, lib_u32 address,
    lib_uptr *bytes, const lib_u8 **out_byte)
{
    const lib_u32 guest_page = address >> APP_MYOB300_CARD_PAGE_SHIFT;
    const lib_u32 page_offset = address & (APP_MYOB300_CARD_PAGE_BYTES - 1u);
    const lib_u32 remaining = APP_MYOB300_CARD_PAGE_BYTES - page_offset;
    lib_size offset;

    if (*bytes > remaining) *bytes = remaining;
    *out_byte = LIB_NULL;
    for (lib_size i = 0u; i < APP_MYOB300_CARD_WINDOW_COUNT; ++i) {
        const lib_u8 *window = card->windows + i * APP_MYOB300_CARD_WINDOW_REGISTER_COUNT;
        const app_myob300_card_image *image;
        const lib_bool common = ((window[0] | window[1]) & APP_MYOB300_CARD_COMMON_SELECT) != 0u;

        if ((window[0] & APP_MYOB300_CARD_WINDOW_ENABLED) == 0u ||
            (window[0] & APP_MYOB300_CARD_PAGE_MASK) != guest_page) continue;
        offset = (((lib_u32)(window[1] & APP_MYOB300_CARD_PAGE_MASK) << 8u) | window[2]) *
            APP_MYOB300_CARD_PAGE_BYTES + page_offset;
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
    if (address >= APP_MYOB300_CARD_BOOT_START && card->common.data != LIB_NULL) {
        offset = APP_MYOB300_CARD_BOOT_OFFSET + address - APP_MYOB300_CARD_BOOT_START;
        *out_byte = card->common.data + offset;
        return LIB_TRUE;
    }
    return LIB_FALSE;
}

static const lib_u8 *app_myob300_card_high_span(const app_myob300_card *card,
    lib_u32 physical, lib_size bytes)
{
    const lib_u32 offset = physical - APP_MYOB300_CARD_HIGH_BASE;
    if (physical < APP_MYOB300_CARD_HIGH_BASE || physical >= APP_MYOB300_CARD_HIGH_END ||
        bytes == 0u || bytes > APP_MYOB300_CARD_HIGH_END - physical ||
        card->common.data == LIB_NULL || offset + bytes > card->common.bytes)
        return LIB_NULL;
    return card->common.data + offset;
}

static lib_status app_myob300_card_transfer(const app_myob300_card *card, lib_u32 physical,
    lib_uptr bytes, lib_u8 *destination)
{
    const lib_u8 *source;

    /* The high common window starts at card offset zero. */
    if (physical >= APP_MYOB300_CARD_HIGH_BASE && physical < APP_MYOB300_CARD_HIGH_END) {
        source = app_myob300_card_high_span(card, physical, bytes);
        if (source == LIB_NULL) return LIB_STATUS_UNSUPPORTED;
        if (destination != LIB_NULL) lib_memory_copy(destination, source, bytes);
        return LIB_STATUS_OK;
    }
    if (physical < APP_MYOB300_CARD_LEGACY_START || physical >= APP_MYOB300_CARD_LEGACY_END ||
        bytes == 0u || bytes > APP_MYOB300_CARD_LEGACY_END - physical)
        return LIB_STATUS_UNSUPPORTED;
    for (lib_uptr i = 0u; i < bytes;) {
        lib_uptr span = bytes - i;

        if (!app_myob300_card_resolve(card, physical + (lib_u32)i, &span, &source))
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

static lib_status app_myob300_card_query(void *owner, lib_u32 physical, lib_uptr bytes,
    x86_core_base_machine_memory_access access)
{
    const app_myob300_card *card = *(app_myob300_card *const *)owner;

    (void)access;
    /* A legacy route covers exactly the pages claimed by the card. */
    if (owner != &card->high_route) return LIB_STATUS_OK;
    return app_myob300_card_transfer(card, physical, bytes, LIB_NULL);
}

static lib_status app_myob300_card_read(void *owner, lib_u32 physical, lib_uptr destination,
    lib_uptr bytes, lib_bool observe_only)
{
    (void)observe_only;
    return app_myob300_card_transfer(*(app_myob300_card *const *)owner, physical, bytes, (lib_u8 *)destination);
}

static const lib_u8 *app_myob300_card_read_span(void *owner, lib_u32 physical, lib_size bytes)
{
    const app_myob300_card *card = *(app_myob300_card *const *)owner;
    const lib_u8 *source;
    lib_uptr span = bytes;

    if (owner == &card->high_route) return app_myob300_card_high_span(card, physical, bytes);
    if (physical < APP_MYOB300_CARD_LEGACY_START || physical >= APP_MYOB300_CARD_LEGACY_END ||
        bytes > APP_MYOB300_CARD_LEGACY_END - physical ||
        !app_myob300_card_resolve(card, physical, &span, &source) || span != bytes)
        return LIB_NULL;
    return source;
}

static lib_status app_myob300_card_write(void *owner, lib_u32 physical, lib_uptr source,
    lib_uptr bytes)
{
    (void)source;
    return app_myob300_card_query(owner, physical, bytes, X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE);
}

void app_myob300_card_uninstall(app_myob300_card *card, x86_core_base_machine_context *core)
{
    for (lib_size i = 0u; i < APP_MYOB300_CARD_LEGACY_ROUTE_COUNT; ++i)
        (void)x86_core_base_machine_remove_memory_device_routes(core, &card->legacy_routes[i]);
    (void)x86_core_base_machine_remove_memory_device_routes(core, &card->high_route);
    card->core = LIB_NULL;
}

lib_status app_myob300_card_install(app_myob300_card *card, x86_core_base_machine_context *core)
{
    const x86_core_base_machine_memory_device_route high = {
        APP_MYOB300_CARD_HIGH_BASE, APP_MYOB300_CARD_HIGH_END - APP_MYOB300_CARD_HIGH_BASE,
        {app_myob300_card_read, app_myob300_card_write, app_myob300_card_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD, LIB_NULL
    };
    const x86_core_base_machine_memory_device_route placeholder = {
        0u, 1u, {app_myob300_card_read, app_myob300_card_write, app_myob300_card_query},
        X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_REPLACEMENT_PARTIAL, LIB_NULL
    };
    lib_status status;

    if (card->core != LIB_NULL) return LIB_STATUS_INVALID_STATE;
    card->high_route = card;
    status = x86_core_base_machine_install_memory_device_routes(core,
        &high, 1u, LIB_NULL, LIB_NULL, &card->high_route);
    if (status != LIB_STATUS_OK) return status;
    status = x86_core_base_machine_set_memory_read_span(core, &card->high_route, app_myob300_card_read_span);
    for (lib_size i = 0u; status == LIB_STATUS_OK && i < APP_MYOB300_CARD_LEGACY_ROUTE_COUNT; ++i) {
        card->legacy_routes[i] = card;
        status = x86_core_base_machine_install_memory_device_routes(core, &placeholder, 1u,
            LIB_NULL, LIB_NULL, &card->legacy_routes[i]);
        if (status == LIB_STATUS_OK)
            status = x86_core_base_machine_set_memory_read_span(core, &card->legacy_routes[i],
                app_myob300_card_read_span);
    }
    if (status == LIB_STATUS_OK) {
        card->core = core;
        app_myob300_card_reset(card);
        status = app_myob300_card_sync_ranges(card);
    }
    if (status != LIB_STATUS_OK) app_myob300_card_uninstall(card, core);
    return status;
}
