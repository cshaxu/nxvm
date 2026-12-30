#ifndef DLL_RUNOS_BOARD_PEER_H
#define DLL_RUNOS_BOARD_PEER_H

#include "lib/types/scalar_interface.h"

/* Caller supplies a full Ethernet frame buffer including room for a DHCP reply. */
lib_size dll_runos_board_peer(lib_u8 *frame, lib_size bytes);

#endif
