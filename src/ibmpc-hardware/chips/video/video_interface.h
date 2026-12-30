/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_VIDEO_VIDEO_INTERFACE_H
#include "ibmpc-hardware/chips/video/video_values_interface.h"

typedef struct ibmpc_hardware_chips_video_device ibmpc_hardware_chips_video_device;

/* Execution owner lends a 64 KiB A0000 window until reset or replacement.
 * NULL resumes the original planar decode without touching its latches. */
void ibmpc_hardware_chips_video_set_window(ibmpc_hardware_chips_video_device *video, lib_u8 *window);

/* Copied bus-gating diagnostics for an execution-owner observation point.
 * Sampling has no indexed-register, latch, dirty-generation or frame effect.
 * cpu_memory_disabled is the processor RAM gate, not display blanking. */
typedef struct ibmpc_hardware_chips_video_bus_observation {
    lib_bool cpu_memory_disabled;
    lib_u8 graphics_miscellaneous;
    lib_u8 sequencer_reset;
    lib_bool vertical_interrupt;
} ibmpc_hardware_chips_video_bus_observation;

lib_status ibmpc_hardware_chips_video_observe_bus(const ibmpc_hardware_chips_video_device *video,
    ibmpc_hardware_chips_video_bus_observation *out_observation);
typedef enum ibmpc_hardware_chips_video_register {
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_DATA,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_STATUS,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_LIGHTPEN_RESET,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_LIGHTPEN_SET,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_EXTERNAL_CONTROL,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_AUXILIARY_CONTROL,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_READ_INDEX,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_WRITE_INDEX,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_MODE,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_RESET,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_SET,
    IBMPC_HARDWARE_CHIPS_VIDEO_REGISTER_VGA_MISC_READ = 26,
} ibmpc_hardware_chips_video_register;

typedef enum ibmpc_hardware_chips_video_memory_region {
    IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_CGA,
    IBMPC_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR
} ibmpc_hardware_chips_video_memory_region;

/* One caller owns execution. Configuration precedes runtime use; this component
 * does not register board routes. Memory readers are borrowed for each capture.
 * Values and snapshots are copied; no mutable layout or host service is exposed.
 * Reset retains configuration, clears VRAM and retains the established CRTC rules.
 * Register reads preserve the supplied byte when the selected operation is inactive.
 * Configured EGA indexed controls are write-only; direct reads return
 * UNSUPPORTED without modifying the supplied byte. Board read routes are absent.
 * Mixed CRTC data ports remain readable for their readable indices. Other
 * indices supply no data and preserve the caller's bus value, as inactive
 * routes do; Video does not define a physical open-bus value.
 * Backing-memory capture failure is not a successful frame publication. */
lib_status ibmpc_hardware_chips_video_register_read(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_register port_id, lib_u8 *out_value);
lib_status ibmpc_hardware_chips_video_register_write(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_register port_id, lib_u8 value);
lib_status ibmpc_hardware_chips_video_configure_ega_personality(ibmpc_hardware_chips_video_device *adapter,
    ibmpc_hardware_chips_video_ega_personality personality);
lib_status ibmpc_hardware_chips_video_configure_vga(ibmpc_hardware_chips_video_device *adapter);
void ibmpc_hardware_chips_video_reset(ibmpc_hardware_chips_video_device *adapter);
lib_status ibmpc_hardware_chips_video_configure_text_glyphs(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_text_glyph_config *config);
/* Return the current vertical IRQ level, including on a zero-tick advance. */
lib_bool ibmpc_hardware_chips_video_advance(ibmpc_hardware_chips_video_device *adapter, lib_u64 elapsed_ticks);
/* Same logical reference-clock units as advance. Enhanced non-VGA raster
 * models one reference tick as eight master dots; character width and divide
 * apply internally, with deadline rounded up and phase remainder retained.
 * This normalization does not qualify a physical oscillator. The next event
 * is an eligible IRQ edge or captured text cursor/character blink update. With neither,
 * returns UNSUPPORTED and preserves out_ticks. */
lib_status ibmpc_hardware_chips_video_ticks_until_event(const ibmpc_hardware_chips_video_device *video, lib_u64 *out_ticks);
lib_status ibmpc_hardware_chips_video_configure_text_timing(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_text_timing *timing);
typedef struct ibmpc_hardware_chips_video_cga_memory ibmpc_hardware_chips_video_cga_memory;
extern const ibmpc_hardware_chips_video_cga_memory ibmpc_hardware_chips_video_cga_aperture;
lib_status ibmpc_hardware_chips_video_configure_cga_memory(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_cga_memory *memory);
lib_status ibmpc_hardware_chips_video_configure_ega_sequencer(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_ega_sequencer_config *config);
lib_status ibmpc_hardware_chips_video_configure_ega_controllers(ibmpc_hardware_chips_video_device *adapter,
    const ibmpc_hardware_chips_video_ega_controller_config *config);
lib_i32 ibmpc_hardware_chips_video_ega_aperture_contains(const ibmpc_hardware_chips_video_device *adapter,
    lib_u32 physical, lib_size bytes);
/* Copy the masked RGB palette without touching VGA indexes or frame state. */
void ibmpc_hardware_chips_video_copy_dac(const ibmpc_hardware_chips_video_device *adapter, lib_u32 rgb[IBMPC_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES]);
void ibmpc_hardware_chips_video_observe_snapshot(const ibmpc_hardware_chips_video_device *adapter,
    lib_u8 acknowledged_generation_valid,
    lib_u64 acknowledged_generation,
    ibmpc_hardware_chips_video_snapshot_observation *out_observation);
/* OK publishes a complete copy. UNSUPPORTED has no representable frame.
 * Every failure preserves the destination and capture acknowledgement. */
lib_status ibmpc_hardware_chips_video_capture_snapshot_from(ibmpc_hardware_chips_video_device *adapter, const ibmpc_hardware_chips_video_memory_reader *memory,
    ibmpc_hardware_chips_video_snapshot *out_snapshot);
lib_status ibmpc_hardware_chips_video_create(ibmpc_hardware_chips_video_device **out_video);
void ibmpc_hardware_chips_video_destroy(ibmpc_hardware_chips_video_device *video);
lib_status ibmpc_hardware_chips_video_memory_read(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_memory_region region,
    lib_u32 address, lib_u8 *destination, lib_size bytes);
/* Serialized observation of the same CPU-visible bytes, without updating
 * planar read latches. It does not perform a guest memory cycle. */
lib_status ibmpc_hardware_chips_video_memory_inspect(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_memory_region region,
    lib_u32 address, lib_u8 *destination, lib_size bytes);
lib_status ibmpc_hardware_chips_video_memory_write(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_memory_region region,
    lib_u32 address, const lib_u8 *source, lib_size bytes);
lib_status ibmpc_hardware_chips_video_memory_query(ibmpc_hardware_chips_video_device *video, ibmpc_hardware_chips_video_memory_region region,
    lib_u32 address, lib_size bytes, lib_bool write);
void ibmpc_hardware_chips_video_notify_memory_write(ibmpc_hardware_chips_video_device *video, lib_u32 address, lib_size bytes);
#endif
