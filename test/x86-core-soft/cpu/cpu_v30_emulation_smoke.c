#include "lib/types/memory_interface.h"
#include "support/cpu_v30_memory_fixture.h"
#include "lib/types/file_interface.h"

_Static_assert(X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_V30_NOMINAL_SOURCE==15 &&
    X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_V30_EMULATION_L2==16,
    "Append the compatibility model without moving existing origins");

typedef enum x86_core_soft_test_cpu_emulation_operation {
    X86_CORE_SOFT_TEST_CPU_BAD, X86_CORE_SOFT_TEST_CPU_NOP, X86_CORE_SOFT_TEST_CPU_LXI, X86_CORE_SOFT_TEST_CPU_STAX, X86_CORE_SOFT_TEST_CPU_INX, X86_CORE_SOFT_TEST_CPU_INR, X86_CORE_SOFT_TEST_CPU_DCR, X86_CORE_SOFT_TEST_CPU_MVI, X86_CORE_SOFT_TEST_CPU_RLC, X86_CORE_SOFT_TEST_CPU_DAD, X86_CORE_SOFT_TEST_CPU_LDAX, X86_CORE_SOFT_TEST_CPU_DCX, X86_CORE_SOFT_TEST_CPU_RRC,
    X86_CORE_SOFT_TEST_CPU_RAL, X86_CORE_SOFT_TEST_CPU_RAR, X86_CORE_SOFT_TEST_CPU_SHLD, X86_CORE_SOFT_TEST_CPU_DAA, X86_CORE_SOFT_TEST_CPU_LHLD, X86_CORE_SOFT_TEST_CPU_CMA, X86_CORE_SOFT_TEST_CPU_STA, X86_CORE_SOFT_TEST_CPU_STC, X86_CORE_SOFT_TEST_CPU_LDA, X86_CORE_SOFT_TEST_CPU_CMC, X86_CORE_SOFT_TEST_CPU_MOV, X86_CORE_SOFT_TEST_CPU_HALT,
    X86_CORE_SOFT_TEST_CPU_ADD, X86_CORE_SOFT_TEST_CPU_ADC, X86_CORE_SOFT_TEST_CPU_SUB, X86_CORE_SOFT_TEST_CPU_SBB, X86_CORE_SOFT_TEST_CPU_ANA, X86_CORE_SOFT_TEST_CPU_XRA, X86_CORE_SOFT_TEST_CPU_ORA, X86_CORE_SOFT_TEST_CPU_CMP, X86_CORE_SOFT_TEST_CPU_RET, X86_CORE_SOFT_TEST_CPU_POP, X86_CORE_SOFT_TEST_CPU_JMP, X86_CORE_SOFT_TEST_CPU_CALL, X86_CORE_SOFT_TEST_CPU_PUSH,
    X86_CORE_SOFT_TEST_CPU_ALUI, X86_CORE_SOFT_TEST_CPU_RST, X86_CORE_SOFT_TEST_CPU_OUT, X86_CORE_SOFT_TEST_CPU_IN, X86_CORE_SOFT_TEST_CPU_XTHL, X86_CORE_SOFT_TEST_CPU_PCHL, X86_CORE_SOFT_TEST_CPU_XCHG, X86_CORE_SOFT_TEST_CPU_ESC, X86_CORE_SOFT_TEST_CPU_DI, X86_CORE_SOFT_TEST_CPU_SPHL, X86_CORE_SOFT_TEST_CPU_EI
} x86_core_soft_test_cpu_emulation_operation;

/* Independent transcription of the documented opcode table. BAD slots are
 * not undocumented 8080 aliases, 8085 RIM/SIM or native x86 instructions. */
