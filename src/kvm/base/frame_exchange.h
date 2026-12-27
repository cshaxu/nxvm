#ifndef KVM_BASE_FRAME_EXCHANGE_H
#define KVM_BASE_FRAME_EXCHANGE_H

#include "kvm/base/frame_exchange_interface.h"

/* Only the publisher owns this pair. Both handles share a lock and are
 * destroyed via primary after both consumers stop. The second reader uses a
 * view into the primary slot, or its own independent auxiliary stream. */
lib_status kvm_base_frame_exchange_create_pair(lib_size size, kvm_base_frame_exchange_retire retire,
    lib_size auxiliary_size, kvm_base_frame_exchange_retire auxiliary_retire,
    kvm_base_frame_exchange **out_primary, kvm_base_frame_exchange **out_secondary);
/* Supply the borrowed view, the auxiliary writer, or null to clear. A fixed
 * auxiliary page needs no update while only the primary image changes. */
void kvm_base_frame_exchange_publish_pair(kvm_base_frame_exchange *primary, const void *view, lib_bool update);

#endif
