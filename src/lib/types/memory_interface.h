#ifndef LIB_TYPES_MEMORY_INTERFACE_H
#define LIB_TYPES_MEMORY_INTERFACE_H

#include "lib/types/scalar_interface.h"
#include <stdlib.h>
#include <string.h>

#define lib_memory_set memset
#define lib_memory_copy memcpy
#define lib_memory_move memmove

static inline lib_i32 lib_memory_compare(const void *left, const void *right,
    lib_size byte_count)
{ return lib_compare_sign(memcmp(left, right, byte_count)); }

static inline const void *lib_memory_find(const void *bytes, lib_i32 value,
    lib_size byte_count)
{ return memchr(bytes, (int)value, byte_count); }

static inline void *lib_allocate(lib_size byte_count)
{ return malloc(byte_count); }

static inline void *lib_allocate_zero(lib_size count, lib_size byte_count)
{ return calloc(count, byte_count); }

static inline void *lib_reallocate(void *memory, lib_size byte_count)
{ return realloc(memory, byte_count); }

static inline void lib_release(void *memory)
{ free(memory); }

#endif