static const x86_core_soft_test_cpu_emulation_operation x86_core_soft_test_cpu_operations[256] = {
    X86_CORE_SOFT_TEST_CPU_NOP,X86_CORE_SOFT_TEST_CPU_LXI,X86_CORE_SOFT_TEST_CPU_STAX,X86_CORE_SOFT_TEST_CPU_INX,X86_CORE_SOFT_TEST_CPU_INR,X86_CORE_SOFT_TEST_CPU_DCR,X86_CORE_SOFT_TEST_CPU_MVI,X86_CORE_SOFT_TEST_CPU_RLC,X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_DAD,X86_CORE_SOFT_TEST_CPU_LDAX,X86_CORE_SOFT_TEST_CPU_DCX,X86_CORE_SOFT_TEST_CPU_INR,X86_CORE_SOFT_TEST_CPU_DCR,X86_CORE_SOFT_TEST_CPU_MVI,X86_CORE_SOFT_TEST_CPU_RRC,
    X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_LXI,X86_CORE_SOFT_TEST_CPU_STAX,X86_CORE_SOFT_TEST_CPU_INX,X86_CORE_SOFT_TEST_CPU_INR,X86_CORE_SOFT_TEST_CPU_DCR,X86_CORE_SOFT_TEST_CPU_MVI,X86_CORE_SOFT_TEST_CPU_RAL,X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_DAD,X86_CORE_SOFT_TEST_CPU_LDAX,X86_CORE_SOFT_TEST_CPU_DCX,X86_CORE_SOFT_TEST_CPU_INR,X86_CORE_SOFT_TEST_CPU_DCR,X86_CORE_SOFT_TEST_CPU_MVI,X86_CORE_SOFT_TEST_CPU_RAR,
    X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_LXI,X86_CORE_SOFT_TEST_CPU_SHLD,X86_CORE_SOFT_TEST_CPU_INX,X86_CORE_SOFT_TEST_CPU_INR,X86_CORE_SOFT_TEST_CPU_DCR,X86_CORE_SOFT_TEST_CPU_MVI,X86_CORE_SOFT_TEST_CPU_DAA,X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_DAD,X86_CORE_SOFT_TEST_CPU_LHLD,X86_CORE_SOFT_TEST_CPU_DCX,X86_CORE_SOFT_TEST_CPU_INR,X86_CORE_SOFT_TEST_CPU_DCR,X86_CORE_SOFT_TEST_CPU_MVI,X86_CORE_SOFT_TEST_CPU_CMA,
    X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_LXI,X86_CORE_SOFT_TEST_CPU_STA,X86_CORE_SOFT_TEST_CPU_INX,X86_CORE_SOFT_TEST_CPU_INR,X86_CORE_SOFT_TEST_CPU_DCR,X86_CORE_SOFT_TEST_CPU_MVI,X86_CORE_SOFT_TEST_CPU_STC,X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_DAD,X86_CORE_SOFT_TEST_CPU_LDA,X86_CORE_SOFT_TEST_CPU_DCX,X86_CORE_SOFT_TEST_CPU_INR,X86_CORE_SOFT_TEST_CPU_DCR,X86_CORE_SOFT_TEST_CPU_MVI,X86_CORE_SOFT_TEST_CPU_CMC,
    X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,
    X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,
    X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,
    X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_HALT,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,X86_CORE_SOFT_TEST_CPU_MOV,
    X86_CORE_SOFT_TEST_CPU_ADD,X86_CORE_SOFT_TEST_CPU_ADD,X86_CORE_SOFT_TEST_CPU_ADD,X86_CORE_SOFT_TEST_CPU_ADD,X86_CORE_SOFT_TEST_CPU_ADD,X86_CORE_SOFT_TEST_CPU_ADD,X86_CORE_SOFT_TEST_CPU_ADD,X86_CORE_SOFT_TEST_CPU_ADD,X86_CORE_SOFT_TEST_CPU_ADC,X86_CORE_SOFT_TEST_CPU_ADC,X86_CORE_SOFT_TEST_CPU_ADC,X86_CORE_SOFT_TEST_CPU_ADC,X86_CORE_SOFT_TEST_CPU_ADC,X86_CORE_SOFT_TEST_CPU_ADC,X86_CORE_SOFT_TEST_CPU_ADC,X86_CORE_SOFT_TEST_CPU_ADC,
    X86_CORE_SOFT_TEST_CPU_SUB,X86_CORE_SOFT_TEST_CPU_SUB,X86_CORE_SOFT_TEST_CPU_SUB,X86_CORE_SOFT_TEST_CPU_SUB,X86_CORE_SOFT_TEST_CPU_SUB,X86_CORE_SOFT_TEST_CPU_SUB,X86_CORE_SOFT_TEST_CPU_SUB,X86_CORE_SOFT_TEST_CPU_SUB,X86_CORE_SOFT_TEST_CPU_SBB,X86_CORE_SOFT_TEST_CPU_SBB,X86_CORE_SOFT_TEST_CPU_SBB,X86_CORE_SOFT_TEST_CPU_SBB,X86_CORE_SOFT_TEST_CPU_SBB,X86_CORE_SOFT_TEST_CPU_SBB,X86_CORE_SOFT_TEST_CPU_SBB,X86_CORE_SOFT_TEST_CPU_SBB,
    X86_CORE_SOFT_TEST_CPU_ANA,X86_CORE_SOFT_TEST_CPU_ANA,X86_CORE_SOFT_TEST_CPU_ANA,X86_CORE_SOFT_TEST_CPU_ANA,X86_CORE_SOFT_TEST_CPU_ANA,X86_CORE_SOFT_TEST_CPU_ANA,X86_CORE_SOFT_TEST_CPU_ANA,X86_CORE_SOFT_TEST_CPU_ANA,X86_CORE_SOFT_TEST_CPU_XRA,X86_CORE_SOFT_TEST_CPU_XRA,X86_CORE_SOFT_TEST_CPU_XRA,X86_CORE_SOFT_TEST_CPU_XRA,X86_CORE_SOFT_TEST_CPU_XRA,X86_CORE_SOFT_TEST_CPU_XRA,X86_CORE_SOFT_TEST_CPU_XRA,X86_CORE_SOFT_TEST_CPU_XRA,
    X86_CORE_SOFT_TEST_CPU_ORA,X86_CORE_SOFT_TEST_CPU_ORA,X86_CORE_SOFT_TEST_CPU_ORA,X86_CORE_SOFT_TEST_CPU_ORA,X86_CORE_SOFT_TEST_CPU_ORA,X86_CORE_SOFT_TEST_CPU_ORA,X86_CORE_SOFT_TEST_CPU_ORA,X86_CORE_SOFT_TEST_CPU_ORA,X86_CORE_SOFT_TEST_CPU_CMP,X86_CORE_SOFT_TEST_CPU_CMP,X86_CORE_SOFT_TEST_CPU_CMP,X86_CORE_SOFT_TEST_CPU_CMP,X86_CORE_SOFT_TEST_CPU_CMP,X86_CORE_SOFT_TEST_CPU_CMP,X86_CORE_SOFT_TEST_CPU_CMP,X86_CORE_SOFT_TEST_CPU_CMP,
    X86_CORE_SOFT_TEST_CPU_RET,X86_CORE_SOFT_TEST_CPU_POP,X86_CORE_SOFT_TEST_CPU_JMP,X86_CORE_SOFT_TEST_CPU_JMP,X86_CORE_SOFT_TEST_CPU_CALL,X86_CORE_SOFT_TEST_CPU_PUSH,X86_CORE_SOFT_TEST_CPU_ALUI,X86_CORE_SOFT_TEST_CPU_RST,X86_CORE_SOFT_TEST_CPU_RET,X86_CORE_SOFT_TEST_CPU_RET,X86_CORE_SOFT_TEST_CPU_JMP,X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_CALL,X86_CORE_SOFT_TEST_CPU_CALL,X86_CORE_SOFT_TEST_CPU_ALUI,X86_CORE_SOFT_TEST_CPU_RST,
    X86_CORE_SOFT_TEST_CPU_RET,X86_CORE_SOFT_TEST_CPU_POP,X86_CORE_SOFT_TEST_CPU_JMP,X86_CORE_SOFT_TEST_CPU_OUT,X86_CORE_SOFT_TEST_CPU_CALL,X86_CORE_SOFT_TEST_CPU_PUSH,X86_CORE_SOFT_TEST_CPU_ALUI,X86_CORE_SOFT_TEST_CPU_RST,X86_CORE_SOFT_TEST_CPU_RET,X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_JMP,X86_CORE_SOFT_TEST_CPU_IN,X86_CORE_SOFT_TEST_CPU_CALL,X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_ALUI,X86_CORE_SOFT_TEST_CPU_RST,
    X86_CORE_SOFT_TEST_CPU_RET,X86_CORE_SOFT_TEST_CPU_POP,X86_CORE_SOFT_TEST_CPU_JMP,X86_CORE_SOFT_TEST_CPU_XTHL,X86_CORE_SOFT_TEST_CPU_CALL,X86_CORE_SOFT_TEST_CPU_PUSH,X86_CORE_SOFT_TEST_CPU_ALUI,X86_CORE_SOFT_TEST_CPU_RST,X86_CORE_SOFT_TEST_CPU_RET,X86_CORE_SOFT_TEST_CPU_PCHL,X86_CORE_SOFT_TEST_CPU_JMP,X86_CORE_SOFT_TEST_CPU_XCHG,X86_CORE_SOFT_TEST_CPU_CALL,X86_CORE_SOFT_TEST_CPU_ESC,X86_CORE_SOFT_TEST_CPU_ALUI,X86_CORE_SOFT_TEST_CPU_RST,
    X86_CORE_SOFT_TEST_CPU_RET,X86_CORE_SOFT_TEST_CPU_POP,X86_CORE_SOFT_TEST_CPU_JMP,X86_CORE_SOFT_TEST_CPU_DI,X86_CORE_SOFT_TEST_CPU_CALL,X86_CORE_SOFT_TEST_CPU_PUSH,X86_CORE_SOFT_TEST_CPU_ALUI,X86_CORE_SOFT_TEST_CPU_RST,X86_CORE_SOFT_TEST_CPU_RET,X86_CORE_SOFT_TEST_CPU_SPHL,X86_CORE_SOFT_TEST_CPU_JMP,X86_CORE_SOFT_TEST_CPU_EI,X86_CORE_SOFT_TEST_CPU_CALL,X86_CORE_SOFT_TEST_CPU_BAD,X86_CORE_SOFT_TEST_CPU_ALUI,X86_CORE_SOFT_TEST_CPU_RST
};

typedef struct x86_core_soft_test_cpu_emulation_fixture {
    x86_core_soft_test_cpu_support_v30_memory_fixture ram;
    lib_u16 port;
    lib_u8 port_data, port_seen;
    lib_bool port_write, port_failed, port_active;
    lib_u32 port_calls, port_completions, port_phases;
} x86_core_soft_test_cpu_emulation_fixture;

static lib_status x86_core_soft_test_cpu_emulation_port(void *opaque, lib_u16 port, lib_u8 bytes,
    lib_bool write, lib_u32 *value)
{
    x86_core_soft_test_cpu_emulation_fixture *fixture = opaque;
    fixture->ram.invalid |= port != fixture->port || bytes != 1u ||
        write != fixture->port_write || fixture->port_active;
    ++fixture->port_calls;
    if (fixture->port_failed) return LIB_STATUS_IO_ERROR;
    fixture->port_active = LIB_TRUE;
    if (write) fixture->port_seen = (lib_u8)*value;
    else *value = fixture->port_data;
    return LIB_STATUS_OK;
}

static void x86_core_soft_test_cpu_emulation_complete(void *opaque, lib_u16 port, lib_u8 bytes, lib_bool write)
{
    x86_core_soft_test_cpu_emulation_fixture *fixture = opaque;
    fixture->ram.invalid |= port != fixture->port || bytes != 1u ||
        write != fixture->port_write || !fixture->port_active ||
        !fixture->ram.bus.instructions.data.flagIgnore ||
        (!write && fixture->ram.bus.cpu.data.al != fixture->port_data);
    fixture->port_active = LIB_FALSE;
    ++fixture->port_completions;
}

static lib_u64 x86_core_soft_test_cpu_emulation_cycle(void *opaque, x86_core_soft_cpu_external_cycle_phase phase,
    x86_core_base_cpu_external_cycle_space space, lib_u32 address, lib_u8 bytes,
    lib_u8 write, x86_core_base_cpu_memory_access_provenance provenance)
{
    x86_core_soft_test_cpu_emulation_fixture *fixture = opaque;
    if (space == X86_CORE_BASE_CPU_EXTERNAL_CYCLE_SPACE_PORT) {
        fixture->ram.invalid |= address != fixture->port || bytes != 1u ||
            write != fixture->port_write || provenance != X86_CORE_BASE_CPU_MEMORY_ACCESS_DATA ||
            phase != (fixture->port_phases == 0u ? X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_BEGIN :
                fixture->port_failed ? X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_CANCEL :
                    X86_CORE_SOFT_CPU_EXTERNAL_CYCLE_PHASE_COMMIT);
        ++fixture->port_phases;
        return 0u;
    }
    return x86_core_soft_test_cpu_support_v30_memory_cycle(opaque,phase,space,address,bytes,write,provenance);
}

