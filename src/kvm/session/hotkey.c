#include "kvm/session/session_interface.h"
#include "lib/types/text_interface.h"

kvm_session_action kvm_session_classify_hotkey(const lib_u8 *identifier)
{
    const char *id = (const char *)identifier;
    if (lib_text_compare(id, KVM_TYPES_TOGGLE_INTERFACE) == 0) return KVM_SESSION_ACTION_INTERFACE;
    if (lib_text_compare(id, KVM_TYPES_TOGGLE_FULLSCREEN) == 0) return KVM_SESSION_ACTION_FULLSCREEN;
    if (lib_text_compare(id, KVM_TYPES_RELEASE_MOUSE) == 0) return KVM_SESSION_ACTION_RELEASE_MOUSE;
    return KVM_SESSION_ACTION_UNHANDLED;
}
