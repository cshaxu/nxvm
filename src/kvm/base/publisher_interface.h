#ifndef KVM_PUBLISHER_INTERFACE_H
#define KVM_PUBLISHER_INTERFACE_H

#include "lib/base/sync_interface.h"
#include "kvm/base/window_frame_interface.h"
#include "kvm/base/console_frame_interface.h"

/* One producer, independent readers. Keep alive until all three quiesce. */
typedef struct kvm_publisher {
    kvm_frame_exchange *frames;
    kvm_frame_exchange *console_frames;
    lib_status (*console_status_source)(void *context, kvm_text_frame *frame);
    void *console_status_context;
    lib_bool fixed_console_status;
    base_sync_mutex *frame_lock;
    lib_u32 published_frame_sequence;
    lib_u32 published_console_sequence;
    lib_u32 published_frame_run_generation;
    enum { KVM_PUBLICATION_NONE, KVM_PUBLICATION_TEXT, KVM_PUBLICATION_GRAPHICS } published_frame_kind;
} kvm_publisher;

lib_status kvm_publisher_initialize(kvm_publisher *publisher);
void kvm_publisher_dispose(kvm_publisher *publisher);
kvm_frame_output kvm_publisher_output(kvm_publisher *publisher);

/* Install before starting the executor. The optional graphics-mode Console
 * producer fills an independent four-slot page only for graphics.
 * A fixed notice is produced once per uninterrupted graphics run. Dynamic
 * sources produce every graphics frame. Context lives until producer shutdown.
 * The callback performs no UI I/O. */
void kvm_publisher_set_console_status_source(kvm_publisher *publisher,
    lib_status (*produce)(void *context, kvm_text_frame *frame), void *context, lib_bool fixed);
/* Latest Console content, unchanged across repeated fixed status frames. */
lib_u32 kvm_publisher_console_sequence(kvm_publisher *publisher);
/* Every generation, including zero, requires a matching live publication.
 * Missing or stale metadata leaves both outputs unchanged. */
lib_bool kvm_publisher_read_presentation(kvm_publisher *publisher,
    lib_u32 run_generation, lib_u32 *out_sequence, lib_bool *out_graphics);
/* Explicit diagnostic copy into zero-initialized, caller-owned storage, not
 * presentation transport. Missing/stale publication leaves it unchanged;
 * allocation failure may empty it. Release it with kvm_window_frame_release.
 * Content, sequence and route are one snapshot. */
lib_bool kvm_publisher_copy_published_frame(kvm_publisher *publisher, lib_u32 run_generation,
    kvm_window_frame_storage *destination);

#endif
