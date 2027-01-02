#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"
#include "x86-core-base/machine/memory_map_interface.h"
#include "x86-core-whp/scalar.h"
#include <winerror.h>

/* The first MOV has retired. Only the host calls are substituted. */
static WHV_REGISTER_VALUE x86_core_whp_test_registers[19];
static lib_u32 x86_core_whp_test_stack_walks;
static lib_u32 x86_core_whp_test_fetches;
static lib_u32 x86_core_whp_test_transfers;
static lib_u32 x86_core_whp_test_address;
static lib_u32 x86_core_whp_test_reduced_get;
static lib_u32 x86_core_whp_test_reduced_set;
static lib_bool x86_core_whp_test_apic_page;
static lib_bool x86_core_whp_test_apic_translated;
static lib_bool x86_core_whp_test_denied;
static lib_bool x86_core_whp_test_deny_execute;
static lib_bool x86_core_whp_test_reload;
static lib_bool x86_core_whp_test_general;

HRESULT WINAPI __wrap_WHvGetVirtualProcessorRegisters(WHV_PARTITION_HANDLE partition,
    UINT32 vp, const WHV_REGISTER_NAME *names, UINT32 count, WHV_REGISTER_VALUE *out_values)
{
    (void)partition;
    lib_test_assert(!vp);
    if (count == X86_CORE_WHP_CR4 - X86_CORE_WHP_DEBUG + 1u) {
        lib_test_assert(names[0] == WHvX64RegisterDr7 && names[count - 1u] == WHvX64RegisterCr4);
        lib_memory_copy(out_values, x86_core_whp_test_registers + X86_CORE_WHP_DEBUG, count * sizeof(*out_values));
        ++x86_core_whp_test_reduced_get;
        return S_OK;
    }
    lib_test_assert(count == 19u && names[8] == WHvX64RegisterRip);
    lib_memory_copy(out_values, x86_core_whp_test_registers, sizeof(x86_core_whp_test_registers));
    return S_OK;
}

HRESULT WINAPI __wrap_WHvSetVirtualProcessorRegisters(WHV_PARTITION_HANDLE partition,
    UINT32 vp, const WHV_REGISTER_NAME *names, UINT32 count, const WHV_REGISTER_VALUE *in)
{
    (void)partition;
    lib_test_assert(!vp);
    if (count == 2u && names[0] == WHvX64RegisterEs) {
        lib_test_assert(names[1] == WHvX64RegisterDs);
        x86_core_whp_test_registers[X86_CORE_WHP_DS] = in[1];
        x86_core_whp_test_registers[X86_CORE_WHP_ES] = in[0];
        return S_OK;
    }
    if (count == 3u) {
        lib_test_assert(names[0] == WHvX64RegisterRax && names[1] == WHvX64RegisterRip &&
            names[2] == WHvX64RegisterRflags);
        x86_core_whp_test_registers[0] = in[0];
        x86_core_whp_test_registers[X86_CORE_WHP_IP] = in[1];
        x86_core_whp_test_registers[X86_CORE_WHP_FLAGS] = in[2];
        ++x86_core_whp_test_reduced_set;
        return S_OK;
    }
    lib_test_assert(count == 10u && names[9] == WHvX64RegisterRflags);
    lib_memory_copy(x86_core_whp_test_registers, in, count * sizeof(*in));
    return S_OK;
}

HRESULT WINAPI __wrap_WHvTranslateGva(WHV_PARTITION_HANDLE partition, UINT32 vp,
    WHV_GUEST_VIRTUAL_ADDRESS va, WHV_TRANSLATE_GVA_FLAGS flags,
    WHV_TRANSLATE_GVA_RESULT *result, WHV_GUEST_PHYSICAL_ADDRESS *physical)
{
    (void)partition;
    (void)vp;
    if (flags == WHvTranslateGvaFlagValidateExecute) {
        ++x86_core_whp_test_fetches;
        if (x86_core_whp_test_deny_execute) {
            result->ResultCode = WHvTranslateGvaResultPrivilegeViolation;
            return S_OK;
        }
    }
    if ((va >> 12u) == 4u) ++x86_core_whp_test_stack_walks;
    if (x86_core_whp_test_denied && (flags & WHvTranslateGvaFlagValidateWrite)) return E_FAIL;
    result->ResultCode = WHvTranslateGvaResultSuccess;
    if (x86_core_whp_test_apic_page && (va >> 12u) == 5u) {
        *physical = 0xfee00000u + (va & 4095u);
        x86_core_whp_test_apic_translated = *physical == 0xfee00080u;
    } else *physical = va;
    return S_OK;
}

static lib_status x86_core_whp_test_memory(void *owner, lib_u32 gpa, lib_u8 bytes, lib_bool write, lib_u8 *data)
{
    (void)owner;
    if (x86_core_whp_test_reload) {
        lib_test_assert(write && bytes == 1u && gpa == ++x86_core_whp_test_address);
        lib_test_assert(*data == (x86_core_whp_test_general ? 90u + 4u * x86_core_whp_test_transfers : 91u + x86_core_whp_test_transfers));
        ++x86_core_whp_test_transfers;
        return LIB_STATUS_OK;
    }
    lib_test_assert(bytes == 1u && write == (x86_core_whp_test_transfers % 2u));
    if (!write) x86_core_whp_test_address += 80u;
    lib_test_assert(gpa == x86_core_whp_test_address);
    if (write) lib_test_assert(*data == 0x24u);
    else *data = 0xa5u;
    ++x86_core_whp_test_transfers;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_whp_test_next(x86_core_whp_store *store, x86_core_base_machine_memory_map *map)
{
    const x86_core_base_devices bus = {.memory = x86_core_whp_test_memory};
    lib_bool hit = LIB_FALSE;
    lib_test_assert(x86_core_whp_store_next(store, LIB_NULL, map, &bus, LIB_NULL, &hit) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_store_flush(store, LIB_NULL) == LIB_STATUS_OK);
    return hit;
}

static void x86_core_whp_test_register_seed(void)
{
    x86_core_whp_test_address = 0xa0000u;
    x86_core_whp_test_transfers = 0u;
    x86_core_whp_test_registers[0].Reg64 = 32u;
    x86_core_whp_test_registers[1].Reg64 = x86_core_whp_test_address;
    x86_core_whp_test_registers[2].Reg64 = 0x3cu;
    x86_core_whp_test_registers[5].Reg64 = 0x4000u;
    x86_core_whp_test_registers[8].Reg64 = 0x109u;
    x86_core_whp_test_registers[9].Reg64 = 0x203u;
    x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment.Base = 0u;
    x86_core_whp_test_registers[10].Segment.Selector = 16u;
    x86_core_whp_test_registers[10].Segment.Attributes = 0xc093u;
    x86_core_whp_test_registers[10].Segment.Limit = LIB_UINT32_MAX;
    x86_core_whp_test_registers[11] = x86_core_whp_test_registers[10];
    x86_core_whp_test_registers[18] = x86_core_whp_test_registers[10];
    x86_core_whp_test_registers[15].Reg64 = 0x80010011u;
    x86_core_whp_test_registers[16].Reg64 = 0x2000u;
}

static void x86_core_whp_test_seed(x86_core_whp_store *store)
{
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    event.ExitReason = WHvRunVpExitReasonMemoryAccess;
    event.VpContext.Cs.Attributes = 0xc09bu;
    event.VpContext.Cs.Limit = LIB_UINT32_MAX;
    event.VpContext.Rip = 0x107u;
    event.MemoryAccess.AccessInfo.AccessType = WHvMemoryAccessWrite;
    event.MemoryAccess.AccessInfo.GpaUnmapped = 1u;
    x86_core_whp_test_register_seed();
    event.MemoryAccess.Gpa = x86_core_whp_test_address;
    event.MemoryAccess.InstructionByteCount = 2u;
    event.MemoryAccess.InstructionBytes[0] = 0x88u;
    event.MemoryAccess.InstructionBytes[1] = x86_core_whp_test_general ? 0x07u : 0x19u;
    /* Independent workloads share IP 107h, but not retry history. */
    lib_memory_set(store->origin, 0, sizeof(store->origin));
    x86_core_whp_store_observe(store, &event);
    lib_test_assert(store->remaining);
}

static lib_u32 x86_core_whp_test_completions;

static lib_status x86_core_whp_test_input(void *owner, lib_u16 port, lib_u8 bytes, lib_bool write, lib_u32 *value)
{
    (void)owner;
    lib_test_assert(!write && port == 0x310u && bytes == 1u && x86_core_whp_test_completions == x86_core_whp_test_transfers);
    *value = 0x69u;
    ++x86_core_whp_test_transfers;
    return LIB_STATUS_OK;
}

static void x86_core_whp_test_complete(void *owner, lib_u16 port, lib_u8 bytes, lib_bool write)
{
    (void)owner;
    lib_test_assert(!write && port == 0x310u && bytes == 1u);
    ++x86_core_whp_test_completions;
}

/* Starting just after IN AL,21h, DX must not select or limit imm8 ports. */
static const struct {
    lib_u8 port, bytes;
    lib_bool write;
    lib_u32 value, eax, ip;
} x86_core_whp_test_immediate[] = {
    {0xa1u, 1u, LIB_TRUE,  0x78u,       0x12345678u, 0x10bu},
    {0x21u, 1u, LIB_FALSE, 0xabu,       0x123456abu, 0x10du},
    {0x80u, 2u, LIB_TRUE,  0x56abu,     0x123456abu, 0x110u},
    {0x81u, 2u, LIB_FALSE, 0xcdefu,     0x1234cdefu, 0x113u},
    {0xcfu, 4u, LIB_TRUE,  0x1234cdefu, 0x1234cdefu, 0x115u},
    {0xffu, 4u, LIB_FALSE, 0x87654321u, 0x87654321u, 0x117u}
};

static lib_status x86_core_whp_test_immediate_io(void *owner, lib_u16 port, lib_u8 bytes, lib_bool write, lib_u32 *value)
{
    (void)owner;
    const lib_u32 i = x86_core_whp_test_transfers++;
    lib_test_assert(i < sizeof(x86_core_whp_test_immediate) / sizeof(x86_core_whp_test_immediate[0]) && x86_core_whp_test_completions == i);
    lib_test_assert(port == x86_core_whp_test_immediate[i].port && bytes == x86_core_whp_test_immediate[i].bytes && write == x86_core_whp_test_immediate[i].write);
    if (write) lib_test_assert(*value == x86_core_whp_test_immediate[i].value);
    else *value = x86_core_whp_test_immediate[i].value;
    return LIB_STATUS_OK;
}

static void x86_core_whp_test_immediate_complete(void *owner, lib_u16 port, lib_u8 bytes, lib_bool write)
{
    (void)owner;
    const lib_u32 i = x86_core_whp_test_completions++;
    lib_test_assert(x86_core_whp_test_transfers == i + 1u);
    lib_test_assert(port == x86_core_whp_test_immediate[i].port && bytes == x86_core_whp_test_immediate[i].bytes && write == x86_core_whp_test_immediate[i].write);
}

static void x86_core_whp_test_immediate_ports(x86_core_base_machine_memory_map *map, lib_u8 *ram)
{
    static const lib_u8 code[] = {
        0xe4,0x21,0xe6,0xa1,0xe4,0x21,0x66,0xe7,0x80,0x66,0xe5,0x81,0xe7,0xcf,0xe5,0xff,0xf4
    };
    const x86_core_base_port_bus ports = {x86_core_whp_test_immediate_io, x86_core_whp_test_immediate_complete};
    x86_core_whp_store store = {.bus = &ports};
    x86_core_whp_test_seed(&store);
    x86_core_whp_test_completions = 0u;
    lib_memory_copy(ram + 0x107u, code, sizeof(code));
    x86_core_whp_test_registers[0].Reg64 = 0x12345678u;
    x86_core_whp_test_registers[2].Reg64 = 0xffffu;
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    event.ExitReason = WHvRunVpExitReasonX64IoPortAccess;
    event.VpContext.Cs.Attributes = 0xc09bu;
    event.VpContext.Cs.Limit = LIB_UINT32_MAX;
    event.VpContext.Rip = 0x107u;
    event.IoPortAccess.PortNumber = 0x21u;
    event.IoPortAccess.AccessInfo.AccessSize = 1u;
    event.IoPortAccess.InstructionByteCount = 4u;
    lib_memory_copy(event.IoPortAccess.InstructionBytes, code, 4u);
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(store.remaining);
    for (lib_u32 i = 0u; i < sizeof(x86_core_whp_test_immediate) / sizeof(x86_core_whp_test_immediate[0]); ++i) {
        lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_completions == i + 1u);
        lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 == x86_core_whp_test_immediate[i].ip && x86_core_whp_test_registers[0].Reg64 == x86_core_whp_test_immediate[i].eax);
        lib_test_assert(x86_core_whp_test_registers[2].Reg64 == 0xffffu && x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg64 == 0x203u);
    }
    lib_test_assert(!x86_core_whp_test_next(&store, map) && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 == 0x117u && x86_core_whp_test_transfers == x86_core_whp_test_completions);
    /* HLT terminates a productive chain without penalizing its start. */
    lib_test_assert(!store.origin[store.site].delay);
    const lib_u32 proven = x86_core_whp_test_fetches;
    /* The same OUT helper also starts chains. A different accumulator
     * at this exact return PC must not inherit the learned stop. */
    store.origin[store.site].tail_accumulator ^= 1u;
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x109u;
    x86_core_whp_test_registers[0].Reg64 = 0x12345678u;
    x86_core_whp_test_transfers = x86_core_whp_test_completions = 0u;
    x86_core_whp_store_observe(&store, &event);
    for (lib_u32 i = 0u; i < sizeof(x86_core_whp_test_immediate) / sizeof(x86_core_whp_test_immediate[0]); ++i)
        lib_test_assert(x86_core_whp_test_next(&store, map));
    lib_test_assert(store.remaining && !x86_core_whp_test_next(&store, map));
    /* Repeat the same prefix. Stop before probing HLT again. */
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x109u;
    x86_core_whp_test_registers[0].Reg64 = 0x12345678u;
    x86_core_whp_test_transfers = x86_core_whp_test_completions = 0u;
    x86_core_whp_store_observe(&store, &event);
    while (store.remaining) lib_test_assert(x86_core_whp_test_next(&store, map));
    lib_test_assert(x86_core_whp_test_completions == sizeof(x86_core_whp_test_immediate) / sizeof(x86_core_whp_test_immediate[0]) &&
        x86_core_whp_test_transfers == x86_core_whp_test_completions && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 == 0x117u);
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(store.remaining && !x86_core_whp_test_next(&store, map));
    lib_test_assert(x86_core_whp_test_fetches == proven && !store.origin[store.site].delay);
    /* Only a second cold miss suppresses the next entry. Change CR0.WP
     * and require fresh execution permission despite identical PTEs. */
    x86_core_whp_test_registers[X86_CORE_WHP_CR0].Reg32 ^= 0x10000u;
    x86_core_whp_test_deny_execute = LIB_TRUE;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(store.remaining && !x86_core_whp_test_next(&store, map) && x86_core_whp_test_fetches == proven + 1u);
    x86_core_whp_test_deny_execute = LIB_FALSE;
    x86_core_whp_test_registers[X86_CORE_WHP_CR0].Reg32 ^= 0x10000u;
    lib_test_assert(store.origin[store.site].delay);
    /* Same hint slot, distinct port. Do not suppress this probe. */
    const lib_u8 site = store.site;
    event.IoPortAccess.PortNumber = 0x5au;
    event.IoPortAccess.InstructionBytes[1] = 0x5au;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(store.site != site && store.remaining && !store.origin[store.site].delay);
    const lib_u8 victim = store.site;
    lib_test_assert((site ^ victim) == 1u);
    store.origin[victim].tail_delay = 7u;
    /* Both WP states can retain independent proofs for this page. */
    x86_core_whp_test_registers[X86_CORE_WHP_CR0].Reg32 ^= 0x10000u;
    lib_test_assert(!x86_core_whp_test_next(&store, map) && x86_core_whp_test_fetches == proven + 2u);
    x86_core_whp_test_registers[X86_CORE_WHP_CR0].Reg32 ^= 0x10000u;
    event.IoPortAccess.PortNumber = event.IoPortAccess.InstructionBytes[1] = 0x21u;
    /* The first port retains its own bounded delay across the collision. */
    for (lib_u32 i = 0; i < 127u; ++i) {
        x86_core_whp_store_observe(&store, &event);
        lib_test_assert(store.site == site && !store.remaining);
    }
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(store.remaining && !x86_core_whp_test_next(&store, map) && x86_core_whp_test_fetches == proven + 2u);
    /* A third port evicts the less recent history, including its tail. */
    event.IoPortAccess.PortNumber = 0x78u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(store.site == victim && !store.origin[store.site].tail_delay && store.remaining);
    x86_core_whp_test_completions = 0u;
}

