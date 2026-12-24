/* Copyright 2012-2026 Neko. */
#include "lib/types/memory_interface.h"
#include "nxvm-hardware/board-base/vadp.h"
#include "x86-core-base/machine/port_interface.h"
#include "x86-core-base/machine/memory_interface.h"

static void nxvm_hardware_board_base_video_drive_interrupt(nxvm_hardware_board_base_vadp *adapter, lib_bool asserted)
{
    if (adapter->irq_source == LIB_NULL) return;
    if (asserted) nxvm_hardware_board_base_pic_irq_source_assert(adapter->irq_source);
    else nxvm_hardware_board_base_pic_irq_source_deassert(adapter->irq_source);
}

static void nxvm_hardware_board_base_video_refresh_interrupt(nxvm_hardware_board_base_vadp *adapter)
{
    nxvm_hardware_chips_video_bus_observation observation;

    if (adapter == LIB_NULL || !adapter->configured ||
        nxvm_hardware_chips_video_observe_bus(adapter->chip, &observation) != LIB_STATUS_OK) return;
    nxvm_hardware_board_base_video_drive_interrupt(adapter, observation.vertical_interrupt);
}

lib_status nxvm_hardware_board_base_vadp_create(x86_core_base_machine_context *machine, nxvm_hardware_board_base_vadp **out_adapter)
{
    nxvm_hardware_board_base_vadp *adapter;
    lib_status status;
    if (out_adapter == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_adapter = LIB_NULL;
    if (machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    adapter = lib_allocate_zero(1u, sizeof(*adapter));
    if (adapter == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    status = nxvm_hardware_board_base_vadp_initialize(adapter, machine);
    if (status != LIB_STATUS_OK) {
        lib_release(adapter);
        return status;
    }
    *out_adapter = adapter;
    return LIB_STATUS_OK;
}

void nxvm_hardware_board_base_vadp_destroy(nxvm_hardware_board_base_vadp *adapter)
{
    nxvm_hardware_board_base_vadp_finalize(adapter);
    lib_release(adapter);
}

void nxvm_hardware_board_base_vadp_reset(nxvm_hardware_board_base_vadp *adapter)
{
    if (adapter != LIB_NULL) {
        nxvm_hardware_chips_video_reset(adapter->chip);
        nxvm_hardware_board_base_video_refresh_interrupt(adapter);
    }
}

void nxvm_hardware_board_base_vadp_advance(nxvm_hardware_board_base_vadp *adapter, lib_u64 ticks)
{
    if (adapter == LIB_NULL || adapter->chip == LIB_NULL) return;
    const lib_bool asserted = nxvm_hardware_chips_video_advance(adapter->chip, ticks);
    if (adapter->configured) nxvm_hardware_board_base_video_drive_interrupt(adapter, asserted);
}

void nxvm_hardware_board_base_vadp_observe_snapshot(const nxvm_hardware_board_base_vadp *adapter,
    lib_u8 acknowledged_generation_valid, lib_u64 acknowledged_generation,
    nxvm_hardware_chips_video_snapshot_observation *out_observation)
{
    nxvm_hardware_chips_video_observe_snapshot(adapter == LIB_NULL ? LIB_NULL : adapter->chip,
        acknowledged_generation_valid, acknowledged_generation, out_observation);
}

typedef struct nxvm_hardware_board_base_video_port_route {
    lib_u16 address;
    lib_bool write;
} nxvm_hardware_board_base_video_port_route;

static const nxvm_hardware_board_base_video_port_route nxvm_hardware_board_base_cga_ports[] = {
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_DATA, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_MODE, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_COLOR, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_STATUS, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_CGA_LIGHTPEN_LATCH_RESET, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_CGA_LIGHTPEN_LATCH_SET, LIB_TRUE },
};

static const nxvm_hardware_board_base_video_port_route nxvm_hardware_board_base_ega_ports[] = {
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_MODE, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_COLOR, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_INDEX, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_DATA, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_INDEX, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_DATA, LIB_TRUE },
};

static const nxvm_hardware_board_base_video_port_route nxvm_hardware_board_base_generic_ports[] = {
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_EGA_INPUT_STATUS_0, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_EGA_MISCELLANEOUS_OUTPUT, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_EGA_FEATURE_CONTROL_MONO, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_EGA_FEATURE_CONTROL_COLOR, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_MONO_CRTC_INDEX, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_MONO_CRTC_DATA, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_MONO_CRTC_DATA, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_MONO_STATUS, LIB_FALSE },
};

