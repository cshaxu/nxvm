#ifndef TEST_NXVM_PORT_ASSEMBLY_FIXTURE_H
#define TEST_NXVM_PORT_ASSEMBLY_FIXTURE_H
#include "lib/types/scalar_interface.h"
#include "nxvm-hardware/board-base/hdc_config_interface.h"
#include "nxvm-hardware/board-base/machine_board_interface.h"

typedef struct port_assembly_probe_state {
    lib_u32 value;
    lib_u64 read_tick;
    lib_u32 reads;
    lib_bool inconsistent_tick;
} port_assembly_probe_state;

lib_status port_assembly_read(void *owner, lib_u16 port, lib_u64 tick,
    lib_u32 *out_value);
lib_status port_assembly_write(void *owner, lib_u16 port,
    lib_u8 access_bytes, lib_u32 value);

lib_i32 port_assembly_fresh_default_create(void);
lib_i32 port_assembly_port_b_time(void);
lib_i32 port_assembly_dma_byte_lanes(void);
lib_i32 port_assembly_create_failure(void);
lib_i32 port_assembly_pit_transaction(void);
lib_i32 port_assembly_pic_transaction(void);
typedef lib_status (*test_port_assembly_profile_attach)(
    nxvm_hardware_board_base_state *board, lib_bool reject_ports);
lib_i32 port_assembly_fdc_transaction(lib_bool fail_chip);
lib_i32 port_assembly_rtc_transaction(void);
lib_i32 port_assembly_rtc_collision(void);
lib_i32 port_assembly_port_b_transaction(test_port_assembly_profile_attach attach);
lib_i32 port_assembly_hdc_transaction(nxvm_hardware_board_base_hdc_protocol protocol,
    lib_bool fail_chip, lib_bool busy_dma, lib_bool busy_port);
#endif