static lib_u8 x86_core_soft_test_cpu_emulation_length(lib_u8 opcode)
{
    switch (x86_core_soft_test_cpu_operations[opcode]) {
    case X86_CORE_SOFT_TEST_CPU_BAD: return 0u;
    case X86_CORE_SOFT_TEST_CPU_LXI: case X86_CORE_SOFT_TEST_CPU_SHLD: case X86_CORE_SOFT_TEST_CPU_LHLD: case X86_CORE_SOFT_TEST_CPU_STA: case X86_CORE_SOFT_TEST_CPU_LDA: case X86_CORE_SOFT_TEST_CPU_JMP: case X86_CORE_SOFT_TEST_CPU_CALL: return 3u;
    case X86_CORE_SOFT_TEST_CPU_MVI: case X86_CORE_SOFT_TEST_CPU_ALUI: case X86_CORE_SOFT_TEST_CPU_OUT: case X86_CORE_SOFT_TEST_CPU_IN: case X86_CORE_SOFT_TEST_CPU_ESC: return 2u;
    default: return 1u;
    }
}

static void x86_core_soft_test_cpu_emulation_code(x86_core_soft_test_cpu_emulation_fixture *fixture, lib_u16 pc,
    lib_u8 opcode, lib_u16 immediate)
{
    const lib_u8 code[] = {opcode,(lib_u8)immediate,(lib_u8)(immediate >> 8u),0u,0u,0u};
    for (lib_u8 byte = 0u; byte < sizeof(code); ++byte)
        fixture->ram.memory[fixture->ram.bus.cpu.data.cs.base+(lib_u16)(pc+byte)] = code[byte];
    fixture->ram.bus.cpu.data.eip = pc;
}

static void x86_core_soft_test_cpu_emulation_prepare(x86_core_soft_test_cpu_emulation_fixture *fixture, lib_u8 opcode,
    lib_u16 pc, lib_u16 immediate, lib_u16 stack, lib_u16 hl, lib_u32 flags, lib_u8 alias)
{
    static const x86_core_soft_cpu_bus_provider provider = {
        .read_memory=x86_core_soft_test_cpu_support_v30_memory_read,.write_memory=x86_core_soft_test_cpu_support_v30_memory_write,
        .ports = {x86_core_soft_test_cpu_emulation_port, x86_core_soft_test_cpu_emulation_complete},
        .interrupt_pending=x86_core_soft_test_cpu_support_bus_pending,.acknowledge_interrupt=x86_core_soft_test_cpu_support_bus_acknowledge
    };
    x86_core_soft_test_cpu_support_v30_memory_restart(&fixture->ram);
    lib_memory_set(&fixture->port,0,sizeof(*fixture)-lib_offsetof(x86_core_soft_test_cpu_emulation_fixture,port));
    fixture->ram.bus.execution.bus = &provider;
    fixture->ram.bus.execution.bus_context = fixture;
    x86_core_soft_cpu_execution_context_bind_external_cycle_provider(&fixture->ram.bus.execution,
        x86_core_soft_test_cpu_emulation_cycle,fixture);
    x86_core_soft_cpu_registers *cpu = &fixture->ram.bus.cpu;
    cpu->data.eax = 0xa5679b83u;
    cpu->data.ebx = 0xb6780000u | hl;
    cpu->data.ecx = 0xc7892315u;
    cpu->data.edx = 0xd89a3426u;
    cpu->data.ebp = 0xe9ab0000u | stack;
    cpu->data.esi = 0xfabc5648u;
    cpu->data.edi = 0x1bcd6759u;
    cpu->data.esp = 0x2cde786au;
    cpu->data.eflags = flags;
    if (alias == 1u) { cpu->data.ds.base=cpu->data.cs.base; cpu->data.ds.selector=cpu->data.cs.selector; }
    if (alias == 2u) { cpu->data.ds.base=0u; cpu->data.ds.selector=0u; }
    const lib_u16 addresses[] = {hl,cpu->data.cx,cpu->data.dx,stack,immediate};
    for (lib_u8 item = 0u; item < sizeof(addresses)/sizeof(addresses[0]); ++item)
        for (lib_i8 delta = -2; delta <= 2; ++delta)
            fixture->ram.memory[cpu->data.ds.base+(lib_u16)(addresses[item]+delta)] =
                (lib_u8)(0x69u+17u*item+delta);
    x86_core_soft_test_cpu_emulation_code(fixture,pc,opcode,immediate);
    fixture->port = (lib_u8)immediate;
    fixture->port_write = opcode == 0xd3u;
    fixture->port_data = 0x96u;
}

static lib_u8 *x86_core_soft_test_cpu_emulation_register(x86_core_soft_cpu_registers *cpu, lib_u8 reg)
{
    lib_u8 *const registers[] = {&cpu->data.ch,&cpu->data.cl,&cpu->data.dh,
        &cpu->data.dl,&cpu->data.bh,&cpu->data.bl,LIB_NULL,&cpu->data.al};
    return registers[reg];
}

static lib_u16 *x86_core_soft_test_cpu_emulation_pair(x86_core_soft_cpu_registers *cpu, lib_u8 pair)
{
    lib_u16 *const pairs[] = {&cpu->data.cx,&cpu->data.dx,&cpu->data.bx,&cpu->data.bp};
    return pairs[pair];
}

static lib_u16 x86_core_soft_test_cpu_emulation_planned_word(const x86_core_soft_test_cpu_emulation_fixture *fixture,
    x86_core_soft_test_cpu_support_v30_memory_plan *plan, lib_u16 offset)
{
    lib_u16 word = 0u;
    for (lib_u8 byte = 0u; byte < 2u; ++byte) {
        const lib_u32 address = fixture->ram.bus.cpu.data.ds.base+(lib_u16)(offset+byte);
        lib_u8 value = fixture->ram.memory[address];
        for (lib_u8 previous = 0u; previous < plan->count; ++previous) {
            const x86_core_soft_test_cpu_support_v30_memory_expected_transfer *transfer = &plan->transfers[previous];
            if (transfer->write && transfer->address == address) value = (lib_u8)transfer->value;
        }
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,&fixture->ram,address,1u,LIB_FALSE,value);
        word |= (lib_u16)value << (8u*byte);
    }
    return word;
}

static void x86_core_soft_test_cpu_emulation_plan_word(const x86_core_soft_test_cpu_emulation_fixture *fixture, x86_core_soft_test_cpu_support_v30_memory_plan *plan,
    lib_u16 offset, lib_u16 word, lib_bool push)
{
    for (lib_u8 byte = 0u; byte < 2u; ++byte) {
        const lib_u8 part = push ? (lib_u8)(1u-byte) : byte;
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,&fixture->ram,
            fixture->ram.bus.cpu.data.ds.base+(lib_u16)(offset+part),1u,LIB_TRUE,
            (lib_u8)(word >> (8u*part)));
    }
}

static lib_u8 x86_core_soft_test_cpu_emulation_szp(lib_u8 value)
{
    lib_u8 ones = 0u;
    for (lib_u8 bit = 0u; bit < 8u; ++bit) ones += (value >> bit) & 1u;
    return (value & 0x80u) | (value == 0u ? 0x40u : 0u) | (!(ones & 1u) ? 4u : 0u);
}

static lib_u32 x86_core_soft_test_cpu_emulation_flags(lib_u8 packed)
{
    static const lib_u8 masks[]={1u,4u,16u,64u,128u};
    lib_u32 flags=0xc02u;
    for (lib_u8 bit=0u; bit < sizeof(masks); ++bit)
        if (packed & (1u << bit)) flags |= masks[bit];
    return flags;
}

/* Independent integer/boolean oracle, not the production native ALU/flag
 * routines. Subtraction AC is the carry of A + ~operand + !borrow. */
static lib_u8 x86_core_soft_test_cpu_emulation_alu(lib_u8 group, lib_u8 a, lib_u8 b, lib_u32 *flags)
{
    const lib_u8 carry = (lib_u8)(*flags & 1u);
    lib_u16 wide;
    lib_bool auxiliary, cy;
    switch (group) {
    case 0u: case 1u:
        wide = (lib_u16)(a+b+(group == 1u ? carry : 0u));
        auxiliary = (a & 15u)+(b & 15u)+(group == 1u ? carry : 0u) > 15u;
        cy = wide > 255u;
        break;
    case 2u: case 3u: case 7u: {
        const lib_u16 subtrahend = (lib_u16)(b+(group == 3u ? carry : 0u));
        wide = (lib_u16)(a-subtrahend);
        auxiliary = (a & 15u)+(15u-(b & 15u))+(group == 3u ? 1u-carry : 1u) > 15u;
        cy = a < subtrahend;
        break;
    }
    case 4u: wide=a & b; auxiliary=!!((a | b) & 8u); cy=LIB_FALSE; break;
    case 5u: wide=a ^ b; auxiliary=LIB_FALSE; cy=LIB_FALSE; break;
    default: wide=a | b; auxiliary=LIB_FALSE; cy=LIB_FALSE; break;
    }
    *flags = (*flags & ~0xffu) | 2u | x86_core_soft_test_cpu_emulation_szp((lib_u8)wide) |
        (auxiliary ? 16u : 0u) | (cy ? 1u : 0u);
    return (lib_u8)wide;
}

