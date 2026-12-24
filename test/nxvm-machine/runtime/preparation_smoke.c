#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "nxvm-machine/runtime/preparation_interface.h"
#include "nxvm-machine/runtime/pc_at_preparation_interface.h"
#include "nxvm-hardware/board-base/pc_at_rom_interface.h"

static lib_status nxvm_machine_test_runtime_at_prepare_status;
static lib_u32 nxvm_machine_test_runtime_at_prepare_calls;
static lib_i32 nxvm_machine_test_runtime_accept_at_descriptor(const nxvm_hardware_board_base_pc_at_descriptor *descriptor)
{ return descriptor != LIB_NULL; }
static lib_status nxvm_machine_test_runtime_prepare_at_candidate(const nxvm_machine_runtime_config *config,
    nxvm_hardware_board_base_pc_at_plan_snapshot *profile, nxvm_machine_runtime_construction *construction)
{
    ++nxvm_machine_test_runtime_at_prepare_calls;
    lib_test_assert(config != LIB_NULL && profile != LIB_NULL && construction->profile.release != LIB_NULL);
    construction->floppy_kind = construction->media_kind = NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_1440K;
    if (nxvm_machine_test_runtime_at_prepare_status != LIB_STATUS_OK) return nxvm_machine_test_runtime_at_prepare_status;
    const nxvm_hardware_board_base_pc_at_descriptor descriptor = {
        .identity = "preparation-at", .cpu_profile = X86_CORE_BASE_CPU_PROFILE_80386,
        .ticks_per_instruction = 1u, .default_memory_bytes = (2u * 1024u * 1024u),
        .fdc_bounce_segment = 0x600u, .kbc_aux_absent = LIB_TRUE,
        .port_leaves = nxvm_hardware_board_at_port_leaves, .port_leaf_count = NXVM_HARDWARE_BOARD_AT_PORT_LEAF_COUNT,
        .routes = nxvm_hardware_board_at_routes_without_aux, .route_count = 4u,
        .firmware_services = nxvm_hardware_board_base_pc_at_firmware_services, .firmware_service_count = 13u,
        .cmos = {.floppy_type = 0x40u}, .fdc_installed_mask = 1u, .fdc_double_sided_mask = 1u,
        .fdc_cylinder_count = {80u}, .fdc_ready_mask = 1u, .validate = nxvm_machine_test_runtime_accept_at_descriptor
    };
    lib_status status = nxvm_hardware_board_base_pc_at_values_create(&descriptor,
        X86_CORE_BASE_CPU_PROFILE_DEFAULT, X86_CORE_BASE_FPU_PROFILE_NONE, &profile->values);
    if (status == LIB_STATUS_OK) status = nxvm_hardware_board_base_pc_at_snapshot_copy(profile, &descriptor,
        descriptor.identity, 0x40u);
    return status;
}

