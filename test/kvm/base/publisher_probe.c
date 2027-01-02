#include "publisher_probe_interface.h"
#include "../../lib/base/sync_probe_interface.h"
#include "kvm/base/publisher.c"

void kvm_base_test_fail_publisher(void)
{
    lib_base_test_sync.fail_mutex_at = lib_base_test_sync.mutex_ordinal + 1u;
    lib_base_test_sync.mutex_failure = LIB_STATUS_NO_MEMORY;
}
