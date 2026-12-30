#ifndef NXVM_BACKEND_INTERFACE_H
#define NXVM_BACKEND_INTERFACE_H

#include "lib/types/scalar_interface.h"

/* Native C ABI. Change the revision with any incompatible A or launch layout.
 * The host owns every borrowed string until synchronous launch returns. */
#define NXVM_BACKEND_ABI 1u

typedef struct nxvm_backend_pair {
    const char *section;
    const char *key; /* NULL on each section header, including empty sections. */
    const char *value;
} nxvm_backend_pair;

typedef struct nxvm_backend_request {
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
    lib_u32 abi;
    const char *identity;
    lib_i32 (*launch)(const nxvm_backend_request *request);
} nxvm_backend_descriptor;

typedef const nxvm_backend_descriptor *(*nxvm_backend_query_fn)(void);

const nxvm_backend_descriptor *nxvm_backend_query(void);

#define NXVM_BACKEND_DEFINE(id, fn) \
    __declspec(dllexport) const nxvm_backend_descriptor *nxvm_backend_query(void); \
    const nxvm_backend_descriptor *nxvm_backend_query(void) \
    { \
        static const nxvm_backend_descriptor descriptor = { \
            sizeof(nxvm_backend_descriptor), NXVM_BACKEND_ABI, (id), (fn) \
        }; \
        return &descriptor; \
    }

#endif
