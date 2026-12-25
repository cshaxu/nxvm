#ifndef APP_MYOB300_CARD_IDENTITY_H
#define APP_MYOB300_CARD_IDENTITY_H

#include "lib/types/scalar_interface.h"

lib_bool app_myob300_card_identity_matches(const lib_u8 *bytes, lib_size byte_count);

#endif