static void x86_core_whp_test_paired_ports(x86_core_base_machine_memory_map *map, lib_u8 *ram)
{
    const x86_core_base_port_bus ports = {x86_core_whp_test_immediate_io, x86_core_whp_test_immediate_complete};
    x86_core_whp_store s = {.bus = &ports};
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    event.ExitReason = WHvRunVpExitReasonX64IoPortAccess;
    event.VpContext.Cs.Attributes = 0xc09bu;
    event.VpContext.Cs.Limit = LIB_UINT32_MAX;
    event.VpContext.Rip = 0x107u;
    event.VpContext.Rflags = 0x203u;
    event.IoPortAccess.PortNumber = 0x21u;
    event.IoPortAccess.AccessInfo.IsWrite = 1u;
    event.IoPortAccess.AccessInfo.AccessSize = 1u;
    event.IoPortAccess.Rax = 0x123478abu;
    const WHV_REGISTER_NAME rip = WHvX64RegisterRip;
    const WHV_REGISTER_VALUE x86_core_whp_test_cursor = {.Reg64 = 0x109u};
    /* No SDK lookahead. The first probe learns a pair. The next uses
     * only the control set. Changing the code must keep just the OUT. */
    static const lib_u8 code[] = {0xe6,0x21,0x8a,0xc4,0xe6,0xa1,0xf4};
    lib_memory_copy(ram + 0x107u, code, sizeof(code));
    for (lib_u32 i = 0; i < 3u; ++i) {
        x86_core_whp_test_register_seed();
        x86_core_whp_test_completions = 0u;
        x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = event.VpContext.Rip;
        x86_core_whp_test_registers[2].Reg64 = 0x7612u;
        x86_core_whp_store_observe(&s, &event);
        lib_test_assert(s.remaining && x86_core_whp_store_retire(&s, &event, &rip, 1u, &x86_core_whp_test_cursor));
        if (i == 2u) ram[0x109u] = 0xf4u;
        lib_test_assert(x86_core_whp_test_next(&s, map) == (i != 2u));
        lib_test_assert(x86_core_whp_test_transfers == (i != 2u) && x86_core_whp_test_completions == x86_core_whp_test_transfers);
        lib_test_assert(x86_core_whp_test_registers[2].Reg64 == 0x7612u && x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg64 == 0x203u);
        lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 == (i == 2u ? 0x109u : 0x10du));
        lib_test_assert(x86_core_whp_test_registers[0].Reg64 == (i == 2u ? 0x123478abu : 0x12347878u));
        if (!i) lib_test_assert(!x86_core_whp_test_next(&s, map));
    }
    lib_test_assert(x86_core_whp_test_reduced_get == 2u && x86_core_whp_test_reduced_set == 2u);
}

static lib_status x86_core_whp_test_poll_input(void *owner, lib_u16 port, lib_u8 bytes, lib_bool write, lib_u32 *value)
{
    const lib_status status = x86_core_whp_test_input(owner, port, bytes, write, value);
    if (x86_core_whp_test_transfers == 3u) *value = 0u;
    return status;
}

static void x86_core_whp_test_polling(x86_core_base_machine_memory_map *map, lib_u8 *ram)
{
    const x86_core_base_port_bus ports = {x86_core_whp_test_poll_input, x86_core_whp_test_complete};
    x86_core_whp_store store = {.bus = &ports};
    x86_core_whp_test_seed(&store);
    x86_core_whp_test_completions = 0u;
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    event.ExitReason = WHvRunVpExitReasonX64IoPortAccess;
    event.VpContext.Cs.Attributes = 0xc09bu;
    event.VpContext.Cs.Limit = LIB_UINT32_MAX;
    event.VpContext.Rip = 0x108u;
    event.VpContext.Rflags = 0x203u;
    event.IoPortAccess.PortNumber = 0x310u;
    event.IoPortAccess.AccessInfo.AccessSize = 1u;
    const WHV_REGISTER_NAME ids[] = {WHvX64RegisterRip, WHvX64RegisterRax};
    const WHV_REGISTER_VALUE values[] = {{.Reg64 = 0x109u}, {.Reg64 = 0x123401u}};
    /* IN AL,DX; TEST AL,1; JNZ back. The final read clears bit zero. */
    static const lib_u8 code[] = {0xec,0xa8,1,0x75,0xfb,0xf4};
    lib_memory_copy(ram + 0x108u, code, sizeof(code));
    x86_core_whp_test_registers[2].Reg64 = 0x310u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(store.remaining && x86_core_whp_store_retire(&store, &event, ids, 2u, values));
    for (lib_u32 i = 1u; i <= 3u; ++i) {
        lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_completions == i);
        lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 == 0x109u);
        lib_test_assert(x86_core_whp_test_registers[0].Reg64 == (i == 3u ? 0x123400u : 0x123469u));
    }
    lib_test_assert(!x86_core_whp_test_next(&store, map) && x86_core_whp_test_transfers == 3u && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 == 0x109u);
}

static lib_bool x86_core_whp_test_accept_words;
static lib_u32 x86_core_whp_test_word_calls;
static lib_bool x86_core_whp_test_read_words(void *owner, lib_u16 port, lib_u32 gpa, lib_u32 count)
{
    (void)owner;
    lib_test_assert(port == 0x310u && gpa == 0x4200u && count == 256u);
    ++x86_core_whp_test_word_calls;
    return x86_core_whp_test_accept_words;
}

static void x86_core_whp_test_device_flags(x86_core_base_machine_memory_map *map, lib_u8 *ram)
{
    x86_core_whp_store store = {0};
    x86_core_whp_test_seed(&store);
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    event.ExitReason = WHvRunVpExitReasonMemoryAccess;
    event.VpContext.Cs.Attributes = 0x9bu;
    event.VpContext.Cs.Limit = 65535u;
    event.VpContext.Rip = 0x100u;
    event.MemoryAccess.AccessInfo.GpaUnmapped = 1u;
    event.MemoryAccess.Gpa = 0xa0050u;
    WHV_REGISTER_VALUE *v = x86_core_whp_test_registers;
    v[X86_CORE_WHP_CR0].Reg64 = 0u;
    v[X86_CORE_WHP_DS].Segment = (WHV_X64_SEGMENT_REGISTER){.Attributes = 0x93u, .Limit = 65535u};
    v[X86_CORE_WHP_SS] = v[X86_CORE_WHP_DS];
    v[X86_CORE_WHP_ES].Segment = (WHV_X64_SEGMENT_REGISTER){.Attributes = 0x93u, .Limit = 65535u,
        .Selector = 0xa000u, .Base = 0xa0000u};
    v[7].Reg64 = 80u;
    /* Both orders of CMP and a disjoint TEST against the device byte A5. */
    static const lib_u8 code[][3] = {{0x26,0x38,5},{0x26,0x3a,5},{0x26,0x84,5}};
    static const lib_u8 flags[] = {1u,0u,0x40u};
    for (lib_u8 i = 0; i < 3u; ++i) {
        v[0].Reg64 = i == 2u ? 0x5au : 0xa6u;
        v[X86_CORE_WHP_IP].Reg64 = 0x103u;
        x86_core_whp_test_address = 0xa0000u;
        x86_core_whp_test_transfers = 0u;
        event.MemoryAccess.InstructionByteCount = 3u;
        lib_memory_copy(event.MemoryAccess.InstructionBytes, code[i], 3u);
        lib_memory_copy(ram + 0x103u, code[i], 3u);
        x86_core_whp_store_observe(&store, &event);
        const x86_core_base_devices bus = {.memory = x86_core_whp_test_memory};
        lib_bool hit = LIB_FALSE;
        lib_test_assert(x86_core_whp_store_next(&store, LIB_NULL, map, &bus, LIB_NULL, &hit) == LIB_STATUS_OK);
        lib_test_assert(hit && x86_core_whp_test_transfers == 1u && store.dirty && v[X86_CORE_WHP_IP].Reg32 == 0x103u);
        lib_test_assert(store.remaining == 1022u);
        lib_test_assert(x86_core_whp_store_flush(&store, LIB_NULL) == LIB_STATUS_OK && !store.dirty);
        lib_test_assert((v[X86_CORE_WHP_FLAGS].Reg32 & 0x41u) == flags[i]);
        lib_test_assert(v[X86_CORE_WHP_IP].Reg32 == 0x106u && v[0].Reg64 == (i == 2u ? 0x5au : 0xa6u));
    }
}