static lib_bool x86_core_soft_test_cpu_emulation_condition(lib_u32 flags, lib_u8 condition)
{
    static const lib_u8 masks[] = {0x40u,0x40u,1u,1u,4u,4u,0x80u,0x80u};
    return (flags & masks[condition]) ? !!(condition & 1u) : !(condition & 1u);
}

static void x86_core_soft_test_cpu_emulation_expected(x86_core_soft_test_cpu_emulation_fixture *fixture, lib_u8 opcode,
    lib_u16 immediate, x86_core_soft_cpu_registers *expected, x86_core_soft_test_cpu_support_v30_memory_plan *plan)
{
    const x86_core_soft_test_cpu_emulation_operation op = x86_core_soft_test_cpu_operations[opcode];
    const lib_u8 reg = (opcode/8u) % 8u, source = opcode % 8u, pair = (opcode/16u) % 4u;
    const lib_u16 address = expected->data.bx;
    lib_u8 value = 0u;
    lib_u16 word;
    expected->data.eip = (lib_u16)(expected->data.eip+x86_core_soft_test_cpu_emulation_length(opcode));
    if ((op >= X86_CORE_SOFT_TEST_CPU_ADD && op <= X86_CORE_SOFT_TEST_CPU_CMP) || op == X86_CORE_SOFT_TEST_CPU_MOV || op == X86_CORE_SOFT_TEST_CPU_INR || op == X86_CORE_SOFT_TEST_CPU_DCR) {
        const lib_u8 operand = op == X86_CORE_SOFT_TEST_CPU_INR || op == X86_CORE_SOFT_TEST_CPU_DCR ? reg : source;
        if (operand == 6u) {
            value = fixture->ram.memory[expected->data.ds.base+address];
            x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,&fixture->ram,expected->data.ds.base+address,1u,LIB_FALSE,value);
        } else value = *x86_core_soft_test_cpu_emulation_register(expected,operand);
    }
    switch (op) {
    case X86_CORE_SOFT_TEST_CPU_BAD: case X86_CORE_SOFT_TEST_CPU_ESC: expected->data.eip=fixture->ram.bus.cpu.data.eip; break;
    case X86_CORE_SOFT_TEST_CPU_NOP: break;
    case X86_CORE_SOFT_TEST_CPU_LXI: *x86_core_soft_test_cpu_emulation_pair(expected,pair)=immediate; break;
    case X86_CORE_SOFT_TEST_CPU_STAX:
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,&fixture->ram,expected->data.ds.base+
            *x86_core_soft_test_cpu_emulation_pair(expected,pair),1u,LIB_TRUE,expected->data.al);
        break;
    case X86_CORE_SOFT_TEST_CPU_LDAX: expected->data.al=fixture->ram.memory[expected->data.ds.base+*x86_core_soft_test_cpu_emulation_pair(expected,pair)];
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,&fixture->ram,expected->data.ds.base+
            *x86_core_soft_test_cpu_emulation_pair(expected,pair),1u,LIB_FALSE,expected->data.al);
        break;
    case X86_CORE_SOFT_TEST_CPU_INX: ++*x86_core_soft_test_cpu_emulation_pair(expected,pair); break;
    case X86_CORE_SOFT_TEST_CPU_DCX: --*x86_core_soft_test_cpu_emulation_pair(expected,pair); break;
    case X86_CORE_SOFT_TEST_CPU_DAD: {
        const lib_u32 sum=(lib_u32)address+*x86_core_soft_test_cpu_emulation_pair(expected,pair);
        expected->data.bx=(lib_u16)sum;
        expected->data.eflags=(expected->data.eflags & ~1u) | (sum > 65535u);
        break;
    }
    case X86_CORE_SOFT_TEST_CPU_INR: case X86_CORE_SOFT_TEST_CPU_DCR: {
        const lib_u8 old_carry=(lib_u8)(expected->data.eflags & 1u);
        value=x86_core_soft_test_cpu_emulation_alu(op == X86_CORE_SOFT_TEST_CPU_INR ? 0u : 2u,value,1u,&expected->data.eflags);
        expected->data.eflags=(expected->data.eflags & ~1u) | old_carry;
        if (reg == 6u) x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,&fixture->ram,expected->data.ds.base+address,1u,LIB_TRUE,value);
        else *x86_core_soft_test_cpu_emulation_register(expected,reg)=value;
        break;
    }
    case X86_CORE_SOFT_TEST_CPU_MVI: case X86_CORE_SOFT_TEST_CPU_MOV:
        if (op == X86_CORE_SOFT_TEST_CPU_MVI) value=(lib_u8)immediate;
        if (reg == 6u) x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,&fixture->ram,expected->data.ds.base+address,1u,LIB_TRUE,value);
        else *x86_core_soft_test_cpu_emulation_register(expected,reg)=value;
        break;
    case X86_CORE_SOFT_TEST_CPU_HALT: expected->data.flagHalt=LIB_TRUE; break;
    case X86_CORE_SOFT_TEST_CPU_ADD: case X86_CORE_SOFT_TEST_CPU_ADC: case X86_CORE_SOFT_TEST_CPU_SUB: case X86_CORE_SOFT_TEST_CPU_SBB: case X86_CORE_SOFT_TEST_CPU_ANA: case X86_CORE_SOFT_TEST_CPU_XRA: case X86_CORE_SOFT_TEST_CPU_ORA: case X86_CORE_SOFT_TEST_CPU_CMP: case X86_CORE_SOFT_TEST_CPU_ALUI: {
        const lib_u8 group=op == X86_CORE_SOFT_TEST_CPU_ALUI ? reg : (lib_u8)(op-X86_CORE_SOFT_TEST_CPU_ADD);
        const lib_u8 result=x86_core_soft_test_cpu_emulation_alu(group,expected->data.al,
            op == X86_CORE_SOFT_TEST_CPU_ALUI ? (lib_u8)immediate : value,&expected->data.eflags);
        if (group != 7u) expected->data.al=result;
        break;
    }
    case X86_CORE_SOFT_TEST_CPU_RLC: case X86_CORE_SOFT_TEST_CPU_RRC: case X86_CORE_SOFT_TEST_CPU_RAL: case X86_CORE_SOFT_TEST_CPU_RAR: {
        const lib_u8 a=expected->data.al, carry=(lib_u8)(expected->data.eflags & 1u);
        const lib_bool left=op == X86_CORE_SOFT_TEST_CPU_RLC || op == X86_CORE_SOFT_TEST_CPU_RAL;
        const lib_u8 outgoing=left ? a >> 7u : a & 1u;
        expected->data.al=left ? (lib_u8)(a*2u+(op == X86_CORE_SOFT_TEST_CPU_RAL ? carry : outgoing)) :
            (lib_u8)(a/2u+128u*(op == X86_CORE_SOFT_TEST_CPU_RAR ? carry : outgoing));
        expected->data.eflags=(expected->data.eflags & ~1u) | outgoing;
        break;
    }
    case X86_CORE_SOFT_TEST_CPU_DAA: {
        lib_u16 adjusted=expected->data.al;
        const lib_bool low_adjust=(adjusted % 16u > 9u) || (expected->data.eflags & 16u);
        const lib_bool auxiliary=low_adjust && adjusted % 16u+6u > 15u;
        if (low_adjust) adjusted+=6u;
        const lib_bool high_adjust=adjusted/16u > 9u || (expected->data.eflags & 1u);
        if (high_adjust) adjusted+=0x60u;
        const lib_bool carry=adjusted > 255u || (expected->data.eflags & 1u);
        expected->data.al=(lib_u8)adjusted;
        expected->data.eflags=(expected->data.eflags & ~0xffu) | 2u |
            x86_core_soft_test_cpu_emulation_szp(expected->data.al) | (auxiliary ? 16u : 0u) | carry;
        break;
    }
    case X86_CORE_SOFT_TEST_CPU_CMA: expected->data.al=(lib_u8)~expected->data.al; break;
    case X86_CORE_SOFT_TEST_CPU_STC: expected->data.eflags |= 1u; break;
    case X86_CORE_SOFT_TEST_CPU_CMC: expected->data.eflags ^= 1u; break;
    case X86_CORE_SOFT_TEST_CPU_SHLD: x86_core_soft_test_cpu_emulation_plan_word(fixture,plan,immediate,address,LIB_FALSE); break;
    case X86_CORE_SOFT_TEST_CPU_LHLD: expected->data.bx=x86_core_soft_test_cpu_emulation_planned_word(fixture,plan,immediate); break;
    case X86_CORE_SOFT_TEST_CPU_STA: x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,&fixture->ram,expected->data.ds.base+immediate,
        1u,LIB_TRUE,expected->data.al); break;
    case X86_CORE_SOFT_TEST_CPU_LDA: expected->data.al=fixture->ram.memory[expected->data.ds.base+immediate];
        x86_core_soft_test_cpu_support_v30_memory_plan_transfer(plan,&fixture->ram,expected->data.ds.base+immediate,
            1u,LIB_FALSE,expected->data.al); break;
    case X86_CORE_SOFT_TEST_CPU_JMP: case X86_CORE_SOFT_TEST_CPU_CALL:
        if (opcode == 0xc3u || opcode == 0xcdu || x86_core_soft_test_cpu_emulation_condition(expected->data.eflags,reg)) {
            if (op == X86_CORE_SOFT_TEST_CPU_CALL) {
                expected->data.bp-=2u;
                x86_core_soft_test_cpu_emulation_plan_word(fixture,plan,expected->data.bp,(lib_u16)expected->data.eip,LIB_TRUE);
            }
            expected->data.eip=immediate;
        }
        break;
    case X86_CORE_SOFT_TEST_CPU_RET:
        if (opcode == 0xc9u || x86_core_soft_test_cpu_emulation_condition(expected->data.eflags,reg)) {
            expected->data.eip=x86_core_soft_test_cpu_emulation_planned_word(fixture,plan,expected->data.bp);
            expected->data.bp+=2u;
        }
        break;
    case X86_CORE_SOFT_TEST_CPU_RST:
        expected->data.bp-=2u;
        x86_core_soft_test_cpu_emulation_plan_word(fixture,plan,expected->data.bp,(lib_u16)expected->data.eip,LIB_TRUE);
        expected->data.eip=opcode & 0x38u;
        break;
    case X86_CORE_SOFT_TEST_CPU_PUSH:
        word=pair == 3u ? (lib_u16)(256u*expected->data.al+(expected->data.flags & 0xd5u)+2u) :
            *x86_core_soft_test_cpu_emulation_pair(expected,pair);
        expected->data.bp-=2u;
        x86_core_soft_test_cpu_emulation_plan_word(fixture,plan,expected->data.bp,word,LIB_TRUE);
        break;
    case X86_CORE_SOFT_TEST_CPU_POP:
        word=x86_core_soft_test_cpu_emulation_planned_word(fixture,plan,expected->data.bp);
        expected->data.bp+=2u;
        if (pair == 3u) {
            expected->data.al=(lib_u8)(word >> 8u);
            expected->data.eflags=(expected->data.eflags & ~0xffu) | (word & 0xd5u) | 2u;
        } else *x86_core_soft_test_cpu_emulation_pair(expected,pair)=word;
        break;
    case X86_CORE_SOFT_TEST_CPU_XTHL:
        word=x86_core_soft_test_cpu_emulation_planned_word(fixture,plan,expected->data.bp);
        x86_core_soft_test_cpu_emulation_plan_word(fixture,plan,expected->data.bp,address,LIB_FALSE);
        expected->data.bx=word;
        break;
    case X86_CORE_SOFT_TEST_CPU_PCHL: expected->data.eip=address; break;
    case X86_CORE_SOFT_TEST_CPU_XCHG: expected->data.bx=expected->data.dx; expected->data.dx=address; break;
    case X86_CORE_SOFT_TEST_CPU_SPHL: expected->data.bp=address; break;
    case X86_CORE_SOFT_TEST_CPU_IN: expected->data.al=fixture->port_data; break;
    case X86_CORE_SOFT_TEST_CPU_OUT: break;
    case X86_CORE_SOFT_TEST_CPU_EI: expected->data.eflags |= 0x200u; break;
    case X86_CORE_SOFT_TEST_CPU_DI: expected->data.eflags &= ~0x200u; break;
    }
}

