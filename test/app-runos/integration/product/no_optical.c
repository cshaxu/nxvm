#include "storage/optical_interface.h"

// Diskless firmware and monitor probes must never boot a host DVD.
lib_size __wrap_app_runos_storage_optical_discover(app_runos_storage_optical *drives, lib_size capacity, lib_bool usb)
{
    (void)drives;
    (void)capacity;
    (void)usb;
    return 0;
}
