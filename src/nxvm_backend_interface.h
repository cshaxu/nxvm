#ifndef NXVM_BACKEND_INTERFACE_H
#define NXVM_BACKEND_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Native C ABI. Change the revision with any incompatible A or launch layout.
 * The host owns every borrowed string until synchronous launch returns. */
#define NXVM_BACKEND_ABI "0.5.621.1.1"

typedef struct nxvm_backend_pair {
    const char *section;
    const char *key; /* NULL on each section header, including empty sections. */
    const char *value;
} nxvm_backend_pair;

/* Immutable UI identity supplied by the executable for one launch. */
typedef struct nxvm_backend_product {
    const char *name;
    const char *banner;
    const char *build_timestamp;
    const char *machine;
    void (*show_banner)(const struct nxvm_backend_product *product, lib_bool whp);
    void (*show_machine)(const char *machine, lib_bool whp);
} nxvm_backend_product;

typedef struct nxvm_backend_request {
    const nxvm_backend_product *product;
    lib_i32 argc;
    char **argv;
    const char *directory; /* Absolute, with trailing separator. */
    const char *ini_path;
    const nxvm_backend_pair *pairs;
    lib_size count;
    /* -1 means unspecified. Display selects console (0) or window (1). */
    lib_i32 console_control;
    lib_i32 display;
    lib_i32 initial_full_screen;
} nxvm_backend_request;

typedef struct nxvm_backend_descriptor {
    lib_u32 size;
    char abi[24];
    const char *identity;
    const char *build_timestamp; /* DLL provenance, never the product release. */
    lib_i32 (*launch)(const nxvm_backend_request *request);
} nxvm_backend_descriptor;

_Static_assert(sizeof(NXVM_BACKEND_ABI) <= sizeof(((nxvm_backend_descriptor *)0)->abi),
    "ABI revision must include the terminator");
_Static_assert(sizeof(nxvm_backend_pair) == 3 * sizeof(void *) &&
    sizeof(nxvm_backend_product) == 6 * sizeof(void *) &&
    sizeof(nxvm_backend_request) == (sizeof(void *) == 8 ? 72 : 40) &&
    offsetof(nxvm_backend_request, pairs) == 5 * sizeof(void *) &&
    sizeof(nxvm_backend_descriptor) == (sizeof(void *) == 8 ? 56 : 40) &&
    offsetof(nxvm_backend_descriptor, identity) == (sizeof(void *) == 8 ? 32 : 28),
    "Review the Windows launch ABI before changing layout");

typedef const nxvm_backend_descriptor *(*nxvm_backend_query_fn)(void);

const nxvm_backend_descriptor *nxvm_backend_query(void);

#define NXVM_BACKEND_DEFINE(id, fn) \
    __declspec(dllexport) const nxvm_backend_descriptor *nxvm_backend_query(void); \
    const nxvm_backend_descriptor *nxvm_backend_query(void) \
    { \
        static const nxvm_backend_descriptor descriptor = { \
            sizeof(nxvm_backend_descriptor), NXVM_BACKEND_ABI, (id), __DATE__ " " __TIME__, (fn) \
        }; \
        return &descriptor; \
    }

#endif