static lib_i32 x86_core_soft_test_cpu_emulation_nominal(const x86_core_soft_test_cpu_emulation_fixture *fixture, const x86_core_soft_cpu_registers *before,
    lib_u8 opcode, const x86_core_soft_test_cpu_support_v30_memory_plan *plan)
{
    /* NEC8080AF printed194: independent operation table, not CPU dispatch. */
    static const lib_u8 base[]={
        [X86_CORE_SOFT_TEST_CPU_NOP]=4u,[X86_CORE_SOFT_TEST_CPU_LXI]=10u,[X86_CORE_SOFT_TEST_CPU_STAX]=7u,[X86_CORE_SOFT_TEST_CPU_INX]=5u,[X86_CORE_SOFT_TEST_CPU_INR]=5u,[X86_CORE_SOFT_TEST_CPU_DCR]=5u,[X86_CORE_SOFT_TEST_CPU_MVI]=7u,
        [X86_CORE_SOFT_TEST_CPU_RLC]=4u,[X86_CORE_SOFT_TEST_CPU_DAD]=10u,[X86_CORE_SOFT_TEST_CPU_LDAX]=7u,[X86_CORE_SOFT_TEST_CPU_DCX]=5u,[X86_CORE_SOFT_TEST_CPU_RRC]=4u,[X86_CORE_SOFT_TEST_CPU_RAL]=4u,[X86_CORE_SOFT_TEST_CPU_RAR]=4u,
        [X86_CORE_SOFT_TEST_CPU_SHLD]=16u,[X86_CORE_SOFT_TEST_CPU_DAA]=4u,[X86_CORE_SOFT_TEST_CPU_LHLD]=16u,[X86_CORE_SOFT_TEST_CPU_CMA]=4u,[X86_CORE_SOFT_TEST_CPU_STA]=13u,[X86_CORE_SOFT_TEST_CPU_STC]=4u,[X86_CORE_SOFT_TEST_CPU_LDA]=13u,
        [X86_CORE_SOFT_TEST_CPU_CMC]=4u,[X86_CORE_SOFT_TEST_CPU_MOV]=5u,[X86_CORE_SOFT_TEST_CPU_HALT]=7u,[X86_CORE_SOFT_TEST_CPU_ADD]=4u,[X86_CORE_SOFT_TEST_CPU_ADC]=4u,[X86_CORE_SOFT_TEST_CPU_SUB]=4u,[X86_CORE_SOFT_TEST_CPU_SBB]=4u,
        [X86_CORE_SOFT_TEST_CPU_ANA]=4u,[X86_CORE_SOFT_TEST_CPU_XRA]=4u,[X86_CORE_SOFT_TEST_CPU_ORA]=4u,[X86_CORE_SOFT_TEST_CPU_CMP]=4u,[X86_CORE_SOFT_TEST_CPU_RET]=10u,[X86_CORE_SOFT_TEST_CPU_POP]=10u,[X86_CORE_SOFT_TEST_CPU_JMP]=10u,
        [X86_CORE_SOFT_TEST_CPU_CALL]=17u,[X86_CORE_SOFT_TEST_CPU_PUSH]=11u,[X86_CORE_SOFT_TEST_CPU_ALUI]=7u,[X86_CORE_SOFT_TEST_CPU_RST]=11u,[X86_CORE_SOFT_TEST_CPU_OUT]=10u,[X86_CORE_SOFT_TEST_CPU_IN]=10u,
        [X86_CORE_SOFT_TEST_CPU_XTHL]=18u,[X86_CORE_SOFT_TEST_CPU_PCHL]=5u,[X86_CORE_SOFT_TEST_CPU_XCHG]=4u,[X86_CORE_SOFT_TEST_CPU_DI]=4u,[X86_CORE_SOFT_TEST_CPU_SPHL]=5u,[X86_CORE_SOFT_TEST_CPU_EI]=4u
    };
    const x86_core_soft_test_cpu_emulation_operation operation=x86_core_soft_test_cpu_operations[opcode];
    const lib_bool control=operation==X86_CORE_SOFT_TEST_CPU_RET || operation==X86_CORE_SOFT_TEST_CPU_JMP || operation==X86_CORE_SOFT_TEST_CPU_CALL ||
        operation==X86_CORE_SOFT_TEST_CPU_RST || operation==X86_CORE_SOFT_TEST_CPU_PCHL;
    const lib_bool taken=control && (operation==X86_CORE_SOFT_TEST_CPU_RST || operation==X86_CORE_SOFT_TEST_CPU_PCHL ||
        opcode==0xc9u || opcode==0xc3u || opcode==0xcdu ||
        x86_core_soft_test_cpu_emulation_condition(before->data.eflags,(opcode >> 3u) & 7u));
    lib_u64 clocks=base[operation];
    if (plan->count) {
        if (operation==X86_CORE_SOFT_TEST_CPU_MOV || operation==X86_CORE_SOFT_TEST_CPU_ADD || operation==X86_CORE_SOFT_TEST_CPU_ADC || operation==X86_CORE_SOFT_TEST_CPU_SUB ||
            operation==X86_CORE_SOFT_TEST_CPU_SBB || operation==X86_CORE_SOFT_TEST_CPU_ANA || operation==X86_CORE_SOFT_TEST_CPU_XRA || operation==X86_CORE_SOFT_TEST_CPU_ORA ||
            operation==X86_CORE_SOFT_TEST_CPU_CMP || operation==X86_CORE_SOFT_TEST_CPU_MVI) clocks=operation==X86_CORE_SOFT_TEST_CPU_MOV ? 7u :
                operation==X86_CORE_SOFT_TEST_CPU_MVI ? 10u : 7u;
        if (operation==X86_CORE_SOFT_TEST_CPU_INR || operation==X86_CORE_SOFT_TEST_CPU_DCR) clocks=10u;
    }
    if (operation==X86_CORE_SOFT_TEST_CPU_RET && opcode!=0xc9u) clocks=taken ? 11u : 5u;
    if (operation==X86_CORE_SOFT_TEST_CPU_CALL && !taken) clocks=11u;
    return x86_core_soft_test_cpu_support_v30_memory_check_nominal(&fixture->ram,clocks,0x01000000u | opcode,
        X86_CORE_BASE_CPU_TIMING_INPUT_MODE |
        (plan->count ? X86_CORE_BASE_CPU_TIMING_INPUT_MEMORY : 0u) |
        (control ? X86_CORE_BASE_CPU_TIMING_INPUT_CONTROL | X86_CORE_BASE_CPU_TIMING_INPUT_BRANCH : 0u) |
        (taken ? X86_CORE_BASE_CPU_TIMING_INPUT_BRANCH_TAKEN : 0u),
        X86_CORE_BASE_CPU_RETIREMENT_TIMING_ORIGIN_V30_EMULATION_L2);
}