static void x86_core_whp_test_real_outputs(x86_core_base_machine_memory_map *map, lib_u8 *ram)
{
    const x86_core_base_port_bus ports = {x86_core_whp_test_immediate_io, x86_core_whp_test_immediate_complete};
    x86_core_whp_store store = {.bus = &ports};
    x86_core_whp_test_seed(&store);
    x86_core_whp_test_completions = 0u;
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    event.ExitReason = WHvRunVpExitReasonX64IoPortAccess;
    event.VpContext.Cs.Attributes = 0x9bu;
    event.VpContext.Cs.Limit = 65535u;
    event.VpContext.Rip = 0x108u;
    event.IoPortAccess.AccessInfo.IsWrite = 1u;
    event.IoPortAccess.AccessInfo.AccessSize = 1u;
    event.IoPortAccess.PortNumber = 0xa0u;
    static const lib_u8 code[] = {0xee,0xa0,0x10,4,0x42,0xee,0xf4};
    lib_memory_copy(ram + 0x108u, code, sizeof(code));
    ram[0x410u] = 0x78u;
    x86_core_whp_test_registers[2].Reg64 = 0xa0u;
    x86_core_whp_test_registers[X86_CORE_WHP_CR0].Reg64 = 0u;
    x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg64 = 2u;
    x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment = (WHV_X64_SEGMENT_REGISTER){.Attributes = 0x93u, .Limit = 65535u};
    x86_core_whp_test_registers[X86_CORE_WHP_SS] = x86_core_whp_test_registers[X86_CORE_WHP_ES] = x86_core_whp_test_registers[X86_CORE_WHP_DS];
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(store.remaining && x86_core_whp_test_next(&store, map) && x86_core_whp_test_completions == 1u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 == 0x10eu && x86_core_whp_test_registers[2].Reg64 == 0xa1u);
    lib_test_assert(!x86_core_whp_test_next(&store, map) && x86_core_whp_test_transfers == 1u);
    /* DX may address a high status port. Read it again on each
     * loop iteration, and commit the taken branch only with the read. */
    const x86_core_base_port_bus reads = {x86_core_whp_test_input, x86_core_whp_test_complete};
    store.bus = &reads;
    event.VpContext.Rflags = x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg64 = 0x202u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(!store.remaining);
    event.IoPortAccess.AccessInfo.IsWrite = 0u;
    event.IoPortAccess.PortNumber = 0x310u;
    event.VpContext.ExecutionState.InterruptShadow = 1u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(!store.remaining);
    event.VpContext.ExecutionState.InterruptShadow = 0u;
    static const lib_u8 poll[] = {0xec,0xa8,0x01,0x75,0xfb,0xf4};
    lib_memory_copy(ram + 0x108u, poll, sizeof(poll));
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x109u;
    x86_core_whp_test_registers[2].Reg64 = 0x310u;
    x86_core_whp_test_registers[0].Reg64 = 0x12345601u;
    x86_core_whp_test_transfers = x86_core_whp_test_completions = 0u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_registers[0].Reg32 == 0x12345669u);
    lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_transfers == 2u && x86_core_whp_test_completions == 2u);
    ram[0x10au] = 2u;
    lib_test_assert(!x86_core_whp_test_next(&store, map) && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x109u && x86_core_whp_test_transfers == 2u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg32 & 0x200u);
    event.VpContext.Rflags = x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg64 = 2u;
    /* Near CALL across pages with 32-bit operands and a 16-bit stack.
     * Only the next device operation may publish the stack and ES. */
    static const lib_u8 call[] = {0x66,0xe8,0xf1,0x0f,0,0,0xec};
    static const lib_u8 x86_core_whp_test_helper[] = {0x8e,0xc1,0x2e,0x8b,0x16,0,4,0x66,0xc3};
    lib_memory_copy(ram + 0x109u, call, sizeof(call));
    lib_memory_copy(ram + 0x1100u, x86_core_whp_test_helper, sizeof(x86_core_whp_test_helper));
    ram[0x400u] = 0x10u;
    ram[0x401u] = 3u;
    x86_core_whp_test_registers[1].Reg32 = 0x80u;
    x86_core_whp_test_registers[4].Reg32 = 0x12344ff0u;
    x86_core_whp_test_registers[2].Reg32 = 0u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_transfers == 3u && x86_core_whp_test_completions == 3u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_ES].Segment.Base == 0x800u && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x110u);
    lib_test_assert(x86_core_whp_test_registers[4].Reg32 == 0x12344ff0u && ram[0x4fecu] == 0x0fu && ram[0x4fedu] == 1u);
    /* Load ES from [BP-8] through SS. Discard it until the next I/O. */
    static const lib_u8 x86_core_whp_test_reload[] = {0x8e,0x46,0xf8,0xf4};
    lib_memory_copy(ram + 0x109u, x86_core_whp_test_reload, sizeof(x86_core_whp_test_reload));
    x86_core_whp_test_registers[5].Reg32 = 0x408u;
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 = 0x109u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(!x86_core_whp_test_next(&store, map) && x86_core_whp_test_registers[X86_CORE_WHP_ES].Segment.Base == 0x800u);
    ram[0x10cu] = 0xec;
    store = (x86_core_whp_store){.bus = &reads};
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_registers[X86_CORE_WHP_ES].Segment.Base == 0x3100u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_ES].Segment.Selector == 0x310u && x86_core_whp_test_completions == 4u);
    static const lib_u8 restore[] = {0x8c,0xc3,0x8e,0xdb,0xec};
    lib_memory_copy(ram + 0x109u, restore, sizeof(restore));
    x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment.Limit = LIB_UINT32_MAX;
    x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment.Attributes = 0x8093u;
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 = 0x109u;
    store = (x86_core_whp_store){.bus = &reads};
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment.Base == 0x3100u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment.Attributes == 0x8093u &&
        x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment.Limit == LIB_UINT32_MAX);
    lib_test_assert(x86_core_whp_test_registers[3].Reg16 == 0x310u && x86_core_whp_test_completions == 5u);
    /* INC [4010], address-size REP INSW. Decline at REP, not INC. */
    static const lib_u8 stream[] = {0xff,0x06,0x10,0x40,0x67,0xf3,0x6d};
    lib_memory_copy(ram + 0x109u, stream, sizeof(stream));
    x86_core_whp_test_registers[X86_CORE_WHP_ES] = x86_core_whp_test_registers[X86_CORE_WHP_DS] = x86_core_whp_test_registers[X86_CORE_WHP_SS];
    x86_core_whp_test_registers[1].Reg64 = 256u;
    x86_core_whp_test_registers[7].Reg64 = 0x4200u;
    ram[0x4010u] = 0u;
    for (lib_u32 pass = 0u; pass < 2u; ++pass) {
        x86_core_whp_test_accept_words = pass != 0u;
        store = (x86_core_whp_store){.bus = &reads, .input_words = x86_core_whp_test_read_words};
        x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x109u;
        x86_core_whp_store_observe(&store, &event);
        lib_test_assert(x86_core_whp_test_next(&store, map) == x86_core_whp_test_accept_words);
        lib_test_assert(x86_core_whp_test_word_calls == pass + 1u && ram[0x4010u] == pass + 1u);
        lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 == (pass ? 0x110u : 0x10du));
        lib_test_assert(x86_core_whp_test_registers[7].Reg64 == (pass ? 0x4400u : 0x4200u));
        lib_test_assert(x86_core_whp_test_registers[1].Reg64 == (pass ? 0u : 256u));
    }
    /* Repeated DX reads still return to Machine one by one. Stop at
     * the native grant limit even when the status never changes. */
    lib_memory_copy(ram + 0x108u, poll, sizeof(poll));
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x109u;
    x86_core_whp_test_registers[0].Reg64 = 1u;
    x86_core_whp_test_transfers = x86_core_whp_test_completions = 0u;
    store = (x86_core_whp_store){.bus = &reads};
    x86_core_whp_store_observe(&store, &event);
    const lib_u32 limit = store.remaining;
    lib_test_assert(limit == 1023u);
    const x86_core_base_devices bus = {.memory = x86_core_whp_test_memory};
    for (lib_u32 i = 0u; i < limit; ++i) {
        lib_bool hit = LIB_FALSE;
        lib_test_assert(x86_core_whp_store_next(&store, LIB_NULL, map, &bus, LIB_NULL, &hit) == LIB_STATUS_OK);
        lib_test_assert(hit && store.remaining == limit - i - 1u);
    }
    lib_test_assert(x86_core_whp_test_transfers == limit && x86_core_whp_test_completions == limit);
    lib_test_assert(store.dirty && x86_core_whp_test_registers[0].Reg64 == 1u);
    lib_test_assert(x86_core_whp_store_flush(&store, LIB_NULL) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_test_registers[0].Reg64 == 0x69u && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 == 0x109u);
    x86_core_whp_test_completions = 0u;
}