static const nxvm_hardware_board_base_video_port_route nxvm_hardware_board_base_vga_ports[] = {
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_VGA_MISC_READ, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE_DATA_READ, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_INDEX, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_DATA, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_INDEX, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_DATA, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_MASK, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_MASK, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_READ_INDEX, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_READ_INDEX, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_WRITE_INDEX, LIB_TRUE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA, LIB_FALSE },
    { NXVM_HARDWARE_BOARD_BASE_VADP_PORT_VGA_DAC_DATA, LIB_TRUE },
};

static nxvm_hardware_chips_video_register nxvm_hardware_board_base_video_register(lib_u16 address)
{
    switch (address) {
    case 0x03b4u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX;
    case 0x03b5u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_DATA;
    case 0x03bau: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_STATUS;
    case 0x03bbu: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_LIGHTPEN_RESET;
    case 0x03bcu: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_LIGHTPEN_SET;
    case 0x03c0u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE;
    case 0x03c1u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA;
    case 0x03c2u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_EXTERNAL_CONTROL;
    case 0x03c4u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX;
    case 0x03c5u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA;
    case 0x03c6u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_AUXILIARY_CONTROL;
    case 0x03c7u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_READ_INDEX;
    case 0x03c8u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_WRITE_INDEX;
    case 0x03c9u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA;
    case 0x03ccu: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_VGA_MISC_READ;
    case 0x03ceu: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX;
    case 0x03cfu: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA;
    case 0x03d4u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX;
    case 0x03d5u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA;
    case 0x03d8u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MODE;
    case 0x03d9u: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR;
    case 0x03dau: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS;
    case 0x03dbu: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_RESET;
    case 0x03dcu: return NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_SET;
    default: return (nxvm_hardware_chips_video_register)-1;
    }
}

static lib_status nxvm_hardware_board_base_video_read(void *context, lib_u16 address, lib_u64 tick,
    lib_u32 *out_value)
{
    (void)tick;
    nxvm_hardware_board_base_vadp *adapter = context;
    lib_u8 value = (lib_u8)*out_value;
    lib_status status = nxvm_hardware_chips_video_register_read(adapter->chip,
        nxvm_hardware_board_base_video_register(address), &value);

    if (status == LIB_STATUS_OK) *out_value = (*out_value & ~0xffu) | value;
    return status;
}

static lib_status nxvm_hardware_board_base_video_write(void *context, lib_u16 address,
    lib_u8 access_bytes, lib_u32 value)
{
    nxvm_hardware_board_base_vadp *adapter = context;
    lib_status status = nxvm_hardware_chips_video_register_write(adapter->chip,
        nxvm_hardware_board_base_video_register(address), (lib_u8)value);

    /* VGA BIOS OUTW selects an indexed register and supplies its data.
     * The color route already exists before the board selects VGA. */
    if (status == LIB_STATUS_OK && access_bytes == 2u && adapter->vga_present &&
        (address == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX ||
         address == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_MONO_CRTC_INDEX ||
         address == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_INDEX ||
         address == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_INDEX))
        status = nxvm_hardware_chips_video_register_write(adapter->chip,
            nxvm_hardware_board_base_video_register(address + 1u), (lib_u8)(value >> 8u));
    if (status == LIB_STATUS_OK) nxvm_hardware_board_base_video_refresh_interrupt(adapter);
    return status;
}

static lib_size nxvm_hardware_board_base_append_ports(x86_core_base_machine_port_route *routes, lib_size offset,
    const nxvm_hardware_board_base_video_port_route *ports, lib_size count, nxvm_hardware_board_base_vadp *adapter)
{
    for (lib_size index = 0u; index < count; ++index) {
        routes[offset + index] = (x86_core_base_machine_port_route) {
            .address = ports[index].address,
            .read = ports[index].write ? LIB_NULL : nxvm_hardware_board_base_video_read,
            .write = ports[index].write ? nxvm_hardware_board_base_video_write : LIB_NULL,
            .owner = adapter};
    }
    return offset + count;
}