static void nxvm_machine_test_runtime_pc_at_preparation_contract(void)
{
    static lib_u8 bios[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES];
    static lib_u8 low[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES / 2u];
    static lib_u8 high[NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES / 2u];
    const nxvm_machine_runtime_config single = {.bios_count = 1u};
    nxvm_machine_runtime_assets assets = {.bios = {{bios, sizeof(bios)}}};
    nxvm_machine_runtime_construction candidate = {0};
    for (lib_size i = 0u; i < sizeof(bios); ++i) bios[i] = (lib_u8)i;
    lib_test_assert(nxvm_machine_runtime_pc_at_construction_create(&single, &assets, LIB_NULL, &candidate) == LIB_STATUS_INVALID_ARGUMENT);
    nxvm_machine_test_runtime_at_prepare_status = LIB_STATUS_UNSUPPORTED;
    lib_test_assert(nxvm_machine_runtime_pc_at_construction_create(&single, &assets, nxvm_machine_test_runtime_prepare_at_candidate, &candidate) == LIB_STATUS_UNSUPPORTED &&
        candidate.profile.context == LIB_NULL);
    nxvm_machine_test_runtime_at_prepare_status = LIB_STATUS_OK;
    assets.bios[0].bytes = sizeof(bios) - 1u;
    lib_test_assert(nxvm_machine_runtime_pc_at_construction_create(&single, &assets, nxvm_machine_test_runtime_prepare_at_candidate, &candidate) == LIB_STATUS_INVALID_ARGUMENT &&
        candidate.profile.context == LIB_NULL);
    assets.bios[0].bytes = sizeof(bios);
    lib_test_assert(nxvm_machine_runtime_pc_at_construction_create(&single, &assets, nxvm_machine_test_runtime_prepare_at_candidate, &candidate) == LIB_STATUS_OK);
    lib_test_assert(candidate.core_config.memory_bytes == 2u * 1024u * 1024u &&
        candidate.memory_reconfigurable && candidate.floppy_slot_count == 1u &&
        candidate.floppy_kind == NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_1440K &&
        !candidate.hdc_present && candidate.fixed_disk_slot_count == 0u);
    const nxvm_hardware_board_base_external_pc_at_rom_context *rom = candidate.firmware_context;
    lib_test_assert(rom != LIB_NULL && rom->image != bios && lib_memory_compare(rom->image, bios, sizeof(bios)) == 0);
    bios[17] ^= 0xffu;
    lib_test_assert(rom->image[17] == 17u && candidate.firmware_provider == nxvm_hardware_board_base_external_pc_at_rom_provider());
    candidate.profile.release(candidate.profile.context);
    for (lib_size i = 0u; i < sizeof(low); ++i) { low[i] = 0x12u; high[i] = 0x34u; }
    const nxvm_machine_runtime_config split = {.bios_count = 2u};
    assets = (nxvm_machine_runtime_assets){.bios = {{low, sizeof(low)}, {high, sizeof(high)}}};
    lib_test_assert(nxvm_machine_runtime_pc_at_construction_create(&split, &assets, nxvm_machine_test_runtime_prepare_at_candidate, &candidate) == LIB_STATUS_OK);
    rom = candidate.firmware_context;
    for (lib_size i = 0u; i < NXVM_HARDWARE_BOARD_BASE_EXTERNAL_PC_AT_ROM_BYTES; ++i)
        lib_test_assert(rom->image[i] == (i % 2u == 0u ? 0x12u : 0x34u));
    candidate.profile.release(candidate.profile.context);
    lib_test_assert(nxvm_machine_test_runtime_at_prepare_calls == 4u);
}

static void nxvm_machine_test_runtime_release_candidate(void *context)
{
    lib_size *releases = context;

    ++*releases;
}