static void x86_core_whp_test_scalar(x86_core_whp_store *store, x86_core_base_machine_memory_map *map, lib_u8 *ram)
{
    /* INC ESI/EDI, DEC ECX, JNZ load, MOV AL,[ESI], XOR AL,BL,
     * SHL AL,1, MOV [EDI],AL. A miss must discard the staged tail. */
    static const lib_u8 loop[] = {
        0x8a,0x06,0x30,0xd8,0xd0,0xe0,0x88,0x07,0x46,0x47,0x49,0x75,0xf3,0xf4
    };
    lib_memory_copy(ram + 0x101u, loop, sizeof(loop));
    x86_core_whp_test_seed(store);
    x86_core_whp_test_registers[1].Reg64 = 3u;
    x86_core_whp_test_registers[3].Reg64 = 0x31u;
    x86_core_whp_test_registers[6].Reg64 = 0x4000u;
    x86_core_whp_test_registers[7].Reg64 = x86_core_whp_test_address;
    ram[0x4001u] = 0x1cu;
    ram[0x4002u] = 0x1eu;
    lib_test_assert(x86_core_whp_test_next(store, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_registers[0].Reg8 == 90u);
    ram[0x4002u] = 0x9eu;
    lib_test_assert(x86_core_whp_test_next(store, map) && x86_core_whp_test_transfers == 2u && x86_core_whp_test_registers[0].Reg8 == 94u);
    lib_test_assert(!x86_core_whp_test_next(store, map) && x86_core_whp_test_transfers == 2u && x86_core_whp_test_registers[1].Reg32 == 1u);
    lib_test_assert(x86_core_whp_test_registers[8].Reg32 == 0x109u && x86_core_whp_test_registers[6].Reg32 == 0x4002u);

    /* Two transfers cost three walks and 21 steps. Skip one probe. */
    lib_test_assert(store->walks == 3u && store->steps == 21u && store->origin[store->site].delay == 1u);
    x86_core_whp_test_seed(store);
    x86_core_whp_test_registers[7].Reg64 = x86_core_whp_test_address + 1u;
    x86_core_whp_test_registers[0].Reg64 = 90u;
    x86_core_whp_test_registers[1].Reg64 = 2u;
    ram[0x109u] = 0xf3u;
    ram[0x10au] = 0xaau;
    lib_test_assert(x86_core_whp_test_next(store, map) && x86_core_whp_test_registers[8].Reg32 == 0x109u);
    x86_core_whp_test_registers[0].Reg64 = 90u;
    ram[0x10au] = 0xf4u;
    lib_test_assert(!x86_core_whp_test_next(store, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_registers[1].Reg32 == 1u);

    const x86_core_base_port_bus ports = {x86_core_whp_test_input, x86_core_whp_test_complete};
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    event.ExitReason = WHvRunVpExitReasonX64IoPortAccess;
    event.VpContext.Cs.Attributes = 0xc09bu;
    event.VpContext.Cs.Limit = LIB_UINT32_MAX;
    event.VpContext.Rip = 0x109u;
    event.IoPortAccess.PortNumber = 0x310u;
    event.IoPortAccess.AccessInfo.StringOp = 1u;
    event.IoPortAccess.AccessInfo.RepPrefix = 1u;
    store->bus = &ports;
    x86_core_whp_test_transfers = 0u;
    x86_core_whp_test_registers[2].Reg64 = 0x310u;
    x86_core_whp_test_registers[7].Reg64 = 0x4003u;
    ram[0x10au] = 0x6cu;
    x86_core_whp_store_observe(store, &event);
    lib_test_assert(x86_core_whp_test_next(store, map) && x86_core_whp_test_completions == 1u && ram[0x4003u] == 0x69u);
    lib_test_assert(x86_core_whp_test_registers[8].Reg32 == 0x10bu && !x86_core_whp_test_registers[1].Reg32);
    ram[0x10bu] = 0xf4u;
    lib_test_assert(!x86_core_whp_test_next(store, map) && store->origin[store->site].delay == 7u);
    x86_core_whp_store_observe(store, &event);
    lib_test_assert(!store->remaining && x86_core_whp_test_completions == 1u);
    /* Resume after a complete REP INSW. A RAM adjustment before IN DX
     * commits only with the second port. */
    static const lib_u8 tail[] = {0x67,0x66,0x01,0x34,0x24,0xba,0x10,0x03,0xec};
    lib_memory_copy(ram + 0x10cu, tail, sizeof(tail));
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 = 0x10cu;
    x86_core_whp_test_registers[4].Reg32 = 0x4000u;
    x86_core_whp_test_registers[6].Reg32 = 0x20u;
    x86_core_whp_test_registers[15].Reg32 = 0u;
    x86_core_whp_test_registers[9].Reg32 = 2u;
    x86_core_whp_test_registers[10].Segment = (WHV_X64_SEGMENT_REGISTER){.Attributes = 0x93u, .Limit = 65535u};
    x86_core_whp_test_registers[11] = x86_core_whp_test_registers[18] = x86_core_whp_test_registers[10];
    ram[0x4000u] = 1u;
    event.VpContext.Cs.Attributes = 0x9bu;
    event.IoPortAccess.AccessInfo.AccessSize = 2u;
    event.IoPortAccess.InstructionByteCount = 3u;
    event.IoPortAccess.InstructionBytes[0] = 0x67u;
    event.IoPortAccess.InstructionBytes[1] = 0xf3u;
    event.IoPortAccess.InstructionBytes[2] = 0x6du;
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 = 0x109u;
    x86_core_whp_test_registers[1].Reg32 = 256u;
    x86_core_whp_store_observe(store, &event);
    store->length = 3u;
    lib_test_assert(x86_core_whp_store_input(store, LIB_NULL, 0x4200u));
    ram[0x114u] = 0xf4u;
    lib_test_assert(!x86_core_whp_test_next(store, map) && ram[0x4000u] == 1u && x86_core_whp_test_completions == 1u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x10cu && !x86_core_whp_test_registers[1].Reg32 &&
        x86_core_whp_test_registers[7].Reg32 == 0x4200u);
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 = 0x109u;
    x86_core_whp_test_registers[1].Reg32 = 256u;
    x86_core_whp_store_observe(store, &event);
    store->length = 3u;
    lib_test_assert(x86_core_whp_store_input(store, LIB_NULL, 0x4400u));
    ram[0x114u] = 0xecu;
    lib_test_assert(x86_core_whp_test_next(store, map) && x86_core_whp_test_completions == 2u && !store->remaining);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x115u && ram[0x4000u] == 0x21u);
    store->bus = LIB_NULL;
}

/* One stream retires only its own indices. 16-bit address overrides
 * preserve the high halves even with a 32-bit operand. */
static void x86_core_whp_test_string_case(lib_u8 opcode, lib_u8 width, lib_bool wide, lib_bool reverse,
    lib_u8 mode)
{
    const lib_bool port = opcode < 0x70u;
    const lib_bool source = opcode == 0xa4u || opcode == 0x6eu;
    const lib_bool target = opcode != 0x6eu;
    const lib_bool flat = mode == 1u || mode == 3u;
    const lib_bool vm = mode == 2u;
    const lib_u32 high = wide ? 0u : 0x12340000u;
    const lib_u32 limit = flat ? LIB_UINT32_MAX : 65535u;
    WHV_RUN_VP_EXIT_CONTEXT e = {0};
    e.ExitReason = port ? WHvRunVpExitReasonX64IoPortAccess : WHvRunVpExitReasonMemoryAccess;
    e.VpContext.Cs.Attributes = flat ? 0xc09bu : 0x9bu;
    e.VpContext.Cs.Limit = limit;
    e.VpContext.ExecutionState.Cr0Pe = mode != 0u;
    e.VpContext.ExecutionState.Cpl = vm ? 3u : 0u;
    e.VpContext.Rflags = (vm ? 0x23002u : 2u) | (reverse ? 0x400u : 0u);
    x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg64 = e.VpContext.Rflags;
    x86_core_whp_test_registers[1].Reg32 = high + 3u;
    x86_core_whp_test_registers[6].Reg32 = high + 0x1200u;
    x86_core_whp_test_registers[7].Reg32 = high + 0x2200u;
    x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment = (WHV_X64_SEGMENT_REGISTER){
        .Selector = mode == 3u ? 0x23u : flat ? 16u : 0u, .Limit = limit,
        .Attributes = mode == 3u ? 0xc0f3u : flat ? 0xc093u : vm ? 0xf3u : 0x93u};
    x86_core_whp_test_registers[X86_CORE_WHP_ES] = x86_core_whp_test_registers[X86_CORE_WHP_DS];
    lib_u8 *code = port ? e.IoPortAccess.InstructionBytes : e.MemoryAccess.InstructionBytes;
    lib_u8 n = 0u;
    if (reverse) code[n++] = 0xf3u;
    if (width != 1u && (width == 4u) != flat) code[n++] = 0x66u;
    if (wide != flat) code[n++] = 0x67u;
    if (!reverse) code[n++] = 0xf3u;
    code[n++] = opcode + (width != 1u);
    if (port) {
        WHV_X64_IO_PORT_ACCESS_CONTEXT *io = &e.IoPortAccess;
        io->InstructionByteCount = n;
        io->AccessInfo.StringOp = io->AccessInfo.RepPrefix = 1u;
        io->AccessInfo.IsWrite = source;
        io->AccessInfo.AccessSize = width;
        io->Ds = io->Es = x86_core_whp_test_registers[X86_CORE_WHP_ES].Segment;
        io->Rsi = x86_core_whp_test_registers[6].Reg32;
        io->Rdi = x86_core_whp_test_registers[7].Reg32;
        io->Rcx = x86_core_whp_test_registers[1].Reg32;
    } else {
        e.MemoryAccess.InstructionByteCount = n;
        e.MemoryAccess.AccessInfo.GpaUnmapped = 1u;
        e.MemoryAccess.AccessInfo.AccessType = WHvMemoryAccessWrite;
        e.MemoryAccess.Gpa = 0x2200u;
    }
    x86_core_whp_store store = {0};
    x86_core_whp_operand move = {.bytes = 1u};
    x86_core_whp_string plan = {0};
    lib_test_assert(x86_core_whp_prepare_transfer(&store, LIB_NULL, &e, &move, &plan));
    if (!port) lib_test_assert(!move.bytes);
    const lib_u32 delta = reverse ? 0u - 3u * width : 3u * width;
    if (opcode == 0xa4u) {
        x86_core_whp_string read = {0};
        e.MemoryAccess.AccessInfo.AccessType = WHvMemoryAccessRead;
        e.MemoryAccess.Gpa = 0x1200u;
        lib_test_assert(x86_core_whp_prepare_transfer(&store, LIB_NULL, &e, &move, &read));
        lib_test_assert(read.count == (mode ? 1u : 3u));
    }
    lib_test_assert(plan.width == width && plan.count == 3u && plan.used == 2u + source + target);
    lib_test_assert(plan.values[0].Reg32 == n && plan.values[1].Reg32 == high);
    if (source) lib_test_assert(plan.source == 0x1200u &&
        plan.values[2].Reg32 == high + 0x1200u + delta);
    if (target) lib_test_assert(plan.target == 0x2200u &&
        plan.values[plan.used - 1u].Reg32 == high + 0x2200u + delta);
}

static void x86_core_whp_test_move_exit(void)
{
    x86_core_whp_store store = {0};
    x86_core_whp_operand move = {0};
    x86_core_whp_string stream = {0};
    WHV_RUN_VP_EXIT_CONTEXT e = {0};
    e.ExitReason = WHvRunVpExitReasonMemoryAccess;
    e.VpContext.Cs.Limit = 65535u;
    e.MemoryAccess.AccessInfo.GpaUnmapped = 1u;
    e.MemoryAccess.AccessInfo.AccessType = WHvMemoryAccessRead;
    e.MemoryAccess.Gpa = 0x1200u;
    e.MemoryAccess.InstructionByteCount = 4u;
    lib_u8 *code = e.MemoryAccess.InstructionBytes;
    code[0] = 0xf3u;
    code[1] = 0xa0u;
    code[3] = 0x12u;
    lib_memory_set(x86_core_whp_test_registers, 0, sizeof(x86_core_whp_test_registers));
    x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment.Limit = 65535u;
    lib_test_assert(!x86_core_whp_prepare_transfer(&store, LIB_NULL, &e, &move, &stream));
    code[0] = 0x3eu;
    e.VpContext.ExecutionState.Cr0Pe = 1u;
    lib_test_assert(!x86_core_whp_prepare_transfer(&store, LIB_NULL, &e, &move, &stream));
    e.VpContext.ExecutionState.Cr0Pe = 0u;
    lib_test_assert(x86_core_whp_prepare_transfer(&store, LIB_NULL, &e, &move, &stream));
    lib_test_assert(move.bytes == 1u && !move.write && move.address == 0x1200u && !stream.used);
}

static void x86_core_whp_test_string_matrix(void)
{
    const lib_u8 ops[] = {0xa4u, 0xaau, 0x6cu, 0x6eu};
    lib_memory_set(x86_core_whp_test_registers, 0, sizeof(x86_core_whp_test_registers));
    for (lib_u8 i = 0u; i < sizeof(ops); ++i)
        for (lib_u8 width = 1u; width <= 4u; width *= 2u)
            for (lib_u8 mode = 0u; mode < 4u; ++mode)
                for (lib_u8 variant = 0u; variant < 4u; ++variant)
                    x86_core_whp_test_string_case(ops[i], width, variant & 1u, variant >= 2u, mode);
}

static void x86_core_whp_test_calculations(void)
{
    /* One decoded instruction per row. Each input is independent. */
    static const struct {
        lib_u8 code[5], length;
        lib_u32 eax, ecx, edx, flags, result, high, mask, expected;
    } cases[] = {
        {{0x8b,0xc2},2, 0,0,0x12345678,3, 0x12345678,0x12345678,1,1},
        {{0x88,0xe2},2, 0x1234,0,0xabcd,2, 0x1234,0xab12,1,0},
        {{0x66,0x89,0xd0},3, 0x12345678,0,0xabcd,2, 0x1234abcd,0xabcd,1,0},
        {{0x0f,0xc1,0xd0},3, 3,0,4,2, 7,3,0x801,0},
        {{0x0f,0xc0,0xd0},3, 0xff,0,1,2, 0,255,0x41,0x41},
        {{0x66,0x0f,0xc1,0xc0},4, 0x1ffff,0,0,2, 0x1fffe,0,1,1},
        {{0x6b,0xc0,0xff},3, 3,0,0,2, 0xfffffffdu,0,0x801,0},
        {{0x0f,0xaf,0xc2},3, 3,0,0xfffffffeu,2, 0xfffffffau,0xfffffffeu,0x801,0},
        {{0x66,0x0f,0xaf,0xc2},4, 0x12344000,0,2,2, 0x12348000,2,0x801,0x801},
        {{0x0f,0xbe,0xc6},3, 0,0,0x8100,2, 0xffffff81u,0x8100,1,0},
        {{0x0f,0xb7,0xc2},3, 0,0,0xffffabcd,2, 0xabcd,0xffffabcd,1,0},
        {{0x0f,0xba,0xe0,31},4, 0x80000000u,0,0,2, 0x80000000u,0,1,1},
        {{0xf7,0xd0},2, 1,0,0,2, 0xfffffffeu,0,0,0},
        {{0xf7,0xe1},2, 0xffffffffu,2,0,2, 0xfffffffeu,1,0x801,0x801},
        {{0xf7,0xf1},2, 9,2,0,2, 4,1,0,0},
        {{0xf7,0xf9},2, 0xfffffff7u,2,0xffffffffu,2, 0xfffffffcu,0xffffffffu,0,0},
        {{0x0f,0xc8},2, 0x11223344,0,0,2, 0x44332211,0,0,0},
        {{0x99},1, 0x80000000u,0,0,2, 0x80000000u,0xffffffffu,0,0},
        {{0x9e},1, 0x9100,0,0,2, 0x9100,0,0xd5,0x91},
        {{0x9f},1, 0,0,0,0x93, 0x9300,0,0,0},
        {{0xd6},1, 0,0,0,3, 255,0,0,0},
        {{0xd2,0xe8},2, 0x81,8,0,2, 0,0,0xc4,0x44},
        {{0xd2,0xf8},2, 0x81,31,0,2, 255,0,0xc4,0x84},
        {{0xd1,0xc0},2, 0x80000000u,0,0,2, 1,0,0x801,0x801},
        {{0x0f,0xa4,0xc8,4},4, 1,0xf0000000u,0,2, 31,0,1,0},
        {{0x0f,0xbc,0xc1},3, 5,32,0,2, 5,0,64,0},
        {{0x0f,0xbd,0xc1},3, 0,0x84,0,2, 7,0,64,0},
        {{0x0f,0xab,0xc8},3, 0,33,0,2, 2,0,1,0},
        {{0x0f,0xbb,0xc8},3, 8,3,0,2, 0,0,1,1}
    };
    for (lib_size i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        x86_core_whp_store s = {0};
        WHV_REGISTER_VALUE *v = s.registers;
        x86_core_whp_operand op = {0};
        v[X86_CORE_WHP_CR0].Reg32 = 1u;
        v[0].Reg32 = cases[i].eax;
        v[1].Reg32 = cases[i].ecx;
        v[2].Reg32 = cases[i].edx;
        v[X86_CORE_WHP_FLAGS].Reg32 = cases[i].flags;
        lib_test_assert(x86_core_whp_scalar_step(&s, cases[i].code, cases[i].length, &op));
        lib_test_assert(!op.bytes && v[X86_CORE_WHP_IP].Reg32 == cases[i].length);
        lib_test_assert(v[0].Reg32 == cases[i].result && v[2].Reg32 == cases[i].high);
        lib_test_assert((v[X86_CORE_WHP_FLAGS].Reg32 & cases[i].mask) == cases[i].expected);
    }
}

static lib_u8 x86_core_whp_test_sample;
static lib_status x86_core_whp_test_record(void *owner, lib_u32 gpa, lib_u8 bytes, lib_bool write, lib_u8 *data)
{
    (void)owner;
    lib_test_assert(bytes == 1u && gpa == x86_core_whp_test_address);
    if (write) x86_core_whp_test_sample = *data;
    else *data = x86_core_whp_test_sample;
    ++x86_core_whp_test_transfers;
    return LIB_STATUS_OK;
}

static lib_bool x86_core_whp_test_resume(x86_core_whp_store *s, x86_core_base_machine_memory_map *map)
{
    const x86_core_base_devices bus = {.memory = x86_core_whp_test_record};
    lib_bool hit = LIB_FALSE;
    lib_test_assert(x86_core_whp_store_next(s, LIB_NULL, map, &bus, LIB_NULL, &hit) == LIB_STATUS_OK);
    lib_test_assert(x86_core_whp_store_flush(s, LIB_NULL) == LIB_STATUS_OK);
    return hit;
}

static void x86_core_whp_test_local_apic(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    const x86_core_base_port_bus ports = {x86_core_whp_test_input, x86_core_whp_test_complete};
    /* INC EAX, then MOV EAX,[EDI] or MOV [EDI],EAX through a TPR alias. */
    lib_u8 *code = (lib_u8 *)ram + 0x109u;
    lib_u32 *pte = ram + 0x3000u / 4u + 5u;
    const lib_u32 saved = *pte;
    *pte = 0xfee00063u;
    x86_core_whp_test_apic_page = LIB_TRUE;
    for (unsigned i = 0; i < 2u; ++i) {
        x86_core_whp_store s = {.bus = &ports};
        code[0] = 0x40u;
        code[1] = i ? 0x89u : 0x8bu;
        code[2] = 0x07u;
        x86_core_whp_test_seed(&s);
        x86_core_whp_test_registers[7].Reg32 = 0x5080u;
        x86_core_whp_test_apic_translated = LIB_FALSE;
        lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers);
        lib_test_assert(x86_core_whp_test_apic_translated);
        lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x109u && x86_core_whp_test_registers[0].Reg32 == 32u);
    }
    x86_core_whp_test_apic_page = LIB_FALSE;
    *pte = saved;
}