static lib_i32 x86_core_soft_test_cpu_emulation_check(x86_core_soft_test_cpu_emulation_fixture *fixture, lib_u8 opcode,
    lib_u16 immediate, lib_bool deep)
{
    const x86_core_soft_cpu_registers before=fixture->ram.bus.cpu;
    x86_core_soft_cpu_registers expected=before;
    x86_core_soft_test_cpu_support_v30_memory_plan plan={0};
    x86_core_soft_test_cpu_emulation_expected(fixture,opcode,immediate,&expected,&plan);
    const lib_bool unsupported=x86_core_soft_test_cpu_operations[opcode] == X86_CORE_SOFT_TEST_CPU_BAD || x86_core_soft_test_cpu_operations[opcode] == X86_CORE_SOFT_TEST_CPU_ESC;
    if (deep) {
        x86_core_soft_cpu_instruction_lexeme lexeme;
        if (!!x86_core_soft_cpu_execution_preview_lexeme(&fixture->ram.bus.execution,&lexeme) == unsupported ||
            (!unsupported && (lexeme.byte_count != x86_core_soft_test_cpu_emulation_length(opcode) ||
                lexeme.component_count != (x86_core_soft_test_cpu_emulation_length(opcode) == 3u ? 2u : x86_core_soft_test_cpu_emulation_length(opcode)))) ||
            lib_memory_compare(&fixture->ram.bus.cpu,&before,sizeof(before)) ||
            fixture->ram.reads || fixture->ram.writes || fixture->ram.fetches ||
            fixture->port_calls || fixture->ram.phase_count) return 1;
        fixture->ram.record_count=fixture->ram.observations=0u;
    }
    x86_core_soft_cpu_execution_refresh(&fixture->ram.bus.execution);
    x86_core_soft_cpu_instruction_observation observation;
    x86_core_soft_cpu_execution_copy_observation(&fixture->ram.bus.execution,&observation);
    if (!unsupported && !observation.nec_emulation_mode) return 1;
    if (fixture->ram.bus.execution.stop_requested != unsupported ||
        fixture->ram.bus.faults != (lib_u32)unsupported || fixture->ram.bus.delivered_exceptions ||
        lib_memory_compare(&fixture->ram.bus.cpu,&expected,sizeof(expected)) ||
        x86_core_soft_test_cpu_support_v30_memory_check_plan(&fixture->ram,&plan,LIB_FALSE) || fixture->ram.invalid) {
        lib_c_printf("8080 opcode=%02x pc=%04x/%04x flags=%08x/%08x memory=%u stop=%u\n",
            opcode,(lib_u16)fixture->ram.bus.cpu.data.eip,(lib_u16)expected.data.eip,
            fixture->ram.bus.cpu.data.eflags,expected.data.eflags,plan.count,
            fixture->ram.bus.execution.stop_requested);
        return 1;
    }
    const lib_bool port=x86_core_soft_test_cpu_operations[opcode] == X86_CORE_SOFT_TEST_CPU_IN || x86_core_soft_test_cpu_operations[opcode] == X86_CORE_SOFT_TEST_CPU_OUT;
    if (fixture->port_calls != (lib_u32)port || fixture->port_completions != (lib_u32)port ||
        fixture->port_phases != 2u*(lib_u32)port || fixture->port_active ||
        (x86_core_soft_test_cpu_operations[opcode] == X86_CORE_SOFT_TEST_CPU_OUT && fixture->port_seen != before.data.al)) return 1;
    if (!unsupported && x86_core_soft_test_cpu_emulation_nominal(fixture,&before,opcode,&plan)) return 1;
    if (!deep || unsupported) return 0;
    const lib_u32 reads=fixture->ram.reads, writes=fixture->ram.writes,
        fetches=fixture->ram.fetches;
    for (lib_u8 kind=0u; kind < 4u; ++kind) {
        const lib_u32 count=kind == 0u ? reads : kind == 1u ? writes : kind == 2u ? fetches : port;
        for (lib_u32 ordinal=1u; ordinal <= count; ++ordinal) {
            x86_core_soft_test_cpu_emulation_fixture *retry=fixture;
            /* Recreate exactly the initial CPU/code/data, including aliases. */
            const lib_u8 alias=before.data.ds.base == before.data.cs.base ? 1u : before.data.ds.base == 0u ? 2u : 0u;
            x86_core_soft_test_cpu_emulation_prepare(retry,opcode,(lib_u16)before.data.eip,immediate,before.data.bp,
                before.data.bx,before.data.eflags,alias);
            retry->ram.bus.cpu=before;
            if (kind == 0u) retry->ram.fail_read=ordinal;
            else if (kind == 1u) retry->ram.fail_write=ordinal;
            else if (kind == 2u) retry->ram.fail_fetch=ordinal;
            else retry->port_failed=LIB_TRUE;
            x86_core_soft_cpu_execution_refresh(&retry->ram.bus.execution);
            if (!retry->ram.bus.execution.stop_requested || retry->ram.bus.faults != 1u ||
                x86_core_soft_cpu_capture_timing(&retry->ram.bus.execution).ticks ||
                retry->ram.bus.execution.completed_observation_valid ||
                retry->ram.bus.delivered_exceptions || retry->ram.invalid ||
                lib_memory_compare(&retry->ram.bus.cpu,&before,sizeof(before)) ||
                retry->port_active || retry->port_completions ||
                (kind != 2u && kind != 3u && x86_core_soft_test_cpu_support_v30_memory_check_plan(&retry->ram,&plan,LIB_TRUE))) {
                lib_c_printf("8080 failure opcode=%02x kind=%u ordinal=%u\n",opcode,kind,ordinal);
                return 1;
            }
        }
    }
    return 0;
}

