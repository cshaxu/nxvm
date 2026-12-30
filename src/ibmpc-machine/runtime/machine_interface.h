#ifndef IBMPC_MACHINE_RUNTIME_MACHINE_INTERFACE_H
#define IBMPC_MACHINE_RUNTIME_MACHINE_INTERFACE_H
#include "lib/types/scalar_interface.h"


#include "ibmpc-machine/runtime/input_interface.h"
#include "ibmpc-hardware/board-base/rom_validation_interface.h"
#include "emulator/machine/machine_interface.h"
#include "lib/storage/medium_interface.h"
#include "ibmpc-machine/runtime/speed_interface.h"

typedef struct ibmpc_machine_runtime_instance ibmpc_machine_runtime_instance;

typedef struct ibmpc_machine_runtime_reset_vector {
    lib_u16 cs;
    lib_u16 ip;
} ibmpc_machine_runtime_reset_vector;

/* Copied monitor facts.  The product formats these facts; ibmpc-machine/runtime never
 * writes monitor text or exposes its Core, media or control objects. */
typedef struct ibmpc_machine_runtime_information {
    x86_core_base_cpu_profile cpu_profile;
    x86_core_base_fpu_profile configured_fpu;
    lib_bool host_service;
    lib_size memory_bytes;
    lib_size floppy_image_bytes;
    lib_bool floppy_media_inserted;
    lib_bool fixed_disk_present;
    lib_u32 fixed_disk_cylinders;
    lib_size fixed_disk_image_bytes;
    lib_bool fixed_disk_media_connected;
    lib_bool external_firmware;
    lib_bool active;
    lib_bool fault_valid;
    lib_u32 fault_detail;
    lib_u32 fault_linear_pc;
    lib_bool fault_exception_valid;
    lib_u32 fault_exception_mask;
    lib_u32 fault_exception_code;
    lib_u16 fault_exception_cs;
    lib_u32 fault_exception_eip;
    const char *cpu_name; /* Static name of the reported CPU profile. */
} ibmpc_machine_runtime_information;

/* With three non-LIB_NULL arguments, construction.profile ownership transfers
 * on entry, including failure. Missing arguments do not transfer ownership.
 * The output stays LIB_NULL until the full creation/reset transaction succeeds. */
lib_status ibmpc_machine_runtime_create(const ibmpc_machine_runtime_config *config,
    const ibmpc_machine_runtime_construction *construction, ibmpc_machine_runtime_instance **out_session);
/* A failed release retains the whole session for a destroy retry. */
lib_status ibmpc_machine_runtime_destroy(ibmpc_machine_runtime_instance *session);
/* ibmpc-machine/runtime supplies this value-only driver; App composition owns the Common
 * machine it constructs from it. */
lib_status ibmpc_machine_runtime_describe_emulator_driver(ibmpc_machine_runtime_instance *session,
    emulator_machine_driver *out_driver);
/* App binds its Common owner before lifecycle requests.  Passing LIB_NULL revokes
 * that non-owning link during ordered teardown. */
lib_status ibmpc_machine_runtime_bind_emulator_machine(ibmpc_machine_runtime_instance *session,
    emulator_machine *emulator_machine);
/* Caller ensures quiescence; a bound Emulator machine is rejected. Bytes
 * 00h--0Dh are zero; the live RTC retains ownership of those registers. */
lib_status ibmpc_machine_runtime_capture_cmos(ibmpc_machine_runtime_instance *session,
    lib_u8 *bytes, lib_size byte_count);
/* Capture RTC register values at the same unbound, quiescent boundary. */
lib_status ibmpc_machine_runtime_capture_rtc(ibmpc_machine_runtime_instance *session,
    lib_u8 *bytes, lib_size byte_count);
lib_status ibmpc_machine_runtime_reconfigure_memory(ibmpc_machine_runtime_instance *session,
    lib_size memory_bytes);
lib_status ibmpc_machine_runtime_get_speed(const ibmpc_machine_runtime_instance *session,
    ibmpc_machine_runtime_speed *out_speed);
lib_status ibmpc_machine_runtime_set_speed(ibmpc_machine_runtime_instance *session, ibmpc_machine_runtime_speed speed);
lib_i32 ibmpc_machine_runtime_insert_fdd(ibmpc_machine_runtime_instance *session, const char *path);
lib_i32 ibmpc_machine_runtime_eject_fdd(ibmpc_machine_runtime_instance *session);
lib_status ibmpc_machine_runtime_get_reset_vector(const ibmpc_machine_runtime_instance *session,
    ibmpc_machine_runtime_reset_vector *out_vector);
lib_status ibmpc_machine_runtime_get_information(const ibmpc_machine_runtime_instance *session,
    ibmpc_machine_runtime_information *out_information);
#endif