static void x86_core_whp_test_helper(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    /* PUSH [arg], CALL across page, MOV [EDI],AL. The helper reads
     * the low half of a staged DWORD and returns after an IN. */
    static const lib_u8 call[] = {
        0xff,0x35,0,0x40,0,0, 0xe8,0xec,0x0e,0,0, 0x88,0x07
    };
    static const lib_u8 body[] = {0x66,0x8b,0x54,0x24,4,0xec,0xc2,4,0};
    const x86_core_base_port_bus ports = {x86_core_whp_test_input, x86_core_whp_test_complete};
    x86_core_whp_store s = {.bus = &ports};
    lib_memory_copy((lib_u8 *)ram + 0x109u, call, sizeof(call));
    lib_memory_copy((lib_u8 *)ram + 0x1000u, body, sizeof(body));
    ram[0x4000u / 4u] = 0xbeef0310u;
    lib_u32 *stack = ram + 0x4100u / 4u;
    stack[-1] = stack[-2] = 0x55u;
    x86_core_whp_test_completions = 0u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[4].Reg32 = 0x4100u;
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    /* Absent target page must not commit either push. */
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && !x86_core_whp_test_completions);
    lib_test_assert(stack[-1] == 0x55u && stack[-2] == 0x55u);
    lib_test_assert(x86_core_whp_test_registers[4].Reg32 == 0x4100u && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x109u);
    ram[0x3004u / 4u] = 0x1023u;
    /* Combined permission denied. A read cannot authorize the PUSH. */
    x86_core_whp_test_denied = LIB_TRUE;
    x86_core_whp_test_seed(&s);
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && !x86_core_whp_test_completions);
    lib_test_assert(stack[-1] == 0x55u && stack[-2] == 0x55u);
    x86_core_whp_test_denied = LIB_FALSE;
    x86_core_whp_test_stack_walks = 0u;
    x86_core_whp_test_seed(&s);
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_completions == 1u);
    lib_test_assert(x86_core_whp_test_stack_walks == 1u);
    lib_test_assert(stack[-1] == 0xbeef0310u && stack[-2] == 0x114u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x1006u && x86_core_whp_test_registers[4].Reg32 == 0x40f8u);
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 2u && x86_core_whp_test_sample == 0x69u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x116u && x86_core_whp_test_registers[4].Reg32 == 0x4100u);
}

static void x86_core_whp_test_overlap(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    /* DWORD store, interior byte replacement, carry through that byte,
     * read back and publish only if the final MMIO write is reached. */
    const lib_u8 code[] = {
        0xc7,0x06,0xff,0,0x22,0x11, 0xc6,0x46,1,0x55,
        0x66,0x83,0x06,1, 0x8a,0x46,1, 0x88,0x07
    };
    x86_core_whp_store s = {0};
    lib_memory_copy((lib_u8 *)ram + 0x109u, code, sizeof(code));
    ram[0x4000u / 4u] = 0x77u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[6].Reg32 = 0x4000u;
    x86_core_whp_test_registers[7].Reg32 = 0x5000u;
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && ram[0x4000u / 4u] == 0x77u);
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_sample == 0x56u);
    lib_test_assert(ram[0x4000u / 4u] == 0x11225600u);
    /* A same-page hit still cannot span a second page. Roll back the
     * tentative byte if the following DWORD crosses the boundary. */
    const lib_u8 split[] = {0xc6,0x06,0x22, 0x8b,0x06, 0x88,0x07};
    lib_memory_copy((lib_u8 *)ram + 0x109u, split, sizeof(split));
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[6].Reg32 = 0x4fffu;
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    const lib_u8 before = ((lib_u8 *)ram)[0x4fffu];
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && ((lib_u8 *)ram)[0x4fffu] == before);
    x86_core_whp_test_registers[6].Reg32 = 0x4000u;
    /* Thirty writes to a single slot must fit in the bounded journal. */
    const lib_u8 loop[] = {0xfe,0x06,0xe2,0xfc,0x8a,0x06,0x88,0x07};
    lib_memory_copy((lib_u8 *)ram + 0x109u, loop, sizeof(loop));
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[1].Reg32 = 30u;
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_sample == 30u && x86_core_whp_test_transfers == 1u);
    lib_test_assert(ram[0x4000u / 4u] == 0x1122561eu);
}

static void x86_core_whp_test_exchange_add(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    /* XADD [ECX],EAX must remain speculative until the MMIO store. */
    const lib_u8 code[] = {0x0f,0xc1,0x01,0xf4,0x07};
    x86_core_whp_store s = {0};
    lib_u8 *ip = (lib_u8 *)ram + 0x109u;
    lib_memory_copy(ip, code, sizeof(code));
    ram[0x4000u / 4u] = 0xffffffe1u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[1].Reg32 = 0x4000u;
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && x86_core_whp_test_registers[0].Reg32 == 32u);
    lib_test_assert(ram[0x4000u / 4u] == 0xffffffe1u);
    ip[3] = 0x88u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[1].Reg32 = 0x4000u;
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_sample == 0xe1u);
    lib_test_assert(x86_core_whp_test_registers[0].Reg32 == 0xffffffe1u && ram[0x4000u / 4u] == 1u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg32 & 1u);
}

static void x86_core_whp_test_memory_product(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    /* CLI, DIV [ESI], IMUL EAX,[ESI], MOV [EDI],AL. Divide errors must
     * leave IF and the dividend intact for native replay. */
    const lib_u8 code[] = {0xfa,0xf7,0x36,0x0f,0xaf,0x06,0x88,0x07};
    x86_core_whp_store s = {0};
    lib_memory_copy((lib_u8 *)ram + 0x109u, code, sizeof(code));
    ram[0x4000u / 4u] = 0u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[2].Reg32 = 0u;
    x86_core_whp_test_registers[6].Reg32 = 0x4000u;
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && x86_core_whp_test_registers[0].Reg32 == 32u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg32 == 0x203u && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x109u);
    ram[0x4000u / 4u] = 3u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[2].Reg32 = 0u;
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_sample == 30u);
    lib_test_assert(x86_core_whp_test_registers[2].Reg32 == 2u && !(x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg32 & 0x200u));
}

static void x86_core_whp_test_extension_jump(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    /* MOVZX CX,[disp32], MOVSX EDX,CL, JMP [disp32], JMP ESI.
     * A jump into unavailable memory must roll back all four. */
    const lib_u8 code[] = {
        0x66,0x0f,0xb6,0x0d,4,0x40,0,0, 0x0f,0xbe,0xd1, 0xff,0x25,0,0x40,0,0
    };
    const lib_u8 body[] = {0xff,0xe6, 0x88,0x0f};
    lib_memory_copy((lib_u8 *)ram + 0x109u, code, sizeof(code));
    lib_memory_copy((lib_u8 *)ram + 0x1000u, body, sizeof(body));
    ram[0x4000u / 4u] = 0x1000u;
    ram[0x4004u / 4u] = 0x80u;
    x86_core_whp_store s = {0};
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[1].Reg32 = 0x1234ffffu;
    x86_core_whp_test_registers[6].Reg32 = 0x5000u;
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && x86_core_whp_test_registers[1].Reg32 == 0x1234ffffu);
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[1].Reg32 = 0x1234ffffu;
    x86_core_whp_test_registers[6].Reg32 = 0x1002u;
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_sample == 0x80u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x1004u && x86_core_whp_test_registers[1].Reg32 == 0x12340080u);
    lib_test_assert(x86_core_whp_test_registers[2].Reg32 == 0xffffff80u && x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg32 == 0x203u);
}

static void x86_core_whp_test_indirect(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    static const lib_u8 call[] = {
        0xf0,0x09,0x54,0x24,4, 0xff,0x15,0,0x40,0,0, 0x88,0x07
    };
    static const lib_u8 body[] = {0xec,0xc3};
    const x86_core_base_port_bus ports = {x86_core_whp_test_input, x86_core_whp_test_complete};
    x86_core_whp_store s = {.bus = &ports};
    lib_memory_copy((lib_u8 *)ram + 0x109u, call, sizeof(call));
    lib_memory_copy((lib_u8 *)ram + 0x1000u, body, sizeof(body));
    lib_u32 *stack = ram + 0x4100u / 4u;
    stack[1] = stack[-1] = 1u;
    ram[0x4000u / 4u] = 0x5000u;
    x86_core_whp_test_completions = 0u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[4].Reg32 = 0x4100u;
    x86_core_whp_test_registers[2].Reg32 = 0x310u;
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && !x86_core_whp_test_completions);
    lib_test_assert(stack[1] == 1u && stack[-1] == 1u);
    ram[0x4000u / 4u] = 0x1000u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[2].Reg32 = 0x310u;
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_completions == 1u);
    lib_test_assert(stack[1] == 0x311u && stack[-1] == 0x114u);
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 2u && x86_core_whp_test_sample == 0x69u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x116u && x86_core_whp_test_registers[4].Reg32 == 0x4100u);

    /* Word flags round trip between two transfers. A changed IF must
     * return to the VP without publishing the tentative pop. */
    const lib_u8 flags[] = {0x66,0x9c,0x66,0x9d,0xeb,0x00,0x88,0x07};
    lib_memory_copy((lib_u8 *)ram + 0x109u, flags, sizeof(flags));
    stack[-1] = 0x12345678u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[4].Reg32 = 0x4100u;
    lib_test_assert(x86_core_whp_test_resume(&s, map) && stack[-1] == 0x02035678u);
    lib_test_assert(x86_core_whp_test_registers[4].Reg32 == 0x4100u &&
        x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg32 == 0x203u);
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[4].Reg32 = 0x40feu;
    x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg32 = 3u;
    lib_memory_copy((lib_u8 *)ram + 0x109u, flags + 2u, sizeof(flags) - 2u);
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers);
    lib_test_assert(x86_core_whp_test_registers[4].Reg32 == 0x40feu && stack[-1] == 0x02035678u);
    x86_core_whp_test_registers[4].Reg32 = 0x4100u;

    /* Register-indirect CALL must not publish a stack slot on a miss. */
    const lib_u8 direct[] = {0xff,0xd6,0x88,0x07};
    lib_memory_copy((lib_u8 *)ram + 0x109u, direct, sizeof(direct));
    stack[-1] = 0x55u;
    x86_core_whp_test_completions = 0u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[2].Reg32 = 0x310u;
    x86_core_whp_test_registers[6].Reg32 = 0x5000u;
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && stack[-1] == 0x55u);
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[2].Reg32 = 0x310u;
    x86_core_whp_test_registers[6].Reg32 = 0x1000u;
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_completions == 1u && stack[-1] == 0x10bu);
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 2u && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x10du);
    lib_test_assert(x86_core_whp_test_registers[4].Reg32 == 0x4100u);
}