static lib_status nxvm_hardware_board_base_cga_read(void *context, lib_u32 address,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    return (observe_only ? nxvm_hardware_chips_video_memory_inspect : nxvm_hardware_chips_video_memory_read)(
        context, NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_CGA, address,
        (lib_u8 *)destination, bytes);
}

static lib_status nxvm_hardware_board_base_cga_write(void *context, lib_u32 address,
    lib_uptr source, lib_uptr bytes)
{
    return nxvm_hardware_chips_video_memory_write(context, NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_CGA, address,
        (const lib_u8 *)source, bytes);
}

static lib_status nxvm_hardware_board_base_cga_query(void *context, lib_u32 address,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ &&
        access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) return LIB_STATUS_UNSUPPORTED;
    return nxvm_hardware_chips_video_memory_query(context, NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_CGA, address,
        bytes, access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE);
}

static lib_status nxvm_hardware_board_base_planar_read(void *context, lib_u32 address,
    lib_uptr destination, lib_uptr bytes, lib_bool observe_only)
{
    return (observe_only ? nxvm_hardware_chips_video_memory_inspect : nxvm_hardware_chips_video_memory_read)(
        context, NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR, address,
        (lib_u8 *)destination, bytes);
}

static lib_status nxvm_hardware_board_base_planar_write(void *context, lib_u32 address,
    lib_uptr source, lib_uptr bytes)
{
    return nxvm_hardware_chips_video_memory_write(context, NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR, address,
        (const lib_u8 *)source, bytes);
}

static lib_status nxvm_hardware_board_base_planar_query(void *context, lib_u32 address,
    lib_uptr bytes, x86_core_base_machine_memory_access access)
{
    if (access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_READ &&
        access != X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE) return LIB_STATUS_UNSUPPORTED;
    return nxvm_hardware_chips_video_memory_query(context, NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR, address,
        bytes, access == X86_CORE_BASE_MACHINE_MEMORY_ACCESS_WRITE);
}

static void nxvm_hardware_board_base_notify_write(void *context, lib_u32 address, lib_uptr bytes)
{
    nxvm_hardware_chips_video_notify_memory_write(context, address, bytes);
}

