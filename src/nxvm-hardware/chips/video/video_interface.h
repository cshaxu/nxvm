/* Copyright 2012-2026 Neko. */
#ifndef NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_VIDEO_VIDEO_INTERFACE_H
#include "nxvm-hardware/chips/video/video_values_interface.h"

typedef struct nxvm_hardware_chips_video_device nxvm_hardware_chips_video_device;

/* Execution owner lends a 64 KiB A0000 window until reset or replacement.
 * NULL resumes the original planar decode without touching its latches. */
void nxvm_hardware_chips_video_set_window(nxvm_hardware_chips_video_device *video, lib_u8 *window);

/* Copied bus-gating diagnostics for an execution-owner observation point.
 * Sampling has no indexed-register, latch, dirty-generation or frame effect.
 * cpu_memory_disabled is the processor RAM gate, not display blanking. */
typedef struct nxvm_hardware_chips_video_bus_observation {
    lib_bool cpu_memory_disabled;
    lib_u8 graphics_miscellaneous;
    lib_u8 sequencer_reset;
    lib_bool vertical_interrupt;
} nxvm_hardware_chips_video_bus_observation;

lib_status nxvm_hardware_chips_video_observe_bus(const nxvm_hardware_chips_video_device *video,
    nxvm_hardware_chips_video_bus_observation *out_observation);
typedef enum nxvm_hardware_chips_video_register {
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_INDEX,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_CRTC_DATA,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_STATUS,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_LIGHTPEN_RESET,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MONO_LIGHTPEN_SET,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_ATTRIBUTE_DATA,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_EXTERNAL_CONTROL,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_INDEX,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_SEQUENCER_DATA,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_AUXILIARY_CONTROL,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_READ_INDEX,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_WRITE_INDEX,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_DAC_DATA,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_INDEX,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_GRAPHICS_DATA,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_INDEX,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_CRTC_DATA,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_MODE,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_STATUS,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_RESET,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_COLOR_LIGHTPEN_SET,
    NXVM_HARDWARE_CHIPS_VIDEO_REGISTER_VGA_MISC_READ = 26,
} nxvm_hardware_chips_video_register;

typedef enum nxvm_hardware_chips_video_memory_region {
    NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_CGA,
    NXVM_HARDWARE_CHIPS_VIDEO_MEMORY_PLANAR
} nxvm_hardware_chips_video_memory_region;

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
lib_status nxvm_hardware_chips_video_register_read(nxvm_hardware_chips_video_device *adapter,
    nxvm_hardware_chips_video_register port_id, lib_u8 *out_value);
lib_status nxvm_hardware_chips_video_register_write(nxvm_hardware_chips_video_device *adapter,
    nxvm_hardware_chips_video_register port_id, lib_u8 value);
lib_status nxvm_hardware_chips_video_configure_ega_personality(nxvm_hardware_chips_video_device *adapter,
    nxvm_hardware_chips_video_ega_personality personality);
lib_status nxvm_hardware_chips_video_configure_vga(nxvm_hardware_chips_video_device *adapter);
void nxvm_hardware_chips_video_reset(nxvm_hardware_chips_video_device *adapter);
lib_status nxvm_hardware_chips_video_configure_text_glyphs(nxvm_hardware_chips_video_device *adapter,
    const nxvm_hardware_chips_video_text_glyph_config *config);
/* Return the current vertical IRQ level, including on a zero-tick advance. */
lib_bool nxvm_hardware_chips_video_advance(nxvm_hardware_chips_video_device *adapter, lib_u64 elapsed_ticks);
/* Same logical reference-clock units as advance. Enhanced non-VGA raster
 * models one reference tick as eight master dots; character width and divide
 * apply internally, with deadline rounded up and phase remainder retained.
 * This normalization does not qualify a physical oscillator. The next event
 * is an eligible IRQ edge or captured text cursor/character blink update. With neither,
 * returns UNSUPPORTED and preserves out_ticks. */
lib_status nxvm_hardware_chips_video_ticks_until_event(const nxvm_hardware_chips_video_device *video, lib_u64 *out_ticks);
lib_status nxvm_hardware_chips_video_configure_text_timing(nxvm_hardware_chips_video_device *adapter,
    const nxvm_hardware_chips_video_text_timing *timing);
typedef struct nxvm_hardware_chips_video_cga_memory nxvm_hardware_chips_video_cga_memory;
extern const nxvm_hardware_chips_video_cga_memory nxvm_hardware_chips_video_cga_aperture;
lib_status nxvm_hardware_chips_video_configure_cga_memory(nxvm_hardware_chips_video_device *adapter,
    const nxvm_hardware_chips_video_cga_memory *memory);
lib_status nxvm_hardware_chips_video_configure_ega_sequencer(nxvm_hardware_chips_video_device *adapter,
    const nxvm_hardware_chips_video_ega_sequencer_config *config);
lib_status nxvm_hardware_chips_video_configure_ega_controllers(nxvm_hardware_chips_video_device *adapter,
    const nxvm_hardware_chips_video_ega_controller_config *config);
lib_i32 nxvm_hardware_chips_video_ega_aperture_contains(const nxvm_hardware_chips_video_device *adapter,
    lib_u32 physical, lib_size bytes);
/* Copy the masked RGB palette without touching VGA indexes or frame state. */
void nxvm_hardware_chips_video_copy_dac(const nxvm_hardware_chips_video_device *adapter, lib_u32 rgb[NXVM_HARDWARE_CHIPS_VIDEO_PALETTE_ENTRIES]);
void nxvm_hardware_chips_video_observe_snapshot(const nxvm_hardware_chips_video_device *adapter,
    lib_u8 acknowledged_generation_valid,
    lib_u64 acknowledged_generation,
    nxvm_hardware_chips_video_snapshot_observation *out_observation);
/* OK publishes a complete copy. UNSUPPORTED has no representable frame.
 * Every failure preserves the destination and capture acknowledgement. */
lib_status nxvm_hardware_chips_video_capture_snapshot_from(nxvm_hardware_chips_video_device *adapter, const nxvm_hardware_chips_video_memory_reader *memory,
    nxvm_hardware_chips_video_snapshot *out_snapshot);
lib_status nxvm_hardware_chips_video_create(nxvm_hardware_chips_video_device **out_video);
void nxvm_hardware_chips_video_destroy(nxvm_hardware_chips_video_device *video);
lib_status nxvm_hardware_chips_video_memory_read(nxvm_hardware_chips_video_device *video, nxvm_hardware_chips_video_memory_region region,
    lib_u32 address, lib_u8 *destination, lib_size bytes);
/* Serialized observation of the same CPU-visible bytes, without updating
 * planar read latches. It does not perform a guest memory cycle. */
lib_status nxvm_hardware_chips_video_memory_inspect(nxvm_hardware_chips_video_device *video, nxvm_hardware_chips_video_memory_region region,
    lib_u32 address, lib_u8 *destination, lib_size bytes);
lib_status nxvm_hardware_chips_video_memory_write(nxvm_hardware_chips_video_device *video, nxvm_hardware_chips_video_memory_region region,
    lib_u32 address, const lib_u8 *source, lib_size bytes);
lib_status nxvm_hardware_chips_video_memory_query(nxvm_hardware_chips_video_device *video, nxvm_hardware_chips_video_memory_region region,
    lib_u32 address, lib_size bytes, lib_bool write);
void nxvm_hardware_chips_video_notify_memory_write(nxvm_hardware_chips_video_device *video, lib_u32 address, lib_size bytes);
#endif