static void x86_core_whp_test_split_helper(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    /* Write a byte, push its containing DWORD and call through a
     * dispatch table. The target jumps to a third code page. */
    static const lib_u8 call[] = {
        0xc6,0x45,0x0c,0x10, 0xff,0x75,0x0c, 0xff,0x15,0,0x40,0,0, 0x88,0x07
    };
    static const lib_u8 jump[] = {0xe9,0xfb,0x6f,0,0};
    static const lib_u8 body[] = {0x66,0x8b,0x54,0x24,4,0xec,0xc2,4,0};
    const x86_core_base_port_bus ports = {x86_core_whp_test_input, x86_core_whp_test_complete};
    x86_core_whp_store s = {.bus = &ports};
    lib_memory_copy((lib_u8 *)ram + 0x109u, call, sizeof(call));
    lib_memory_copy((lib_u8 *)ram + 0x1000u, jump, sizeof(jump));
    lib_memory_copy((lib_u8 *)ram + 0x8000u, body, sizeof(body));
    ram[0x4000u / 4u] = 0x1000u;
    ram[0x400cu / 4u] = 0xbeef0300u;
    x86_core_whp_test_completions = 0u;
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[4].Reg32 = 0x4100u;
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && !x86_core_whp_test_completions);
    lib_test_assert(ram[0x400cu / 4u] == 0xbeef0300u);
    ram[0x3020u / 4u] = 0x8023u;
    x86_core_whp_test_seed(&s);
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_completions == 1u);
    lib_test_assert(ram[0x40fcu / 4u] == 0xbeef0310u);
    lib_test_assert(x86_core_whp_test_resume(&s, map) && x86_core_whp_test_transfers == 2u && x86_core_whp_test_sample == 0x69u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x118u && x86_core_whp_test_registers[4].Reg32 == 0x4100u);
    ram[0x3020u / 4u] = 0u;
}

static void x86_core_whp_test_boundary(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    /* JMP to a short conditional branch split across two pages.
     * Two changes of the same local must forward into MOVZX. */
    static const lib_u8 tail[] = {
        0x74,0, 0xff,0x45,0, 0xff,0x45,0, 0x0f,0xb6,0x45,0, 0x88,0x07
    };
    lib_u8 *code = (lib_u8 *)ram + 0x109u;
    code[0] = 0xe9u;
    code[1] = 0xf1u;
    code[2] = 0x0eu;
    code[3] = code[4] = 0u;
    lib_memory_copy((lib_u8 *)ram + 0xfffu, tail, sizeof(tail));
    x86_core_whp_store s = {0};
    x86_core_whp_test_seed(&s);
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    ram[0x4000u / 4u] = 0x1122u;
    ram[0x3004u / 4u] = 0u;
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !x86_core_whp_test_transfers && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x109u);
    ram[0x3004u / 4u] = 0x1023u;
    x86_core_whp_test_seed(&s);
    const x86_core_base_devices bus = {.memory = x86_core_whp_test_record};
    lib_bool hit = LIB_FALSE;
    lib_test_assert(x86_core_whp_store_next(&s, LIB_NULL, map, &bus, LIB_NULL, &hit) == LIB_STATUS_OK);
    lib_test_assert(hit && x86_core_whp_test_transfers == 1u && x86_core_whp_test_sample == 0x24u && s.dirty);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x109u);
    ram[0x3004u / 4u] = 0u;
    lib_test_assert(!x86_core_whp_test_resume(&s, map) && !s.dirty && x86_core_whp_test_transfers == 1u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0xfffu + sizeof(tail));
    ram[0x3004u / 4u] = 0x1023u;
    lib_test_assert(x86_core_whp_test_registers[0].Reg32 == 0x24u && ram[0x4000u / 4u] == 0x1124u);
}

static void x86_core_whp_test_cursor(x86_core_whp_store *s, x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    /* INC [cursor], MOV ECX,[cursor], MOV AL,[attribute], MOV [ECX],AL */
    static const lib_u8 code[] = {
        0xff,0x05,0,0x40,0,0, 0x8b,0x0d,0,0x40,0,0, 0xa0,4,0x40,0,0, 0x88,1
    };
    lib_u8 *ip = (lib_u8 *)ram + 0x109u;
    lib_memory_copy(ip, code, sizeof(code));
    lib_u32 *slot = ram + 0x4000u / 4u;
    x86_core_whp_test_seed(s);
    slot[0] = x86_core_whp_test_address++;
    slot[1] = 73u;
    lib_test_assert(x86_core_whp_test_resume(s, map) && x86_core_whp_test_sample == 73u && x86_core_whp_test_transfers == 1u);
    lib_test_assert(slot[0] == x86_core_whp_test_address && x86_core_whp_test_registers[1].Reg32 == x86_core_whp_test_address);
    x86_core_whp_test_seed(s);
    slot[0] = x86_core_whp_test_address;
    ip[8] = 1u;
    lib_test_assert(!x86_core_whp_test_resume(s, map) && !x86_core_whp_test_transfers && slot[0] == x86_core_whp_test_address);
    ip[8] = 0u;
    x86_core_whp_test_seed(s);
    ip[12] = 0xf4u;
    lib_test_assert(!x86_core_whp_test_resume(s, map) && !x86_core_whp_test_transfers && slot[0] == x86_core_whp_test_address);
    x86_core_whp_test_seed(s);
    *ip = 0xf7u;
    ip[1] = 0xf1u;
    x86_core_whp_test_registers[1].Reg64 = 0u;
    lib_test_assert(!x86_core_whp_test_resume(s, map) && !x86_core_whp_test_transfers && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x109u);
    x86_core_whp_test_seed(s);
    *ip = 0xf3u;
    ip[1] = 0xaeu;
    x86_core_whp_test_registers[7].Reg32 = x86_core_whp_test_address;
    x86_core_whp_test_registers[0].Reg32 = x86_core_whp_test_sample;
    x86_core_whp_test_registers[1].Reg32 = 2u;
    lib_test_assert(x86_core_whp_test_resume(s, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x109u);
    ++x86_core_whp_test_address;
    ++x86_core_whp_test_sample;
    lib_test_assert(x86_core_whp_test_resume(s, map) && x86_core_whp_test_transfers == 2u && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x10bu);
    lib_test_assert(!(x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg32 & 64u));
}

static void x86_core_whp_test_segmented(x86_core_base_machine_memory_map *map, lib_u8 *ram)
{
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    x86_core_whp_store store = {0};
    event.ExitReason = WHvRunVpExitReasonMemoryAccess;
    event.VpContext.Cs.Attributes = 0x9bu;
    event.VpContext.Cs.Limit = 65535u;
    event.MemoryAccess.AccessInfo.AccessType = WHvMemoryAccessWrite;
    event.MemoryAccess.AccessInfo.GpaUnmapped = 1u;
    event.MemoryAccess.Gpa = x86_core_whp_test_address = 0xa0000u;
    event.MemoryAccess.InstructionByteCount = 2u;
    event.MemoryAccess.InstructionBytes[0] = 0xf3u;
    event.MemoryAccess.InstructionBytes[1] = 0xa4u;
    lib_memory_set(x86_core_whp_test_registers, 0, sizeof(x86_core_whp_test_registers));
    x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment.Attributes = 0x93u;
    x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment.Limit = 65535u;
    x86_core_whp_test_registers[X86_CORE_WHP_SS] = x86_core_whp_test_registers[X86_CORE_WHP_ES] = x86_core_whp_test_registers[X86_CORE_WHP_DS];
    x86_core_whp_test_registers[X86_CORE_WHP_ES].Segment.Selector = 0xa000u;
    x86_core_whp_test_registers[X86_CORE_WHP_ES].Segment.Base = x86_core_whp_test_address;
    x86_core_whp_test_registers[6].Reg32 = 0x4000u;
    x86_core_whp_test_registers[1].Reg32 = 0xaaaa0001u;
    ram[0x4000u] = 31u;
    ram[0] = 0xf3u;
    ram[1] = 0xa4u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_resume(&store, map) && x86_core_whp_test_sample == 31u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 2u && x86_core_whp_test_registers[1].Reg32 == 0xaaaa0000u);
    ram[2] = 0x26u;
    ram[3] = 0x88u;
    ram[4] = 0x07u;
    x86_core_whp_test_registers[0].Reg8 = 77u;
    event.VpContext.Rip = 2u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_resume(&store, map) && x86_core_whp_test_sample == 77u);
    /* DEC [BP-4], ADD [pointer],2, MOV ES:[BX],AL */
    static const lib_u8 pair[] = {0xff,0x4e,0xfc,0x83,0x06,0x20,0x40,0x02,0x26,0x88,0x07};
    x86_core_whp_test_registers[5].Reg32 = 0x4014u;
    x86_core_whp_test_registers[0].Reg32 = 0x391cu;
    ram[0x4010u] = 5u;
    lib_memory_copy(ram + 5u, pair, sizeof(pair));
    event.VpContext.Rip = 5u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_resume(&store, map) && x86_core_whp_test_sample == 0x1cu);
    lib_test_assert(ram[0x4010u] == 4u && ram[0x4020u] == 2u);
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 = 5u;
    ram[10u] = 0x11u;
    ram[0x4011u] = ram[0x4012u] = 0u;
    ram[13u] = 0xf4u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(!x86_core_whp_test_resume(&store, map) && ram[0x4010u] == 4u);
    lib_test_assert(!ram[0x4011u] && !ram[0x4012u]);
    ram[13u] = 0x26u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_resume(&store, map) && x86_core_whp_test_sample == 0x1cu);
    lib_test_assert(ram[0x4010u] == 3u && ram[0x4011u] == 2u && !ram[0x4012u]);

    /* Cross two helper pages, splitting an instruction at 0xfff.
     * TEST a staged RAM byte, push FLAGS, forward that byte into MOVSB. */
    static const lib_u8 helpers[] = {0xe9,0xf7,0x0f};
    static const lib_u8 split[] = {0x66,0x90,0xe9,0xfd,0x0f};
    static const lib_u8 copy[] = {
        0xc6,0x06,0x10,0x40,0x44,0xf6,0x06,0x10,0x40,0x10,0x9c,0xa4
    };
    lib_memory_copy(ram + 5u, helpers, sizeof(helpers));
    lib_memory_copy(ram + 0xfffu, split, sizeof(split));
    lib_memory_copy(ram + 0x2001u, copy, sizeof(copy));
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 = 5u;
    x86_core_whp_test_registers[4].Reg32 = 0xabcd4032u;
    x86_core_whp_test_registers[6].Reg32 = 0x4010u;
    x86_core_whp_test_registers[7].Reg32 = 0u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_resume(&store, map) && x86_core_whp_test_sample == 0x44u && ram[0x4010u] == x86_core_whp_test_sample);
    lib_test_assert(x86_core_whp_test_registers[4].Reg32 == 0xabcd4030u && (ram[0x4030u] & 64u));
    ram[0x200du] = 0xc2u;
    ram[0x200eu] = 2u;
    ram[0x200fu] = 0u;
    ram[0x4030u] = 2u;
    ram[0x4031u] = 0u;
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_resume(&store, map) && x86_core_whp_test_registers[4].Reg32 == 0xabcd4034u);
    lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 5u && x86_core_whp_test_sample == 0x1cu);
    /* Near CALL returns through the staged 16-bit stack slot. */
    static const lib_u8 call[] = {0xe8,3,0,0x26,0x88,0x07,0xc3};
    lib_memory_copy(ram + 5u, call, sizeof(call));
    x86_core_whp_store_observe(&store, &event);
    lib_test_assert(x86_core_whp_test_resume(&store, map) && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 11u);
    lib_test_assert(x86_core_whp_test_registers[4].Reg32 == 0xabcd4034u && ram[0x4032u] == 8u);
    lib_test_assert(ram[0x4033u] == 0u && x86_core_whp_test_sample == 0x1cu);
}

