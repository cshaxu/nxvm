#ifndef TEST_NXVM_BOARD_AT_PARITY_REGISTRATION_FIXTURE_H
#define TEST_NXVM_BOARD_AT_PARITY_REGISTRATION_FIXTURE_H
#include "lib/types/scalar_interface.h"

void test_at_parity_reject_ports(lib_bool reject);
lib_bool test_at_parity_rejection_reached(void);
#endif
