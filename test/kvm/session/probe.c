#include "probe_interface.h"
#include "../window/probe_interface.h"
#include "lib/types/test_interface.h"

lib_u64 kvm_session_test_window(kvm_session *session)
{
    lib_test_assert(kvm_session_create_window(session, "test", LIB_FALSE) == LIB_STATUS_OK);
    return kvm_window_test_probe.identity;
}

void kvm_session_test_viewport(kvm_types_window_viewport viewport)
{
    kvm_window_test_viewport(viewport);
}

void kvm_session_test_fill_controls(void)
{
    kvm_window_test_fill_queue();
}
