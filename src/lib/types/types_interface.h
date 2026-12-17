#ifndef LIB_TYPES_INTERFACE_H
#define LIB_TYPES_INTERFACE_H

#include "lib/types/scalar.h"
#include <stdlib.h>
#include <string.h>

/* Immediate process termination: no atexit callbacks or ordinary cleanup. */
#define lib_process_exit_immediate _Exit

static inline lib_uptr lib_pointer_to_uptr(const void *pointer)
{ return (lib_uptr)pointer; }

static inline void *lib_uptr_to_pointer(lib_uptr value)
{ return (void *)value; }

/* Cross-platform C runtime vocabulary.  These functions deliberately expose
 * no platform handle, product state, or I/O policy. */
static inline void *lib_memory_set(void *destination, lib_i32 value,
    lib_size byte_count)
{ return memset(destination, (int)value, byte_count); }

static inline void *lib_memory_copy(void *destination, const void *source,
    lib_size byte_count)
{ return memcpy(destination, source, byte_count); }

static inline void *lib_memory_move(void *destination, const void *source,
    lib_size byte_count)
{ return memmove(destination, source, byte_count); }

static inline lib_i32 lib_compare_sign(int result)
{ return (result > 0) - (result < 0); }

static inline lib_i32 lib_memory_compare(const void *left, const void *right,
    lib_size byte_count)
{ return lib_compare_sign(memcmp(left, right, byte_count)); }

static inline const void *lib_memory_find(const void *bytes, lib_i32 value,
    lib_size byte_count)
{ return memchr(bytes, (int)value, byte_count); }

static inline lib_size lib_text_length(const char *text)
{ return strlen(text); }

static inline lib_i32 lib_text_compare(const char *left, const char *right)
{ return lib_compare_sign(strcmp(left, right)); }

static inline lib_i32 lib_text_compare_n(const char *left, const char *right,
    lib_size byte_count)
{ return lib_compare_sign(strncmp(left, right, byte_count)); }

static inline char *lib_text_find_character(const char *text, lib_i32 value)
{ return (char *)strchr(text, (int)value); }

static inline char *lib_text_token(char *text, const char *delimiters)
{ return strtok(text, delimiters); }

static inline char *lib_text_find_substring(const char *text,
    const char *needle)
{ return (char *)strstr(text, needle); }

static inline char *lib_text_copy(char *destination, const char *source)
{ return strcpy(destination, source); }

static inline void *lib_allocate(lib_size byte_count)
{ return malloc(byte_count); }

static inline void *lib_allocate_zero(lib_size count, lib_size byte_count)
{ return calloc(count, byte_count); }

static inline void *lib_reallocate(void *memory, lib_size byte_count)
{ return realloc(memory, byte_count); }

static inline void lib_release(void *memory)
{ free(memory); }

#include "lib/types/atomic_interface.h"

#endif