static void x86_core_soft_test_cpu_emulation_store_word(x86_core_soft_test_cpu_emulation_fixture *fixture, lib_u32 address, lib_u16 word)
{
    fixture->ram.memory[address]=(lib_u8)word;
    fixture->ram.memory[address+1u]=(lib_u8)(word >> 8u);
}

static lib_i32 x86_core_soft_test_cpu_emulation_enter(x86_core_soft_test_cpu_emulation_fixture *fixture)
{
    const lib_u16 pc=(lib_u16)fixture->ram.bus.cpu.data.eip;
    fixture->ram.memory[0x80500u]=0x0fu;
    fixture->ram.memory[0x80501u]=0xffu;
    fixture->ram.memory[0x80502u]=0x80u;
    x86_core_soft_test_cpu_emulation_store_word(fixture,0x200u,pc);
    x86_core_soft_test_cpu_emulation_store_word(fixture,0x202u,0x8000u);
    fixture->ram.bus.cpu.data.eip=0x500u;
    fixture->ram.bus.cpu.data.eflags |= X86_CORE_SOFT_CPU_NEC_PSW_MD;
    x86_core_soft_cpu_execution_refresh(&fixture->ram.bus.execution);
    x86_core_soft_cpu_instruction_observation observation;
    x86_core_soft_cpu_execution_copy_observation(&fixture->ram.bus.execution,&observation);
    return fixture->ram.bus.execution.stop_requested ||
        observation.nec_emulation_mode ||
        !fixture->ram.bus.execution.nec_md_write_enabled ||
        (fixture->ram.bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD) ||
        fixture->ram.bus.cpu.data.eip != pc;
}

static lib_i32 x86_core_soft_test_cpu_emulation_program(void)
{
    static x86_core_soft_test_cpu_emulation_fixture fixture;
    static const lib_u8 program[]={
        0x31u,0x01u,0x07u,       /* LXI SP,0701 */
        0x21u,0xffu,0xffu,       /* LXI H,ffff */
        0x36u,0x36u,0x34u,0x7eu, /* MVI M,36; INR M; MOV A,M */
        0xc6u,0x05u,0xf5u,0xafu,0xf1u, /* ADI 5; PUSH PSW; XRA A; POP PSW */
        0xcdu,0x40u,0x02u,       /* CALL 0240 */
        0xd3u,0x27u,0xdbu,0x27u, /* OUT 27; IN 27 */
        0xedu,0xedu,0x81u,       /* CALLN 81 */
        0xedu,0xfdu              /* RETEM */
    };
    x86_core_soft_test_cpu_emulation_prepare(&fixture,0x0fu,0x100u,0x80ffu,0x902u,0x1234u,0x8c03u,0u);
    const lib_u32 native_sp=fixture.ram.bus.cpu.data.esp;
    const lib_u32 native_si=fixture.ram.bus.cpu.data.esi;
    x86_core_soft_test_cpu_emulation_store_word(&fixture,0x200u,0x200u);
    x86_core_soft_test_cpu_emulation_store_word(&fixture,0x202u,0x9000u);
    x86_core_soft_test_cpu_emulation_store_word(&fixture,0x204u,0x300u);
    x86_core_soft_test_cpu_emulation_store_word(&fixture,0x206u,0x8000u);
    lib_memory_copy(fixture.ram.memory+0x90200u,program,sizeof(program));
    fixture.ram.memory[0x90240u]=0x3cu; /* INR A */
    fixture.ram.memory[0x90241u]=0xc9u;
    fixture.ram.memory[0x80300u]=0x46u; /* Native INC SI; RETI */
    fixture.ram.memory[0x80301u]=0xcfu;
    fixture.port=0x27u;
    fixture.port_write=LIB_TRUE;
    lib_u8 retired=0u;
    do {
        if (fixture.ram.bus.cpu.data.cs.base == 0x90000u &&
            fixture.ram.bus.cpu.data.eip == 0x214u) {
            fixture.port_write=LIB_FALSE;
            fixture.port_phases=0u;
        }
        const lib_bool emulation=(fixture.ram.bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD)==0u;
        x86_core_soft_cpu_execution_refresh(&fixture.ram.bus.execution);
        x86_core_soft_cpu_instruction_observation observation;
        x86_core_soft_cpu_execution_copy_observation(&fixture.ram.bus.execution,&observation);
        if (observation.nec_emulation_mode!=emulation) return 1;
        if (fixture.ram.bus.execution.stop_requested || fixture.ram.invalid) return 1;
        if (++retired > 32u) return 1;
    } while (!(fixture.ram.bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD) ||
        fixture.ram.bus.cpu.data.cs.base != 0x80000u || fixture.ram.bus.cpu.data.eip != 0x103u);
    const x86_core_soft_cpu_registers *cpu=&fixture.ram.bus.cpu;
    return retired != 19u || cpu->data.al != 0x96u || cpu->data.ah != 0x9bu ||
        cpu->data.flags != 0x8c03u || cpu->data.bx != 0xffffu || cpu->data.bp != 0x701u ||
        cpu->data.esp != native_sp || cpu->data.esi != native_si+1u ||
        fixture.ram.memory[0x1ffffu] != 0x37u || fixture.port_calls != 2u ||
        fixture.port_completions != 2u || fixture.port_seen != 0x3du ||
        fixture.port_active || fixture.ram.bus.execution.nec_md_write_enabled;
}

static lib_i32 x86_core_soft_test_cpu_emulation_interrupts(void)
{
    static x86_core_soft_test_cpu_emulation_fixture fixture;
    /* EI cannot acknowledge INT until the following emulation instruction.
     * Native RETI then resumes that instruction's successor in 8080 mode. */
    x86_core_soft_test_cpu_emulation_prepare(&fixture,0xfbu,0x100u,0u,0x702u,0x1234u,2u,0u);
    if (x86_core_soft_test_cpu_emulation_enter(&fixture)) return 1;
    fixture.ram.memory[0x80101u]=0u;
    fixture.ram.memory[0x90200u]=0xcfu;
    x86_core_soft_test_cpu_emulation_store_word(&fixture,0xc0u,0x200u);
    x86_core_soft_test_cpu_emulation_store_word(&fixture,0xc2u,0x9000u);
    fixture.ram.bus.interrupt=LIB_TRUE;
    x86_core_soft_cpu_execution_refresh(&fixture.ram.bus.execution);
    if (fixture.ram.bus.cpu.data.eip != 0x101u || fixture.ram.bus.acknowledgements ||
        !(fixture.ram.bus.cpu.data.flags & 0x200u) ||
        fixture.ram.bus.execution.interrupt_shadow != X86_CORE_SOFT_CPU_INTERRUPT_SHADOW_INTR) return 1;
    x86_core_soft_cpu_execution_refresh(&fixture.ram.bus.execution);
    if (fixture.ram.bus.cpu.data.cs.base != 0x90000u || fixture.ram.bus.cpu.data.eip != 0x200u ||
        fixture.ram.bus.acknowledgements != 1u ||
        !(fixture.ram.bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD)) return 1;
    x86_core_soft_cpu_instruction_observation observation;
    x86_core_soft_cpu_execution_copy_observation(&fixture.ram.bus.execution,&observation);
    if (!observation.nec_emulation_mode) return 1;
    x86_core_soft_cpu_execution_refresh(&fixture.ram.bus.execution);
    if (fixture.ram.bus.cpu.data.cs.base != 0x80000u || fixture.ram.bus.cpu.data.eip != 0x102u ||
        (fixture.ram.bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD) ||
        fixture.ram.bus.execution.stop_requested) return 1;
    /* DI suppresses acknowledgement, but a held INT still wakes V30 HALT,
     * without a vector or mode change. Intel's existing IF-qualified wake stays. */
    for (lib_u8 native=0u; native < 2u; ++native)
        for (lib_u8 enabled=0u; enabled < 2u; ++enabled)
            for (lib_u8 nmi=0u; nmi < 2u; ++nmi) {
                x86_core_soft_test_cpu_emulation_prepare(&fixture,native ? 0xf4u : 0x76u,0x100u,0u,0x702u,0x1234u,
                    2u | (native ? X86_CORE_SOFT_CPU_NEC_PSW_MD : 0u) | (enabled ? 0x200u : 0u),0u);
                if (!native && x86_core_soft_test_cpu_emulation_enter(&fixture)) return 1;
                const x86_core_soft_cpu_registers before=fixture.ram.bus.cpu;
                const lib_u8 vector=nmi ? 2u : 0x30u;
                x86_core_soft_test_cpu_emulation_store_word(&fixture,4u*vector,0x200u);
                x86_core_soft_test_cpu_emulation_store_word(&fixture,4u*vector+2u,0x9000u);
                fixture.ram.memory[0x90200u]=0xcfu;
                x86_core_soft_cpu_execution_refresh(&fixture.ram.bus.execution);
                if (!fixture.ram.bus.cpu.data.flagHalt || fixture.ram.bus.cpu.data.eip != 0x101u) return 1;
                x86_core_soft_cpu_execution_refresh(&fixture.ram.bus.execution);
                if (!fixture.ram.bus.cpu.data.flagHalt || fixture.ram.bus.cpu.data.eip != 0x101u) return 1;
                if (nmi) {
                    if (!x86_core_soft_cpu_request_nmi(&fixture.ram.bus.execution)) return 1;
                } else fixture.ram.bus.interrupt=LIB_TRUE;
                x86_core_soft_cpu_execution_refresh(&fixture.ram.bus.execution);
                if (fixture.ram.bus.cpu.data.flagHalt || fixture.ram.bus.execution.stop_requested ||
                    fixture.ram.bus.acknowledgements != (lib_u32)(enabled && !nmi)) return 1;
                if (nmi || enabled) {
                    if (fixture.ram.bus.cpu.data.cs.base != 0x90000u ||
                        fixture.ram.bus.cpu.data.eip != 0x200u ||
                        !(fixture.ram.bus.cpu.data.flags & X86_CORE_SOFT_CPU_NEC_PSW_MD)) return 1;
                    x86_core_soft_cpu_execution_refresh(&fixture.ram.bus.execution);
                }
                x86_core_soft_cpu_registers expected=before;
                expected.data.eip=0x101u;
                if (lib_memory_compare(&fixture.ram.bus.cpu,&expected,sizeof(expected))) return 1;
            }
    x86_core_soft_test_cpu_emulation_prepare(&fixture,0xf3u,0x100u,0u,0x702u,0x1234u,0x202u,0u);
    fixture.ram.bus.interrupt=LIB_TRUE;
    x86_core_soft_cpu_execution_refresh(&fixture.ram.bus.execution);
    return fixture.ram.bus.execution.stop_requested || fixture.ram.bus.acknowledgements ||
        fixture.ram.bus.cpu.data.eip != 0x101u || (fixture.ram.bus.cpu.data.flags & 0x200u);
}