static void nxvm_machine_test_runtime_finishing(void)
{
    static lib_u8 font[NXVM_MACHINE_RUNTIME_TEXT_CHARACTER_GENERATOR_BYTES];
    lib_u8 seed[NXVM_MACHINE_RUNTIME_CMOS_SEED_BYTES];
    lib_u8 extended_seed[NXVM_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES];
    const nxvm_machine_runtime_config config = {0};
    const nxvm_machine_runtime_assets absent = {0};
    nxvm_machine_runtime_assets assets = {0};
    nxvm_machine_runtime_construction candidate = {0}, published;
    lib_size releases = 0u;

    for (lib_size index = 0u; index < sizeof(seed); ++index) seed[index] = (lib_u8)index;
    for (lib_size index = 0u; index < sizeof(extended_seed); ++index)
        extended_seed[index] = (lib_u8)(index ^ 0xa5u);
    for (lib_size index = 0u; index < sizeof(font); ++index)
        font[index] = (lib_u8)(index ^ (index >> 8u));
    candidate.profile = (nxvm_machine_runtime_profile_binding){.context = &releases, .release = nxvm_machine_test_runtime_release_candidate};
    lib_test_assert(nxvm_machine_runtime_construction_begin(&config, &absent, &published) == LIB_STATUS_OK);
    lib_test_assert(nxvm_machine_runtime_construction_finish(&candidate, &config, &absent,
        LIB_STATUS_OK, &published) == LIB_STATUS_OK && releases == 0u);
    lib_test_assert(!published.cmos_seed_present && !published.text_glyphs.present);
    published.profile.release(published.profile.context);
    lib_test_assert(releases == 1u);

    assets.cmos_seed = (nxvm_machine_runtime_asset_bytes){seed, sizeof(seed)};
    assets.font = (nxvm_machine_runtime_asset_bytes){font, sizeof(font)};
    lib_test_assert(nxvm_machine_runtime_construction_begin(&config, &assets, &published) == LIB_STATUS_OK);
    lib_test_assert(nxvm_machine_runtime_construction_finish(&candidate, &config, &assets,
        LIB_STATUS_OK, &published) == LIB_STATUS_OK && releases == 1u);
    lib_test_assert(published.cmos_seed_present && published.text_glyphs.present);
    lib_test_assert(published.cmos_seed_bytes == sizeof(seed));
    lib_test_assert(lib_memory_compare(published.cmos_seed, seed, sizeof(seed)) == 0);
    for (lib_size character = 0u; character < NXVM_HARDWARE_CHIPS_VIDEO_TEXT_GLYPH_COUNT; ++character) {
        lib_test_assert(lib_memory_compare(&published.text_glyphs.bytes[character * 16u],
            &font[character * 8u], 8u) == 0);
        lib_test_assert(lib_memory_compare(&published.text_glyphs.bytes[character * 16u + 8u],
            &font[NXVM_MACHINE_RUNTIME_TEXT_GLYPH_ROW_PLANE_BYTES + character * 8u], 8u) == 0);
    }
    published.profile.release(published.profile.context);
    lib_test_assert(releases == 2u);

    assets.cmos_seed = (nxvm_machine_runtime_asset_bytes){extended_seed, sizeof(extended_seed)};
    lib_test_assert(nxvm_machine_runtime_construction_begin(&config, &assets, &published) == LIB_STATUS_OK);
    lib_test_assert(nxvm_machine_runtime_construction_finish(&candidate, &config, &assets,
        LIB_STATUS_OK, &published) == LIB_STATUS_OK && releases == 2u);
    lib_test_assert(published.cmos_seed_present &&
        published.cmos_seed_bytes == sizeof(extended_seed));
    lib_test_assert(lib_memory_compare(published.cmos_seed, extended_seed,
        sizeof(extended_seed)) == 0);
    published.profile.release(published.profile.context);
    lib_test_assert(releases == 3u);
}

