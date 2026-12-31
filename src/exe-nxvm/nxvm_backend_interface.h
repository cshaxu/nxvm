#ifndef NXVM_BACKEND_INTERFACE_H
#define NXVM_BACKEND_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Native C ABI. Change the revision with any incompatible A or launch layout.
 * The host owns every borrowed string until synchronous launch returns. */
#define NXVM_BACKEND_ABI "0.5.623.6"

typedef struct nxvm_backend_pair {
    const char *section;
    const char *key; /* NULL on each section header, including empty sections. */
    const char *value;
} nxvm_backend_pair;

struct emulator_machine;
struct emulator_product_machine;
struct emulator_session_command_provider;
struct kvm_base_hotkey_registry;
struct exe_nxvm_host;

/* The command context must point to the backend's Monitor provider.
 * Only configure borrows the emulator. Pair every attempt with unconfigure
 * when supplied. Machine destruction remains with its original owner. */
typedef struct nxvm_backend_definition {
    const struct emulator_product_machine *machine;
    lib_status (*configure)(void *context, struct emulator_machine *machine,
        struct emulator_session_command_provider *command,
        struct kvm_base_hotkey_registry *hotkeys);
    void (*unconfigure)(void *context);
    void *context;
    lib_u32 pause_key; /* Zero when the product provides its own dispatch. */
    lib_bool whp;
    lib_bool auto_start;
    lib_bool prefer_monitor;
    lib_bool adaptive;
    lib_bool keep_capture;
} nxvm_backend_definition;

typedef struct nxvm_backend_product {
    const struct exe_nxvm_host *host;
    const char *machine;
    lib_i32 (*run)(const struct exe_nxvm_host *host, const nxvm_backend_definition *definition);
    void (*show_banner)(const struct exe_nxvm_host *host, lib_bool whp);
    lib_u32 (*workspace)(void);
    lib_bool native_console;
} nxvm_backend_product;

typedef struct nxvm_backend_request {
    const nxvm_backend_product *product;
    lib_i32 argc;
    char **argv;
    const char *directory; /* Absolute, with trailing separator. */
    const nxvm_backend_pair *pairs; /* Backend sections only. The host owns [common]. */
    lib_size count;
} nxvm_backend_request;

typedef struct nxvm_backend_descriptor {
    lib_u32 size;
    char abi[24];
    const char *identity;
    const char *build_timestamp; /* Module provenance, never the product release. */
    lib_i32 (*launch)(const nxvm_backend_request *request);
} nxvm_backend_descriptor;

_Static_assert(sizeof(NXVM_BACKEND_ABI) <= sizeof(((nxvm_backend_descriptor *)0)->abi),
    "ABI revision must include the terminator");
_Static_assert(sizeof(nxvm_backend_pair) == 3 * sizeof(void *) &&
    sizeof(nxvm_backend_product) == 6 * sizeof(void *) &&
    sizeof(nxvm_backend_definition) == (sizeof(void *) == 8 ? 48 : 28) &&
    sizeof(nxvm_backend_request) == (sizeof(void *) == 8 ? 48 : 24) &&
    offsetof(nxvm_backend_request, pairs) == 4 * sizeof(void *) &&
    sizeof(nxvm_backend_descriptor) == (sizeof(void *) == 8 ? 56 : 40) &&
    offsetof(nxvm_backend_descriptor, identity) == (sizeof(void *) == 8 ? 32 : 28),
    "Review the native launch ABI before changing layout");

typedef const nxvm_backend_descriptor *(*nxvm_backend_query_fn)(void);

const nxvm_backend_descriptor *nxvm_backend_query(void);

#ifdef _WIN32
#define NXVM_BACKEND_EXPORT __declspec(dllexport)
#else
#define NXVM_BACKEND_EXPORT __attribute__((visibility("default")))
#endif

#define NXVM_BACKEND_DEFINE(id, fn) \
    NXVM_BACKEND_EXPORT const nxvm_backend_descriptor *nxvm_backend_query(void); \
    const nxvm_backend_descriptor *nxvm_backend_query(void) \
    { \
        static const nxvm_backend_descriptor descriptor = { \
            sizeof(nxvm_backend_descriptor), NXVM_BACKEND_ABI, (id), __DATE__ " " __TIME__, (fn) \
        }; \
        return &descriptor; \
    }

#endif