static void x86_core_whp_test_origin_context(void)
{
    const x86_core_base_port_bus ports = {x86_core_whp_test_input, x86_core_whp_test_complete};
    x86_core_whp_store s = {.bus = &ports};
    WHV_RUN_VP_EXIT_CONTEXT e = {0};
    e.VpContext.Cs.Attributes = 0xc09bu;
    e.VpContext.Cs.Limit = LIB_UINT32_MAX;
    e.VpContext.Rip = 0x81bb41aau;
    e.ExitReason = WHvRunVpExitReasonX64IoPortAccess;
    e.IoPortAccess.AccessInfo.AccessSize = 1u;
    for (lib_u32 i = 0u; i < 6u; ++i) {
        e.IoPortAccess.PortNumber = (lib_u16)(0xc022u + (i % 3u) * 256u);
        x86_core_whp_store_observe(&s, &e);
        if (i < 3u) s.origin[s.site].delay = (lib_u16)(i + 1u);
        else lib_test_assert(!s.remaining && s.origin[s.site].delay == i - 3u);
    }
    e.IoPortAccess.AccessInfo.StringOp = e.IoPortAccess.AccessInfo.RepPrefix = 1u;
    x86_core_whp_store_observe(&s, &e);
    lib_test_assert(s.remaining);
    s.origin[s.site].delay = 7u;
    e.IoPortAccess.PortNumber = 0xc122u;
    x86_core_whp_store_observe(&s, &e);
    lib_test_assert(s.remaining);

    e.ExitReason = WHvRunVpExitReasonMemoryAccess;
    e.MemoryAccess = (WHV_MEMORY_ACCESS_CONTEXT){0};
    e.MemoryAccess.AccessInfo.GpaUnmapped = 1u;
    e.MemoryAccess.AccessInfo.AccessType = WHvMemoryAccessWrite;
    e.MemoryAccess.InstructionByteCount = 1u;
    e.MemoryAccess.InstructionBytes[0] = 0xaau;
    e.MemoryAccess.Gpa = 0xa0000u;
    x86_core_whp_store_observe(&s, &e);
    lib_test_assert(s.remaining);
    s.origin[s.site].delay = 7u;
    e.MemoryAccess.Gpa = 0xb0000u;
    x86_core_whp_store_observe(&s, &e);
    lib_test_assert(s.remaining);
    e.MemoryAccess.Gpa = 0xa0100u;
    x86_core_whp_store_observe(&s, &e);
    lib_test_assert(!s.remaining);
    e.MemoryAccess.Gpa = 0xb0000u;
    x86_core_whp_store_observe(&s, &e);
    lib_test_assert(s.remaining && s.stream);
    e.VpContext.ExecutionState.InterruptShadow = 1u;
    x86_core_whp_store_observe(&s, &e);
    lib_test_assert(!s.remaining);
}

static void x86_core_whp_test_layout_identity(void)
{
    x86_core_whp_store s = {0};
    x86_core_whp_operand op = {0};
    lib_u8 bytes[8] = {0x05u, 1u, 0u, 2u, 0u};
    WHV_REGISTER_VALUE *v = s.registers;
    v[X86_CORE_WHP_CR0].Reg32 = 1u;
    for (lib_u32 i = 1u; i <= 2u; ++i) {
        v[X86_CORE_WHP_IP].Reg32 = 0u;
        v[0].Reg32 = i;
        lib_test_assert(x86_core_whp_scalar_step(&s, bytes, sizeof(bytes), &op));
        lib_test_assert(v[X86_CORE_WHP_IP].Reg32 == 5u && v[0].Reg32 == 0x20001u + i);
    }
    v[X86_CORE_WHP_IP].Reg32 = 0u;
    lib_test_assert(!x86_core_whp_scalar_step(&s, bytes, 4u, &op) && !v[X86_CORE_WHP_IP].Reg32);
    v[X86_CORE_WHP_CR0].Reg32 = 0u;
    lib_test_assert(x86_core_whp_scalar_step(&s, bytes, sizeof(bytes), &op));
    lib_test_assert(v[X86_CORE_WHP_IP].Reg32 == 3u && v[0].Reg32 == 0x20004u);
    v[X86_CORE_WHP_IP].Reg32 = 0u;
    bytes[0] = 0x2du;
    lib_test_assert(x86_core_whp_scalar_step(&s, bytes, sizeof(bytes), &op));
    lib_test_assert(v[0].Reg32 == 0x20003u);
}

/* Two dense INs earn a prefix. Two 136-step suffixes cost more
 * than returning to the VP. On a later phase the cheap final IN
 * repays that deficit before the grant ends. */
static void x86_core_whp_test_prefix(x86_core_base_machine_memory_map *map, lib_u8 *ram,
    const x86_core_base_port_bus *bus, WHV_RUN_VP_EXIT_CONTEXT *event)
{
    x86_core_whp_store s = {.bus = bus};
    lib_memory_set(ram + 0x201u, 0x90, 275u);
    ram[0x201u] = ram[0x202u] = ram[0x28au] = ram[0x312u] = ram[0x313u] = 0xecu;
    for (lib_u32 pass = 0; pass < 33u; ++pass) {
        x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
        x86_core_whp_store_observe(&s, event);
        lib_test_assert(x86_core_whp_test_next(&s, map) && x86_core_whp_test_next(&s, map));
        if (pass && pass < 32u) {
            lib_test_assert(!x86_core_whp_test_next(&s, map));
            lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x203u);
            continue;
        }
        lib_test_assert(x86_core_whp_test_next(&s, map) && x86_core_whp_test_next(&s, map));
        lib_test_assert(s.origin[s.site].cooldown == 31u);
        if (pass) {
            lib_test_assert(x86_core_whp_test_next(&s, map) && !s.origin[s.site].cooldown);
            lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x314u);
        }
    }
    lib_test_assert(x86_core_whp_test_transfers == 71u && x86_core_whp_test_completions == 71u);
    lib_memory_set(ram + 0x201u, 0, 275u);
}

static void x86_core_whp_test_failed_suffix(x86_core_base_machine_memory_map *map, lib_u8 *ram,
    const x86_core_base_port_bus *bus, WHV_RUN_VP_EXIT_CONTEXT *event)
{
    x86_core_whp_store s = {.bus = bus};
    x86_core_whp_test_transfers = x86_core_whp_test_completions = 0u;
    ram[0x201u] = ram[0x202u] = 0xecu;
    lib_memory_set(ram + 0x203u, 0x90, 80u);
    ram[0x253u] = 0xf4u;
    /* Changing EAX defeats the exact terminal match. The costly search
     * leaves the cursor intact until the next retry discovers a new IN. */
    for (lib_u32 pass = 0; pass < 33u; ++pass) {
        x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
        x86_core_whp_test_registers[0].Reg64 = pass << 8u;
        x86_core_whp_store_observe(&s, event);
        lib_test_assert(x86_core_whp_test_next(&s, map) && x86_core_whp_test_next(&s, map));
        lib_test_assert(s.remaining);
        const lib_u32 steps = s.steps;
        lib_test_assert(x86_core_whp_test_next(&s, map) == (pass == 32u));
        lib_test_assert((s.steps == steps) == (pass > 0u && pass < 32u));
        lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == (pass == 32u ? 0x254u : 0x203u));
        ram[0x253u] = 0xecu;
    }
    lib_test_assert(x86_core_whp_test_transfers == 67u && x86_core_whp_test_completions == 67u);
    /* One IN cannot pay for this search. Keep the whole-grant backoff. */
    s = (x86_core_whp_store){.bus = bus};
    lib_memory_set(ram + 0x202u, 0x90, 112u);
    ram[0x272u] = 0xf4u;
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
    x86_core_whp_store_observe(&s, event);
    lib_test_assert(x86_core_whp_test_next(&s, map) && !x86_core_whp_test_next(&s, map));
    lib_test_assert(!s.origin[s.site].cooldown && s.origin[s.site].delay == 1u);
    lib_test_assert(x86_core_whp_test_transfers == 68u && x86_core_whp_test_completions == 68u);
    lib_memory_set(ram + 0x201u, 0, 114u);
}

