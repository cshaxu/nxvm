#include "lib/types/test_interface.h"
#ifndef IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_MEDIA_H
#define IBMPC_MACHINE_TEST_RUNTIME_SUPPORT_MEDIA_H

#include "ibmpc-machine/media/fdd_interface.h"
#include "ibmpc-machine/media/hdd_interface.h"

/* Composition tests observe the same copied provider contract as controllers. */
static inline ibmpc_hardware_board_base_media_info ibmpc_machine_test_runtime_support_media_info(
    const ibmpc_hardware_board_base_media_provider *provider, void *context)
{
    ibmpc_hardware_board_base_media_info info = {0};
    ibmpc_hardware_board_base_media_result result = provider->query(context, &info);
    lib_test_assert(result == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_OK ||
        result == IBMPC_HARDWARE_BOARD_BASE_MEDIA_RESULT_ABSENT);
    (void)result;
    return info;
}

static inline ibmpc_hardware_board_base_media_info ibmpc_machine_test_runtime_support_fdd_info(ibmpc_machine_media_fdd *fdd)
{ return ibmpc_machine_test_runtime_support_media_info(ibmpc_machine_media_fdd_media_provider(), fdd); }

static inline ibmpc_hardware_board_base_media_info ibmpc_machine_test_runtime_support_hdd_info(ibmpc_machine_media_hdd *hdd)
{ return ibmpc_machine_test_runtime_support_media_info(ibmpc_machine_media_hdd_media_provider(), hdd); }

#endif