static void nxvm_machine_test_runtime_failures(void)
{
    lib_u8 byte = 0u;
    const struct {
        nxvm_machine_runtime_asset_bytes seed;
        nxvm_machine_runtime_asset_bytes font;
        lib_status preparation;
        lib_bool second_floppy;
    } cases[] = {
        {{LIB_NULL, 1u}, {LIB_NULL, 0u}, LIB_STATUS_OK, LIB_FALSE},
        {{&byte, 0u}, {LIB_NULL, 0u}, LIB_STATUS_OK, LIB_FALSE},
        {{&byte, NXVM_MACHINE_RUNTIME_CMOS_SEED_BYTES - 1u}, {LIB_NULL, 0u}, LIB_STATUS_OK, LIB_FALSE},
        {{&byte, NXVM_MACHINE_RUNTIME_CMOS_SEED_BYTES + 1u}, {LIB_NULL, 0u}, LIB_STATUS_OK, LIB_FALSE},
        {{&byte, NXVM_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES - 1u}, {LIB_NULL, 0u}, LIB_STATUS_OK, LIB_FALSE},
        {{&byte, NXVM_MACHINE_RUNTIME_EXTENDED_CMOS_SEED_BYTES + 1u}, {LIB_NULL, 0u}, LIB_STATUS_OK, LIB_FALSE},
        {{LIB_NULL, 0u}, {LIB_NULL, 1u}, LIB_STATUS_OK, LIB_FALSE},
        {{LIB_NULL, 0u}, {&byte, 0u}, LIB_STATUS_OK, LIB_FALSE},
        {{LIB_NULL, 0u}, {&byte, NXVM_MACHINE_RUNTIME_TEXT_CHARACTER_GENERATOR_BYTES - 1u}, LIB_STATUS_OK, LIB_FALSE},
        {{LIB_NULL, 0u}, {&byte, NXVM_MACHINE_RUNTIME_TEXT_CHARACTER_GENERATOR_BYTES + 1u}, LIB_STATUS_OK, LIB_FALSE},
        {{LIB_NULL, 0u}, {LIB_NULL, 0u}, LIB_STATUS_UNSUPPORTED, LIB_FALSE},
        {{LIB_NULL, 0u}, {LIB_NULL, 0u}, LIB_STATUS_OK, LIB_TRUE}
    };
    nxvm_machine_runtime_config config = {0};
    nxvm_machine_runtime_assets assets = {0};
    nxvm_machine_runtime_construction published = {0};
    lib_size releases = 0u;

    for (lib_size index = 0u; index < (sizeof(cases) / sizeof(cases[0u])); ++index) {
        nxvm_machine_runtime_construction candidate = {.floppy_slot_count = 1u,
            .profile = {.context = &releases, .release = nxvm_machine_test_runtime_release_candidate}};
        config.floppy_image[1u] = cases[index].second_floppy ? "second" : LIB_NULL;
        assets.cmos_seed = cases[index].seed;
        assets.font = cases[index].font;
        published = candidate;
        lib_test_assert(nxvm_machine_runtime_construction_finish(&candidate, &config, &assets,
            cases[index].preparation, &published) ==
            (cases[index].preparation == LIB_STATUS_OK ? LIB_STATUS_INVALID_ARGUMENT : cases[index].preparation));
        lib_test_assert(releases == index + 1u && published.profile.context == LIB_NULL &&
            published.profile.release == LIB_NULL && !published.cmos_seed_present && !published.text_glyphs.present);
    }
    assets = (nxvm_machine_runtime_assets){0};
    config = (nxvm_machine_runtime_config){.floppy_image = {LIB_NULL, "second"}};
    nxvm_machine_runtime_construction candidate = {.floppy_slot_count = 2u,
        .profile = {.context = &releases, .release = nxvm_machine_test_runtime_release_candidate}};
    lib_test_assert(nxvm_machine_runtime_construction_finish(&candidate, &config, &assets,
        LIB_STATUS_OK, &published) == LIB_STATUS_OK && releases == (sizeof(cases) / sizeof(cases[0u])));
    published.profile.release(published.profile.context);
    published = candidate;
    lib_test_assert(nxvm_machine_runtime_construction_begin(LIB_NULL, &assets, &published) ==
        LIB_STATUS_INVALID_ARGUMENT && published.profile.context == LIB_NULL);
    published = candidate;
    lib_test_assert(nxvm_machine_runtime_construction_begin(&config, LIB_NULL, &published) ==
        LIB_STATUS_INVALID_ARGUMENT && published.profile.context == LIB_NULL);
    config.fixed_disk_image[1u] = "second";
    lib_test_assert(nxvm_machine_runtime_construction_begin(&config, &assets, &published) == LIB_STATUS_OK);
    lib_test_assert(nxvm_machine_runtime_construction_begin(&config, &assets, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
    published = candidate;
    lib_test_assert(nxvm_machine_runtime_construction_finish(LIB_NULL, &config, &assets,
        LIB_STATUS_OK, &published) == LIB_STATUS_INVALID_ARGUMENT && published.profile.context == LIB_NULL);
    const lib_size prior = releases;
    lib_test_assert(nxvm_machine_runtime_construction_finish(&candidate, LIB_NULL, &assets,
        LIB_STATUS_OK, &published) == LIB_STATUS_INVALID_ARGUMENT && releases == prior + 1u);
    lib_test_assert(nxvm_machine_runtime_construction_finish(&candidate, &config, LIB_NULL,
        LIB_STATUS_OK, &published) == LIB_STATUS_INVALID_ARGUMENT && releases == prior + 2u);
    lib_test_assert(nxvm_machine_runtime_construction_finish(&candidate, &config, &assets,
        LIB_STATUS_OK, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT && releases == prior + 3u);
}

static void nxvm_machine_test_runtime_floppy_policy(void)
{
    const nxvm_hardware_board_base_floppy_kind kinds[] = {NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_1440K,
        NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_1200K, NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K, NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_720K};
    const nxvm_machine_runtime_floppy_format formats[] = {NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_1440K,
        NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_1200K, NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_360K, NXVM_MACHINE_RUNTIME_FLOPPY_FORMAT_720K};
    const lib_u32 masks[] = {15u, (1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_1200K) |
        (1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K), 1u << NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K};
    const nxvm_hardware_board_base_floppy_kind defaults[] = {NXVM_HARDWARE_BOARD_BASE_FLOPPY_35_1440K,
        NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_1200K, NXVM_HARDWARE_BOARD_BASE_FLOPPY_525_360K};

    for (lib_size policy = 0u; policy < (sizeof(masks) / sizeof(masks[0u])); ++policy) {
        nxvm_hardware_board_base_floppy_kind selected;
        lib_test_assert(nxvm_machine_runtime_floppy_select(LIB_NULL, defaults[policy], masks[policy],
            &selected) == LIB_STATUS_OK && selected == defaults[policy]);
        for (lib_size index = 0u; index < (sizeof(kinds) / sizeof(kinds[0u])); ++index) {
            const nxvm_machine_runtime_config config = {.floppy_format = formats[index]};
            const lib_bool eligible = (masks[policy] & (1u << kinds[index])) != 0u;
            selected = (nxvm_hardware_board_base_floppy_kind)99;
            lib_test_assert(nxvm_machine_runtime_floppy_select(&config, defaults[policy], masks[policy], &selected) ==
                (eligible ? LIB_STATUS_OK : LIB_STATUS_INVALID_ARGUMENT));
            lib_test_assert(selected == (eligible ? kinds[index] : (nxvm_hardware_board_base_floppy_kind)99));
        }
    }
    const nxvm_machine_runtime_config invalid = {.floppy_format = (nxvm_machine_runtime_floppy_format)99};
    nxvm_hardware_board_base_floppy_kind selected;
    lib_test_assert(nxvm_machine_runtime_floppy_select(&invalid, kinds[0], 15u, &selected) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(nxvm_machine_runtime_floppy_select(LIB_NULL, (nxvm_hardware_board_base_floppy_kind)99, 15u, &selected) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(nxvm_machine_runtime_floppy_select(LIB_NULL, kinds[0], 0u, &selected) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(nxvm_machine_runtime_floppy_select(LIB_NULL, kinds[0], 15u, LIB_NULL) == LIB_STATUS_INVALID_ARGUMENT);
}

lib_i32 main(void)
{
    lib_u8 source[2u] = {1u, 2u}, copy[2u] = {0};

    lib_test_assert(nxvm_machine_runtime_asset_copy(copy, sizeof(copy), (nxvm_machine_runtime_asset_bytes){source, sizeof(source)}) == LIB_STATUS_OK);
    lib_test_assert(lib_memory_compare(copy, source, sizeof(copy)) == 0);
    lib_test_assert(nxvm_machine_runtime_asset_copy(copy, sizeof(copy), (nxvm_machine_runtime_asset_bytes){source, 1u}) == LIB_STATUS_INVALID_ARGUMENT);
    lib_test_assert(nxvm_machine_runtime_asset_copy(LIB_NULL, sizeof(copy), (nxvm_machine_runtime_asset_bytes){source, sizeof(source)}) == LIB_STATUS_INVALID_ARGUMENT);
    nxvm_machine_test_runtime_finishing();
    nxvm_machine_test_runtime_failures();
    nxvm_machine_test_runtime_floppy_policy();
    nxvm_machine_test_runtime_pc_at_preparation_contract();
    return 0;
}
