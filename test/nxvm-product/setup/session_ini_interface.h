#ifndef NXVM_PRODUCT_TEST_SETUP_SESSION_INI_INTERFACE_H
#define NXVM_PRODUCT_TEST_SETUP_SESSION_INI_INTERFACE_H

#include "lib/types/atomic_interface.h"
#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/board-base/media_interface.h"
#include "nxvm-machine/media/media_interface.h"
#include "nxvm-machine/runtime/machine_interface.h"
#include "nxvm-product/composition/ini_interface.h"

typedef struct nxvm_product_test_setup_ini_session nxvm_product_test_setup_ini_session;

typedef lib_status (*nxvm_product_test_setup_ini_session_overlay_transform)(
    nxvm_product_test_setup_ini_session *session, void *opaque);

struct nxvm_product_test_setup_ini_session {
    nxvm_product_composition_request request;
    nxvm_machine_runtime_instance *session;
    emulator_machine *emulator_machine;
    lib_atomic_u32 paused_count;
    nxvm_product_test_setup_ini_session_overlay_transform transform;
    void *transform_opaque;
};

/* The integration boundary accepts one ini request. VM opens declared
 * external media as discard-only sparse overlays; tests never alter assets. */
lib_i32 nxvm_product_test_setup_ini_session_assets_present(
    const nxvm_product_composition_request *request);
lib_status nxvm_product_test_setup_ini_session_open(const char *directory,
    const char *file_name, nxvm_product_test_setup_ini_session *out_session);
lib_status nxvm_product_test_setup_ini_session_open_with_overlay_transform(const char *directory,
    const char *file_name, nxvm_product_test_setup_ini_session_overlay_transform transform,
    void *opaque, nxvm_product_test_setup_ini_session *out_session);
lib_status nxvm_product_test_setup_ini_session_overlay_read(const nxvm_product_test_setup_ini_session *session,
    nxvm_hardware_board_base_media_id id, void **out_bytes, lib_size *out_count);
lib_status nxvm_product_test_setup_ini_session_overlay_write(nxvm_product_test_setup_ini_session *session,
    nxvm_hardware_board_base_media_id id, const void *bytes, lib_size byte_count);
lib_status nxvm_product_test_setup_ini_session_restart(nxvm_product_test_setup_ini_session *session);
/* Integration uses the same composed Common executor as the product whenever
 * a test drives a running guest.  Direct Core loops remain for owner-local
 * controller tests that deliberately do not submit host input. */
lib_status nxvm_product_test_setup_ini_session_start(nxvm_product_test_setup_ini_session *session);
lib_i32 nxvm_product_test_setup_ini_session_wait_for_state(const nxvm_product_test_setup_ini_session *session,
    emulator_machine_state state, lib_u32 milliseconds);
lib_status nxvm_product_test_setup_ini_session_pause(nxvm_product_test_setup_ini_session *session,
    lib_u32 milliseconds);
lib_status nxvm_product_test_setup_ini_session_resume(nxvm_product_test_setup_ini_session *session,
    lib_u32 milliseconds);
/* Wait for a new completed pause, never the pre-resume PAUSED state. */
lib_status nxvm_product_test_setup_ini_session_resume_until_paused(nxvm_product_test_setup_ini_session *session,
    lib_u32 milliseconds);
lib_status nxvm_product_test_setup_ini_session_reset(nxvm_product_test_setup_ini_session *session,
    lib_u32 milliseconds);
void nxvm_product_test_setup_ini_session_close(nxvm_product_test_setup_ini_session *session);

#endif