lib_status nxvm_hardware_board_base_vadp_initialize(nxvm_hardware_board_base_vadp *adapter, x86_core_base_machine_context *machine)
{
    x86_core_base_machine_port_route routes[sizeof(nxvm_hardware_board_base_cga_ports) / sizeof(nxvm_hardware_board_base_cga_ports[0])];
    lib_status status;

    if (adapter == LIB_NULL || machine == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    lib_memory_set(adapter, 0u, sizeof(*adapter));
    status = nxvm_hardware_chips_video_create(&adapter->chip);
    if (status != LIB_STATUS_OK) return status;
    adapter->machine = machine;
    (void)nxvm_hardware_board_base_append_ports(routes, 0u, nxvm_hardware_board_base_cga_ports,
        sizeof(nxvm_hardware_board_base_cga_ports) / sizeof(nxvm_hardware_board_base_cga_ports[0]), adapter);
    status = x86_core_base_machine_install_port_routes(machine, routes,
        sizeof(routes) / sizeof(routes[0]));
    if (status != LIB_STATUS_OK) {
        nxvm_hardware_chips_video_destroy(adapter->chip);
        adapter->chip = LIB_NULL;
        adapter->machine = LIB_NULL;
    }
    return status;
}

static lib_i32 nxvm_hardware_board_base_display_ports_are_vadp(
    const nxvm_hardware_board_base_display_config *config)
{
    const nxvm_hardware_board_base_display_port_topology *ports;

    if (config == LIB_NULL) return LIB_FALSE;
    ports = &config->ports;
    if (ports->crtc_first != NXVM_HARDWARE_BOARD_BASE_VADP_PORT_CRTC_INDEX ||
        ports->crtc_last != NXVM_HARDWARE_BOARD_BASE_VADP_PORT_STATUS) return LIB_FALSE;
    return !config->ega_present ||
        (ports->attribute_first == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE &&
        ports->attribute_last == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_ATTRIBUTE_DATA_READ &&
        ports->sequencer_first == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_INDEX &&
        ports->sequencer_last == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_SEQUENCER_DATA &&
        ports->graphics_first == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_INDEX &&
        ports->graphics_last == NXVM_HARDWARE_BOARD_BASE_VADP_PORT_GRAPHICS_DATA);
}

lib_bool nxvm_hardware_board_base_vadp_config_is_valid(const nxvm_hardware_board_base_display_config *config)
{
    return nxvm_hardware_board_base_display_ports_are_vadp(config) &&
        config->vertical_irq < 16u && config->vertical_irq != 2u &&
        (config->vertical_irq == 0u || config->ega_present);
}

lib_status nxvm_hardware_board_base_vadp_configure(nxvm_hardware_board_base_vadp *adapter,
    const nxvm_hardware_board_base_display_config *config)
{
    nxvm_hardware_chips_video_device *candidate = LIB_NULL;
    x86_core_base_machine_memory_device_route memory_routes[2];
    lib_size memory_route_count = 0u;
    x86_core_base_machine_port_route routes[
        sizeof(nxvm_hardware_board_base_ega_ports) / sizeof(nxvm_hardware_board_base_ega_ports[0]) +
        sizeof(nxvm_hardware_board_base_generic_ports) / sizeof(nxvm_hardware_board_base_generic_ports[0]) +
        sizeof(nxvm_hardware_board_base_vga_ports) / sizeof(nxvm_hardware_board_base_vga_ports[0])];
    lib_size route_count = 0u;
    lib_status status;

    if (adapter == LIB_NULL || adapter->chip == LIB_NULL ||
        config == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (adapter->configured) return LIB_STATUS_INVALID_STATE;
    if (config->vga_present && (!config->ega_present ||
        config->ega_personality != NXVM_HARDWARE_CHIPS_VIDEO_EGA_PERSONALITY_GENERIC))
        return LIB_STATUS_INVALID_ARGUMENT;
    if (config->vertical_irq >= 16u || config->vertical_irq == 2u ||
        (config->vertical_irq != 0u && !config->ega_present)) return LIB_STATUS_INVALID_ARGUMENT;
    status = nxvm_hardware_chips_video_create(&candidate);
    if (status != LIB_STATUS_OK) return status;
    status = nxvm_hardware_chips_video_configure_text_timing(candidate, &config->text_timing);
    if (status == LIB_STATUS_OK)
        status = nxvm_hardware_chips_video_configure_text_glyphs(candidate, &config->text_glyphs);
    if (status == LIB_STATUS_OK && config->cga_memory)
        status = nxvm_hardware_chips_video_configure_cga_memory(candidate, config->cga_memory);
    if (status == LIB_STATUS_OK && config->ega_present) {
        status = nxvm_hardware_chips_video_configure_ega_sequencer(candidate, &config->ega_sequencer);
        if (status == LIB_STATUS_OK)
            status = nxvm_hardware_chips_video_configure_ega_controllers(candidate, &config->ega_controllers);
        if (status == LIB_STATUS_OK)
            status = nxvm_hardware_chips_video_configure_ega_personality(candidate, config->ega_personality);
    }
    if (status == LIB_STATUS_OK && config->vga_present)
        status = nxvm_hardware_chips_video_configure_vga(candidate);
    /* Prepare the complete chip before publishing either memory or ports. */
    if (status == LIB_STATUS_OK && config->cga_memory)
        memory_routes[memory_route_count++] = (x86_core_base_machine_memory_device_route) {
            .physical_start = NXVM_HARDWARE_BOARD_BASE_VADP_VIDEO_BASE,
            .bytes = NXVM_HARDWARE_BOARD_BASE_VADP_VIDEO_BYTES,
            .callbacks = {nxvm_hardware_board_base_cga_read, nxvm_hardware_board_base_cga_write, nxvm_hardware_board_base_cga_query},
            .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD,
            .failure = LIB_NULL};
    if (status == LIB_STATUS_OK && config->ega_present) {
        if (config->ega_sequencer.planar_ega)
            memory_routes[memory_route_count++] = (x86_core_base_machine_memory_device_route) {
                .physical_start = NXVM_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE,
                .bytes = NXVM_HARDWARE_BOARD_BASE_VADP_EGA_CPU_DECODE_BYTES,
                .callbacks = {nxvm_hardware_board_base_planar_read, nxvm_hardware_board_base_planar_write, nxvm_hardware_board_base_planar_query},
                .mode = X86_CORE_BASE_MACHINE_MEMORY_PROVIDER_STANDARD,
                .failure = LIB_NULL};
        route_count = nxvm_hardware_board_base_append_ports(routes, route_count, nxvm_hardware_board_base_ega_ports,
            sizeof(nxvm_hardware_board_base_ega_ports) / sizeof(nxvm_hardware_board_base_ega_ports[0]), adapter);
        route_count = nxvm_hardware_board_base_append_ports(routes, route_count, nxvm_hardware_board_base_generic_ports,
            sizeof(nxvm_hardware_board_base_generic_ports) / sizeof(nxvm_hardware_board_base_generic_ports[0]), adapter);
    }
    if (status == LIB_STATUS_OK && config->vga_present) {
        route_count = nxvm_hardware_board_base_append_ports(routes, route_count, nxvm_hardware_board_base_vga_ports,
            sizeof(nxvm_hardware_board_base_vga_ports) / sizeof(nxvm_hardware_board_base_vga_ports[0]), adapter);
    }
    /* Graphics register 6 selects a window within the full CPU decode. */
    static const x86_core_base_machine_memory_watch video_writes = {
        NXVM_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE,
        NXVM_HARDWARE_BOARD_BASE_VADP_EGA_APERTURE_BASE + NXVM_HARDWARE_BOARD_BASE_VADP_EGA_CPU_DECODE_BYTES - 1u,
        nxvm_hardware_board_base_notify_write};
    if (status == LIB_STATUS_OK && (memory_route_count != 0u || config->ega_present))
        status = x86_core_base_machine_install_memory_device_routes(adapter->machine,
            memory_routes, memory_route_count,
            config->ega_present ? &video_writes : LIB_NULL, LIB_NULL, candidate);
    if (status == LIB_STATUS_OK && route_count != 0u)
        status = x86_core_base_machine_install_port_routes(adapter->machine, routes, route_count);
    if (status != LIB_STATUS_OK) {
        (void)x86_core_base_machine_remove_memory_device_routes(adapter->machine, candidate);
        nxvm_hardware_chips_video_destroy(candidate);
        return status;
    }
    nxvm_hardware_chips_video_destroy(adapter->chip);
    adapter->chip = candidate;
    adapter->vga_present = config->vga_present;
    adapter->configured = LIB_TRUE;
    return LIB_STATUS_OK;
}

void nxvm_hardware_board_base_vadp_finalize(nxvm_hardware_board_base_vadp *adapter)
{
    if (adapter == LIB_NULL) return;
    nxvm_hardware_board_base_pic_irq_source_deassert(adapter->irq_source);
    if (adapter->machine != LIB_NULL)
        (void)x86_core_base_machine_remove_port_routes(adapter->machine, adapter);
    if (adapter->configured)
        (void)x86_core_base_machine_remove_memory_device_routes(adapter->machine, adapter->chip);
    nxvm_hardware_chips_video_destroy(adapter->chip);
    lib_memory_set(adapter, 0u, sizeof(*adapter));
}

static lib_status nxvm_hardware_board_base_read_backing(void *context, lib_u32 address,
    lib_u8 *destination, lib_size bytes)
{
    return x86_core_base_machine_memory_inspect(context, address, destination, bytes);
}

lib_status nxvm_hardware_board_base_vadp_observe_bus(const nxvm_hardware_board_base_vadp *adapter,
    nxvm_hardware_chips_video_bus_observation *out_observation)
{
    return adapter == LIB_NULL ? LIB_STATUS_INVALID_ARGUMENT :
        nxvm_hardware_chips_video_observe_bus(adapter->chip, out_observation);
}

lib_status nxvm_hardware_board_base_vadp_capture_snapshot(nxvm_hardware_board_base_vadp *adapter,
    nxvm_hardware_chips_video_snapshot *out_snapshot)
{
    const nxvm_hardware_chips_video_memory_reader reader = { nxvm_hardware_board_base_read_backing,
        adapter == LIB_NULL ? LIB_NULL : adapter->machine };

    if (adapter == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    return nxvm_hardware_chips_video_capture_snapshot_from(adapter->chip,
        adapter->machine == LIB_NULL ? LIB_NULL : &reader, out_snapshot);
}
