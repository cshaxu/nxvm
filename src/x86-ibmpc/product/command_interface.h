#ifndef X86_IBMPC_PRODUCT_COMMAND_H
#define X86_IBMPC_PRODUCT_COMMAND_H

#include "emulator/product/monitor_interface.h"
#include "emulator/session/session_interface.h"
#include "emulator/machine/machine_interface.h"
#include "x86-debug/product/debug_interface.h"
#include "lib/kvm-base/hotkey_interface.h"

#define X86_IBMPC_PRODUCT_COMMAND_TEXT_CAPACITY 2048u
#define X86_IBMPC_PRODUCT_COMMAND_PATH_CAPACITY 1024u

/* Emulator lexes Monitor commands once; Apps own their parameter meanings.
 * Session owns monitor admission, prompt timing and lifecycle dispatch; an
 * App extension can only recognize and complete its own command through the
 * copied Emulator result. */
typedef lib_bool (*x86_ibmpc_product_command_extension_submit)(void *context,
    emulator_machine *machine, emulator_session_machine_state state,
    const char *name, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out);

/* Emulator Product recognizes the shared snapshot grammar. The selected App
 * owns the machine image and supplies its already-parsed SAVE/LOAD operation. */
typedef lib_bool (*x86_ibmpc_product_command_snapshot_submit)(void *context,
    emulator_machine *machine, emulator_product_monitor_command command,
    emulator_session_machine_state state, const emulator_product_monitor_arguments *arguments,
    emulator_session_command_result *out);

typedef struct x86_ibmpc_product_hotkey {
    emulator_product_help_row help;
    /* A zero key describes an existing App-owned input path. */
    kvm_hotkey_registration registration;
} x86_ibmpc_product_hotkey;

typedef lib_bool (*x86_ibmpc_product_hotkey_submit)(void *context,
    emulator_machine *machine, emulator_session_machine_state state,
    const char *identifier, emulator_session_command_result *out);

typedef struct x86_ibmpc_product_command_extensions {
    void *context;
    x86_ibmpc_product_command_extension_submit submit;
    x86_ibmpc_product_command_snapshot_submit submit_snapshot;
    /* Command rows only: Product supplies the title, canonical rows, blank
     * separators and shared hotkey section around this App-owned middle. */
    emulator_product_help_map help;
    /* Borrowed until the Product run finishes. */
    const x86_ibmpc_product_hotkey *hotkeys;
    lib_size hotkey_count;
    x86_ibmpc_product_hotkey_submit submit_hotkey;
} x86_ibmpc_product_command_extensions;

/* Product CLI state and callbacks; composition installs these directly. */
/* The app chooses its CLI. Session continues owning dispatch and Console I/O. */
typedef struct x86_ibmpc_product_command_context {
    emulator_machine *machine;
    x86_debug *debug;
    lib_bool debug_active;
    char debug_prompt[X86_DEBUG_PROMPT_CAPACITY];
    emulator_product_monitor_provider monitor;
    kvm_hotkey_registry hotkey_registry;
    emulator_product_help_row hotkey_help[KVM_HOTKEY_CAPACITY];
    x86_ibmpc_product_command_extensions extensions;
} x86_ibmpc_product_command_context;

lib_status x86_ibmpc_product_keyboard_configure(x86_ibmpc_product_command_context *command);
lib_status x86_ibmpc_product_command_initialize(x86_ibmpc_product_command_context *command,
    emulator_machine *machine,
    const x86_ibmpc_product_command_extensions *extensions);
void x86_ibmpc_product_command_dispose(x86_ibmpc_product_command_context *command);
void x86_ibmpc_product_command_provider_submit_line(void *opaque,
    emulator_session_machine_state state, const char *line,
    emulator_session_command_result *out_result);
void x86_ibmpc_product_command_provider_note_runtime(void *opaque,
    emulator_session_machine_state prior, emulator_session_machine_state completed,
    emulator_session_command_result *out_result);

#endif