static void x86_core_whp_test_port_budget(x86_core_base_machine_memory_map *map, lib_u8 *ram, lib_bool real)
{
    const x86_core_base_port_bus bus = {x86_core_whp_test_input, x86_core_whp_test_complete};
    x86_core_whp_store s = {.bus = &bus};
    x86_core_whp_test_seed(&s);
    WHV_RUN_VP_EXIT_CONTEXT event = {0};
    event.ExitReason = WHvRunVpExitReasonX64IoPortAccess;
    event.VpContext.Cs.Attributes = real ? 0x9bu : 0xc09bu;
    event.VpContext.Cs.Limit = real ? 65535u : LIB_UINT32_MAX;
    event.VpContext.Rip = 0x200u;
    event.IoPortAccess.PortNumber = 0x310u;
    event.IoPortAccess.AccessInfo.AccessSize = 1u;
    x86_core_whp_test_registers[2].Reg32 = 0x310u;
    x86_core_whp_test_registers[X86_CORE_WHP_CR3].Reg32 = 0x5020u;
    x86_core_whp_test_registers[X86_CORE_WHP_CR4].Reg32 = real ? 0u : 0x20u;
    if (real) {
        x86_core_whp_test_registers[X86_CORE_WHP_CR0].Reg32 = 0u;
        x86_core_whp_test_registers[X86_CORE_WHP_FLAGS].Reg32 = 2u;
        x86_core_whp_test_registers[X86_CORE_WHP_DS].Segment = (WHV_X64_SEGMENT_REGISTER){.Limit = 65535u, .Attributes = 0x93u};
        x86_core_whp_test_registers[X86_CORE_WHP_SS] = x86_core_whp_test_registers[X86_CORE_WHP_ES] = x86_core_whp_test_registers[X86_CORE_WHP_DS];
    }
    const lib_u32 limit = real ? 64u : 144u;
    ram[0x200u] = 0xecu;
    lib_memory_set(ram + 0x201u, 0x90, limit);
    lib_memory_set(ram + 0x201u + limit, 0xec, 6u);
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
    x86_core_whp_test_completions = 0u;
    x86_core_whp_store_observe(&s, &event);
    lib_test_assert(!x86_core_whp_test_next(&s, map) && !x86_core_whp_test_transfers && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x201u);
    if (!real) {
        /* Repeated long probes consume work without committing IN.
         * Saturate below PAIR_HINT and retry even at the maximum delay. */
        const lib_u16 delays[] = {127u,255u,511u,1023u,2047u,4095u,4095u};
        for (lib_u32 i = 0; i < sizeof(delays) / sizeof(delays[0]); ++i) {
            if (i) lib_test_assert(!x86_core_whp_test_next(&s, map));
            lib_test_assert(s.steps == limit && s.walks == 1u && s.origin[s.site].delay == delays[i]);
            for (lib_u32 j = 0; j < delays[i]; ++j) {
                x86_core_whp_store_observe(&s, &event);
                lib_test_assert(!s.remaining);
            }
            x86_core_whp_store_observe(&s, &event);
            lib_test_assert(s.remaining && !x86_core_whp_test_transfers && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x201u);
        }
        ram[0x201u] = 0xecu;
        ram[0x202u] = 0xf4u;
        lib_test_assert(x86_core_whp_test_next(&s, map) && !x86_core_whp_test_next(&s, map));
        lib_test_assert(!s.origin[s.site].penalty && x86_core_whp_test_transfers == 1u && x86_core_whp_test_completions == 1u);
        x86_core_whp_test_transfers = x86_core_whp_test_completions = 0u;
        x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
        ram[0x201u] = ram[0x202u] = 0x90u;
    }
    ram[0x200u + limit] = 0xecu;
    s = (x86_core_whp_store){.bus = &bus};
    x86_core_whp_store_observe(&s, &event);
    lib_test_assert(x86_core_whp_test_next(&s, map) && x86_core_whp_test_completions == 1u);
    if (real) return;
    for (lib_u32 i = 0u; i < 3u; ++i) lib_test_assert(x86_core_whp_test_next(&s, map));
    x86_core_whp_origin *origin = &s.origin[s.site];
    origin->costly_remaining = (lib_u16)s.remaining;
    origin->costly_ip = x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32;
    origin->cooldown = 1u;
    lib_test_assert(!x86_core_whp_test_next(&s, map) && !origin->cooldown && !s.remaining);
    lib_test_assert(x86_core_whp_test_transfers == 4u && x86_core_whp_test_completions == 4u && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == origin->costly_ip);
    lib_test_assert(!s.origin[s.site].delay);

    /* The same long prefix with only one transfer loses. Back off
     * exponentially, then recover when several short transfers return. */
    ram[0x201u + limit] = 0xf4u;
    for (lib_u32 round = 0u; round < 2u; ++round) {
        x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
        x86_core_whp_store_observe(&s, &event);
        lib_test_assert(x86_core_whp_test_next(&s, map));
        if (s.remaining) lib_test_assert(!x86_core_whp_test_next(&s, map));
        const lib_u32 skip = round ? 3u : 1u;
        lib_test_assert(s.origin[s.site].delay == skip && origin->penalty == skip);
        for (lib_u32 i = 0u; i < skip; ++i) {
            x86_core_whp_store_observe(&s, &event);
            lib_test_assert(!s.remaining);
        }
    }
    lib_test_assert(x86_core_whp_test_transfers == 6u && x86_core_whp_test_completions == 6u);
    lib_memory_set(ram + 0x201u, 0xec, 3u);
    ram[0x204u] = 0xf4u;
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
    x86_core_whp_store_observe(&s, &event);
    for (lib_u32 i = 0u; i < 3u; ++i) lib_test_assert(x86_core_whp_test_next(&s, map));
    lib_test_assert(!x86_core_whp_test_next(&s, map) && !origin->penalty && !s.origin[s.site].delay);
    lib_test_assert(x86_core_whp_test_transfers == 9u && x86_core_whp_test_completions == 9u);

    /* Eight new PAE proofs after a productive prefix. The first pass
     * commits the last IN. On replay leave the entire tail to the VP. */
    s = (x86_core_whp_store){.bus = &bus};
    lib_memory_set(ram + 0x201u, 0xec, 8u);
    lib_u32 offset = 0x209u;
    for (lib_u32 page = 8u; page < 16u; ++page) {
        const lib_u32 source = page << 12;
        const lib_u32 entry = source | 0x23u;
        lib_memory_copy(ram + 0x7000u + page * 8u, &entry, sizeof(entry));
        ram[offset++] = 0xa1u; /* MOV EAX, moffs32 */
        lib_memory_copy(ram + offset, &source, sizeof(source));
        offset += sizeof(source);
    }
    ram[offset++] = 0xecu;
    for (lib_u32 pass = 0; pass < 2u; ++pass) {
        x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
        x86_core_whp_store_observe(&s, &event);
        for (lib_u32 i = 0; i < 8u; ++i) lib_test_assert(x86_core_whp_test_next(&s, map));
        lib_test_assert(x86_core_whp_test_next(&s, map) == (pass == 0u));
        lib_test_assert(x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == (pass ? 0x209u : offset));
    }
    lib_test_assert(x86_core_whp_test_transfers == 26u && x86_core_whp_test_completions == 26u);
    lib_memory_set(ram + 0x7040u, 0, 64u);

    /* Reuse the directory backing only inside a grant. Switching the
     * PDPT with the same instruction address must re-read its leaf. */
    ram[0x201u] = 0xa1u;
    const lib_u32 source = 0x4000u;
    lib_memory_copy(ram + 0x202u, &source, sizeof(source));
    ram[0x206u] = 0xecu;
    s = (x86_core_whp_store){.bus = &bus};
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
    x86_core_whp_store_observe(&s, &event);
    lib_test_assert(x86_core_whp_test_next(&s, map) && s.walks == 2u && x86_core_whp_test_transfers == 27u);
    const lib_u32 directory = 0x9001u;
    const lib_u32 table = 0xa023u;
    const lib_u32 code_entry = 0x23u;
    lib_memory_copy(ram + 0x5040u, &directory, 4u);
    lib_memory_copy(ram + 0x9000u, &table, 4u);
    lib_memory_copy(ram + 0xa000u, &code_entry, 4u);
    x86_core_whp_test_registers[X86_CORE_WHP_CR3].Reg32 = 0x5040u;
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0x201u;
    x86_core_whp_store_observe(&s, &event);
    lib_test_assert(!x86_core_whp_test_next(&s, map) && s.walks == 1u && x86_core_whp_test_transfers == 27u);
    x86_core_whp_test_registers[X86_CORE_WHP_CR3].Reg32 = 0x5020u;

    /* The final byte is a complete IN. The next PAE page is absent. */
    s = (x86_core_whp_store){.bus = &bus};
    event.VpContext.Rip = 0xffeu;
    ram[0xffeu] = ram[0xfffu] = 0xecu;
    x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg64 = 0xfffu;
    x86_core_whp_store_observe(&s, &event);
    lib_test_assert(x86_core_whp_test_next(&s, map) && x86_core_whp_test_registers[X86_CORE_WHP_IP].Reg32 == 0x1000u);
    lib_test_assert(s.walks == 1u && !s.code_count && x86_core_whp_test_transfers == 28u);
    lib_test_assert(!x86_core_whp_test_next(&s, map) && x86_core_whp_test_transfers == 28u && x86_core_whp_test_completions == 28u);
    ram[0xffeu] = ram[0xfffu] = 0u;
    event.VpContext.Rip = 0x200u;
    x86_core_whp_test_transfers = x86_core_whp_test_completions = 0u;
    x86_core_whp_test_prefix(map, ram, &bus, &event);
    x86_core_whp_test_failed_suffix(map, ram, &bus, &event);
}

static void x86_core_whp_test_pae(x86_core_base_machine_memory_map *map, lib_u32 *ram)
{
    /* Non-page-aligned PDPT, low identity pages, then a 2 MiB leaf. */
    const lib_u32 top = 0x5020u / 4u;
    const lib_u32 dir = 0x6000u / 4u;
    const lib_u32 tab = 0x7000u / 4u;
    x86_core_whp_test_registers[X86_CORE_WHP_CR4].Reg64 = 0x20u;
    ram[top] = 0x6001u;
    ram[dir] = 0x7023u;
    ram[tab] = 0x23u;
    ram[tab + 8u] = 0x4063u;
    ram[tab + 320u] = 0xa0063u;
    x86_core_whp_test_port_budget(map, (lib_u8 *)ram, LIB_TRUE);
    x86_core_whp_test_port_budget(map, (lib_u8 *)ram, LIB_FALSE);
    const lib_u32 changes[] = {top, dir, tab, tab + 8u, tab + 320u};
    for (lib_u32 i = 0u; i < 5u; ++i) {
        x86_core_whp_store store = {0};
        x86_core_whp_test_seed(&store);
        x86_core_whp_test_registers[X86_CORE_WHP_CR3].Reg64 = 0x5020u;
        lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_transfers == 1u);
        ram[changes[i] + 1u] ^= 0x80000000u;
        lib_test_assert(!x86_core_whp_test_next(&store, map) && x86_core_whp_test_transfers == 1u);
        ram[changes[i] + 1u] ^= 0x80000000u;
    }
    x86_core_whp_store nx = {0};
    x86_core_whp_test_seed(&nx);
    x86_core_whp_test_registers[X86_CORE_WHP_CR3].Reg64 = 0x5020u;
    x86_core_whp_test_deny_execute = LIB_TRUE;
    lib_test_assert(!x86_core_whp_test_next(&nx, map) && !x86_core_whp_test_transfers);
    x86_core_whp_test_deny_execute = LIB_FALSE;
    ram[dir] = 0xe3u;
    x86_core_whp_store large = {0};
    x86_core_whp_test_seed(&large);
    x86_core_whp_test_registers[X86_CORE_WHP_CR3].Reg64 = 0x5020u;
    lib_test_assert(x86_core_whp_test_next(&large, map) && x86_core_whp_test_next(&large, map) && x86_core_whp_test_transfers == 2u);
    ram[dir + 1u] = 1u;
    x86_core_whp_test_seed(&large);
    x86_core_whp_test_registers[X86_CORE_WHP_CR3].Reg64 = 0x5020u;
    lib_test_assert(!x86_core_whp_test_next(&large, map) && !x86_core_whp_test_transfers);
    x86_core_whp_test_registers[X86_CORE_WHP_CR4].Reg64 = 0u;
    ram[dir + 1u] = 0u;
}

int main(void)
{
    static const lib_u8 code[] = {
        0x8b,0x4d,0x10,0x8a,0x19,0x23,0xda,0x88,0x19,0x83,0xc1,0x50,
        0x48,0x89,0x4d,0x10,0x75,0xee
    };
    x86_core_base_machine_memory_map *map = x86_core_base_machine_memory_map_create(65536u,
        (x86_core_base_machine_address_decode){0u, LIB_UINT32_MAX, 0u}, LIB_NULL, LIB_NULL);
    lib_test_assert(map);
    x86_core_base_machine_memory_freeze_mappings(map);
    lib_u32 *ram = lib_uptr_to_pointer(x86_core_base_machine_memory_map_storage(map).backing);
    ram[0x2000u / 4u] = 0x3023u;
    ram[0x3000u / 4u] = 0x23u;
    ram[0x3000u / 4u + 4u] = 0x4063u;
    lib_u32 *pte = &ram[0x3000u / 4u + 0xa0u];
    *pte = 0xa0063u;
    lib_memory_copy(ram + 64u, code, sizeof(code));
    x86_core_whp_test_pae(map, ram);
    x86_core_whp_store store = {0};
    x86_core_whp_test_seed(&store);
    for (lib_u32 i = 0; i < 19u; ++i) {
        lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_transfers == i + 1u);
        lib_test_assert(x86_core_whp_test_registers[8].Reg64 == (i % 2u ? 0x109u : 0x105u));
        lib_test_assert(ram[0x4010u / 4u] == x86_core_whp_test_address);
    }
    /* At an arbitration cut after the read, the VP can execute AND. */
    lib_test_assert(x86_core_whp_test_registers[0].Reg64 == 22u && x86_core_whp_test_registers[1].Reg64 == 0xa0320u);
    lib_test_assert(x86_core_whp_test_registers[3].Reg8 == 0xa5u && x86_core_whp_test_registers[9].Reg64 == 0x202u);
    lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_registers[9].Reg64 == 0x206u);
    lib_test_assert(x86_core_whp_test_registers[3].Reg64 == 0x24u && x86_core_whp_test_transfers == 20u);
    ram[64] ^= 1u;
    lib_test_assert(!x86_core_whp_test_next(&store, map) && !store.remaining && x86_core_whp_test_transfers == 20u);
    ram[64] ^= 1u;
    x86_core_whp_test_seed(&store);
    lib_test_assert(x86_core_whp_test_next(&store, map));
    *pte ^= 2u;
    lib_test_assert(!x86_core_whp_test_next(&store, map) && x86_core_whp_test_transfers == 1u && x86_core_whp_test_registers[8].Reg64 == 0x105u);
    *pte ^= 2u;
    x86_core_whp_test_seed(&store);
    x86_core_whp_test_denied = LIB_TRUE;
    lib_test_assert(!x86_core_whp_test_next(&store, map) && !x86_core_whp_test_transfers);
    /* Reload the stack byte each turn, including a bus-master edit. */
    static const lib_u8 fill[] = {0x8a,0x5d,0x10,0x88,0x19,0x41,0x48,0x75,0xf7};
    lib_memory_copy((lib_u8 *)ram + 0x104u, fill, sizeof(fill));
    x86_core_whp_test_denied = LIB_FALSE;
    x86_core_whp_test_reload = LIB_TRUE;
    x86_core_whp_test_seed(&store);
    for (lib_u32 i = 0; i < 2u; ++i) {
        ram[0x4010u / 4u] = 91u + i;
        lib_test_assert(x86_core_whp_test_next(&store, map) && x86_core_whp_test_transfers == i + 1u);
    }
    x86_core_whp_test_general = LIB_TRUE;
    x86_core_whp_test_immediate_ports(map, (lib_u8 *)ram);
    x86_core_whp_test_paired_ports(map, (lib_u8 *)ram);
    x86_core_whp_test_polling(map, (lib_u8 *)ram);
    x86_core_whp_test_real_outputs(map, (lib_u8 *)ram);
    x86_core_whp_test_scalar(&store, map, (lib_u8 *)ram);
    x86_core_whp_test_calculations();
    x86_core_whp_test_origin_context();
    x86_core_whp_test_layout_identity();
    x86_core_whp_test_move_exit();
    x86_core_whp_test_string_matrix();
    x86_core_whp_test_cursor(&store, map, ram);
    x86_core_whp_test_local_apic(map, ram);
    x86_core_whp_test_helper(map, ram);
    x86_core_whp_test_overlap(map, ram);
    x86_core_whp_test_exchange_add(map, ram);
    x86_core_whp_test_memory_product(map, ram);
    x86_core_whp_test_extension_jump(map, ram);
    x86_core_whp_test_indirect(map, ram);
    x86_core_whp_test_split_helper(map, ram);
    x86_core_whp_test_boundary(map, ram);
    x86_core_whp_test_segmented(map, (lib_u8 *)ram);
    x86_core_whp_test_reload = LIB_FALSE;
    x86_core_whp_test_device_flags(map, (lib_u8 *)ram);
    x86_core_base_machine_memory_map_destroy(map);
    return 0;
}
