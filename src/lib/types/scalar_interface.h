#ifndef LIB_TYPES_SCALAR_INTERFACE_H
#define LIB_TYPES_SCALAR_INTERFACE_H

#include <stddef.h>
#include <stdint.h>
#include <limits.h>

typedef uint8_t lib_u8;
typedef uint16_t lib_u16;
typedef uint32_t lib_u32;
typedef uint64_t lib_u64;
typedef int8_t lib_i8;
typedef int16_t lib_i16;
typedef int32_t lib_i32;
typedef int64_t lib_i64;
typedef size_t lib_size;
typedef intptr_t lib_iptr;
typedef uintptr_t lib_uptr;
typedef lib_u8 lib_bool;
typedef lib_i32 lib_status;

enum {
    LIB_STATUS_OK = 0,
    LIB_STATUS_INVALID_ARGUMENT = 1,
    LIB_STATUS_INVALID_STATE = 2,
    LIB_STATUS_UNSUPPORTED = 3,
    LIB_STATUS_NO_MEMORY = 4,
    LIB_STATUS_IO_ERROR = 5,
    LIB_STATUS_INTERNAL_ERROR = 6,
    LIB_STATUS_LIMIT_EXCEEDED = 7
};

#define LIB_FALSE 0
#define LIB_TRUE 1
#define LIB_NULL NULL
#define LIB_UINT8_MAX UINT8_MAX
#define LIB_UINT16_MAX UINT16_MAX
#define LIB_INT16_MAX INT16_MAX
#define LIB_INT16_MIN INT16_MIN
#define LIB_INT32_MAX INT32_MAX
#define LIB_INT32_MIN INT32_MIN
#define LIB_UINT32_MAX UINT32_MAX
#define LIB_UINT64_MAX UINT64_MAX
#define LIB_SIZE_MAX SIZE_MAX
#define LIB_UPTR_MAX UINTPTR_MAX
#define lib_offsetof(type, member) offsetof(type, member)

#if UINTPTR_MAX > UINT32_MAX
#define LIB_UPTR_IS_64_BIT 1
#else
#define LIB_UPTR_IS_64_BIT 0
#endif

_Static_assert(sizeof(lib_uptr) == sizeof(void *),
    "lib_uptr must preserve every object-pointer bit");

static inline lib_uptr lib_pointer_to_uptr(const void *pointer)
{ return (lib_uptr)pointer; }

static inline void *lib_uptr_to_pointer(lib_uptr value)
{ return (void *)value; }

static inline lib_i32 lib_compare_sign(int result)
{ return (result > 0) - (result < 0); }

#endif
