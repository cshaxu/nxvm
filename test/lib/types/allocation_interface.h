#ifndef LIB_TYPES_TEST_ALLOCATION_H
#define LIB_TYPES_TEST_ALLOCATION_H

#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

/* Scope observation to the including translation unit. Linked libraries and
 * other workers retain their own allocator. A zero ordinal never fails. */
static struct {
    lib_size attempts, fail_at, allocations, releases, bytes;
    lib_bool fail;
    const void *held[2];
} lib_types_test_memory;

static inline lib_size lib_types_test_live(void)
{ return lib_types_test_memory.allocations - lib_types_test_memory.releases; }

static inline void *lib_types_test_allocate(lib_size bytes)
{
    if (++lib_types_test_memory.attempts == lib_types_test_memory.fail_at ||
        lib_types_test_memory.fail) return LIB_NULL;
    void *memory = lib_allocate(bytes);
    if (memory) ++lib_types_test_memory.allocations;
    return memory;
}

static inline void *lib_types_test_zero(lib_size count, lib_size bytes)
{
    lib_types_test_memory.bytes = count * bytes;
    if (++lib_types_test_memory.attempts == lib_types_test_memory.fail_at ||
        lib_types_test_memory.fail) return LIB_NULL;
    void *memory = lib_allocate_zero(count, bytes);
    if (memory) ++lib_types_test_memory.allocations;
    return memory;
}

static inline void lib_types_test_release(void *memory)
{
    if (memory) {
        lib_test_assert(memory != lib_types_test_memory.held[0] && memory != lib_types_test_memory.held[1]);
        ++lib_types_test_memory.releases;
    }
    lib_release(memory);
}

#define lib_allocate lib_types_test_allocate
#define lib_allocate_zero lib_types_test_zero
#define lib_release lib_types_test_release
#define lib_reallocate(p, n) (lib_types_test_memory.fail ? LIB_NULL : lib_reallocate(p, n))

#endif
