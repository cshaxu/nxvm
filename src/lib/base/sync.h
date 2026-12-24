#ifndef LIB_BASE_SYNC_H
#define LIB_BASE_SYNC_H

#include "lib/base/sync_interface.h"

/* First member of the selected platform task; one allocation owns both. */
struct lib_base_sync_task {
    lib_base_sync_event *cancellation;
    lib_base_sync_task_entry entry;
    void *context;
};

lib_status lib_base_sync_platform_event_create(lib_bool manual_reset,
    lib_base_sync_event **out_event);
lib_base_sync_wait_result lib_base_sync_platform_event_wait_many(
    lib_base_sync_event *const *events, lib_u32 event_count,
    lib_u32 timeout_milliseconds, lib_u32 *out_event_index);
lib_status lib_base_sync_platform_task_create(lib_base_sync_task_entry entry,
    void *context, lib_base_sync_event *cancellation, lib_base_sync_task **out_task);
lib_status lib_base_sync_platform_task_join(lib_base_sync_task *task, lib_bool wait);
lib_status lib_base_sync_platform_task_destroy(lib_base_sync_task *task);

#endif
