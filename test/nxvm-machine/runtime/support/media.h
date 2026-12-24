#include "lib/types/test_interface.h"
#ifndef NXVM_MACHINE_TEST_RUNTIME_SUPPORT_MEDIA_H
#define NXVM_MACHINE_TEST_RUNTIME_SUPPORT_MEDIA_H

#include "nxvm-machine/media/fdd_interface.h"
#include "nxvm-machine/media/hdd_interface.h"

/* Composition tests observe the same copied provider contract as controllers. */
static inline nxvm_hardware_board_base_media_info nxvm_machine_test_runtime_support_media_info(
    const nxvm_hardware_board_base_media_provider *provider, void *context)
{
    nxvm_hardware_board_base_media_info info = {0};
    nxvm_hardware_board_base_media_result result = provider->query(context, &info);
    lib_test_assert(result == NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        result == NXVM_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT);
    (void)result;
    return info;
}

static inline nxvm_hardware_board_base_media_info nxvm_machine_test_runtime_support_fdd_info(nxvm_machine_media_fdd *fdd)
{ return nxvm_machine_test_runtime_support_media_info(nxvm_machine_media_fdd_media_provider(), fdd); }

static inline nxvm_hardware_board_base_media_info nxvm_machine_test_runtime_support_hdd_info(nxvm_machine_media_hdd *hdd)
{ return nxvm_machine_test_runtime_support_media_info(nxvm_machine_media_hdd_media_provider(), hdd); }

#endif