lib_i32 main(void)
{
    static x86_core_soft_test_cpu_emulation_fixture fixture;
    lib_u32 cases=0u, admitted=0u;
    for (lib_u16 opcode=0u; opcode < 256u; ++opcode) {
        if (x86_core_soft_test_cpu_operations[opcode] != X86_CORE_SOFT_TEST_CPU_BAD) ++admitted;
        for (lib_u8 flags=0u; flags < 32u; ++flags) {
            const lib_u32 psw=0x40000000u | x86_core_soft_test_cpu_emulation_flags(flags);
            x86_core_soft_test_cpu_emulation_prepare(&fixture,(lib_u8)opcode,0x100u,0x4567u,0x702u,0x1234u,psw,0u);
            if (x86_core_soft_test_cpu_emulation_check(&fixture,(lib_u8)opcode,0x4567u,flags == 0u)) return 1;
            ++cases;
        }
    }
    if (admitted != 245u) return 1;
    static const lib_u16 edges[]={0u,1u,0xfffeu,0xffffu};
    for (lib_u16 opcode=0u; opcode < 256u; ++opcode) {
        if (x86_core_soft_test_cpu_operations[opcode] == X86_CORE_SOFT_TEST_CPU_ESC) continue;
        for (lib_u8 edge=0u; edge < sizeof(edges)/sizeof(edges[0]); ++edge)
            for (lib_u8 alias=0u; alias < 3u; ++alias) {
                const lib_u16 pc=edges[edge], address=edges[3u-edge];
                x86_core_soft_test_cpu_emulation_prepare(&fixture,(lib_u8)opcode,pc,address,address,address,0xc97u,alias);
                if (x86_core_soft_test_cpu_emulation_check(&fixture,(lib_u8)opcode,address,LIB_TRUE)) return 1;
                ++cases;
            }
    }
    /* All 8 ALUs, every byte pair/carry through register, M and immediate.
     * Other register mappings are covered by the complete slot matrix. */
    for (lib_u8 group=0u; group < 8u; ++group)
        for (lib_u16 a=0u; a < 256u; ++a)
            for (lib_u16 b=0u; b < 256u; ++b)
                for (lib_u8 carry=0u; carry < 2u; ++carry)
                    for (lib_u8 operand=0u; operand < 3u; ++operand) {
                        const lib_u8 bases[]={0x80u,0x86u,0xc6u};
                        const lib_u8 opcode=(lib_u8)(bases[operand]+8u*group);
                        x86_core_soft_test_cpu_emulation_prepare(&fixture,opcode,0x100u,b,0x702u,0x1234u,0xc02u | carry,0u);
                        fixture.ram.bus.cpu.data.al=(lib_u8)a;
                        fixture.ram.bus.cpu.data.ch=(lib_u8)b;
                        fixture.ram.memory[0x11234u]=(lib_u8)b;
                        if (x86_core_soft_test_cpu_emulation_check(&fixture,opcode,b,LIB_FALSE)) return 1;
                        ++cases;
                    }
    for (lib_u16 a=0u; a < 256u; ++a)
        for (lib_u8 flags=0u; flags < 32u; ++flags) {
            static const lib_u8 unary[]={0x27u,0x07u,0x0fu,0x17u,0x1fu,0x3cu,0x3du};
            for (lib_u8 item=0u; item < sizeof(unary); ++item) {
                x86_core_soft_test_cpu_emulation_prepare(&fixture,unary[item],0x100u,0u,0x702u,0x1234u,x86_core_soft_test_cpu_emulation_flags(flags),0u);
                fixture.ram.bus.cpu.data.al=(lib_u8)a;
                if (x86_core_soft_test_cpu_emulation_check(&fixture,unary[item],0u,LIB_FALSE)) return 1;
                ++cases;
            }
        }
    for (lib_u8 pair=0u; pair < 4u; ++pair)
        for (lib_u32 value=0u; value < 65536u; ++value) {
            const lib_u8 opcodes[]={(lib_u8)(0x01u+16u*pair),(lib_u8)(0x03u+16u*pair),
                (lib_u8)(0x0bu+16u*pair),(lib_u8)(0x09u+16u*pair)};
            for (lib_u8 item=0u; item < sizeof(opcodes); ++item) {
                const lib_u8 opcode=opcodes[item];
                x86_core_soft_test_cpu_emulation_prepare(&fixture,opcode,0x100u,(lib_u16)value,0x702u,0x8001u,0xc97u,0u);
                *x86_core_soft_test_cpu_emulation_pair(&fixture.ram.bus.cpu,pair)=(lib_u16)value;
                if (x86_core_soft_test_cpu_emulation_check(&fixture,opcode,(lib_u16)value,LIB_FALSE)) return 1;
                ++cases;
            }
        }
    for (lib_u32 word=0u; word < 65536u; ++word) {
        x86_core_soft_test_cpu_emulation_prepare(&fixture,0xf1u,0x100u,0u,0x702u,0x1234u,0xc02u,0u);
        x86_core_soft_test_cpu_emulation_store_word(&fixture,0x10702u,(lib_u16)word);
        if (x86_core_soft_test_cpu_emulation_check(&fixture,0xf1u,0u,LIB_FALSE)) return 1;
        ++cases;
    }
    for (lib_u16 port=0u; port < 256u; ++port)
        for (lib_u8 write=0u; write < 2u; ++write) {
            const lib_u8 opcode=write ? 0xd3u : 0xdbu;
            x86_core_soft_test_cpu_emulation_prepare(&fixture,opcode,0xffffu,port,0x702u,0x1234u,0xc97u,0u);
            if (x86_core_soft_test_cpu_emulation_check(&fixture,opcode,port,LIB_TRUE)) return 1;
            ++cases;
        }
    if (x86_core_soft_test_cpu_emulation_program()) { lib_c_printf("V30:EMULATION:PROGRAM:FAIL\n"); return 1; }
    if (x86_core_soft_test_cpu_emulation_interrupts()) { lib_c_printf("V30:EMULATION:INTERRUPT:FAIL\n"); return 1; }
    lib_c_printf("V30:EMULATION:OK slots=%u cases=%u\n",admitted,cases);
    lib_c_printf("V30:EMULATION-NOMINAL-L2:OK\n");
    return 0;
}
