#include "nxvm-hardware/chips/optical/optical.h"
#include "lib/types/memory_interface.h"

struct x86_scsi {
    x86_optical drives[X86_SCSI_TARGETS];
    lib_size units;
    x86_disc discs[X86_SCSI_TARGETS];
    x86_mmc command;
    x86_optical_bus bus;
    lib_u32 dma[8];
    lib_u32 offset, count;
    lib_u8 reg[16];
    lib_u8 fifo[16];
    lib_u8 used, target, phase, cause, step, result;
    lib_bool deferred;
};

x86_scsi *x86_scsi_create(x86_optical_bus bus, const x86_optical *drives, lib_size count)
{
    if (!count || count > X86_SCSI_TARGETS) return LIB_NULL;
    x86_scsi *s = lib_allocate_zero(1, sizeof(*s));
    if (!s) return LIB_NULL;
    s->bus = bus;
    s->units = count;
    lib_memory_copy(s->drives, drives, count * sizeof(*drives));
    x86_scsi_reset(s);
    return s;
}

void x86_scsi_destroy(x86_scsi *s)
{
    lib_release(s);
}

enum {
    TRANSFER_LOW, TRANSFER_HIGH, FIFO, COMMAND, STATUS_ID, INTERRUPT,
    STEP, FLAGS, CONFIG1, CLOCK_FACTOR, TEST, CONFIG2, CONFIG3, CONFIG4, TRANSFER_EXT
};
enum { DMA_COMMAND, START_COUNT, START_ADDRESS, WORK_COUNT, WORK_ADDRESS,
    DMA_STATUS, START_LIST, WORK_LIST };
enum { DATA_IN = 1, COMMAND_PHASE = 2, STATUS_PHASE = 3, MSG_OUT = 6, MSG_IN = 7 };
enum { COMPLETE = 8, SERVICE = 16, DISCONNECT = 32, ILLEGAL = 64, BUS_RESET = 128 };

static void update(x86_scsi *s)
{
    s->bus.irq(s->bus.context, s->cause ||
        ((s->dma[DMA_COMMAND] & 0x40) && (s->dma[DMA_STATUS] & 8)));
}

void x86_scsi_reset(x86_scsi *s)
{
    lib_memory_set(s->reg, 0, sizeof(s->reg));
    lib_memory_set(s->dma, 0, sizeof(s->dma));
    s->reg[CONFIG1] = 7;
    s->deferred = LIB_FALSE;
    s->offset = s->count = 0;
    s->used = s->target = s->phase = s->cause = s->step = 0;
    update(s);
}

static void signal_bus(x86_scsi *s, lib_u8 phase, lib_u8 cause)
{
    s->phase = phase;
    s->cause = cause;
    update(s);
}

static void execute(x86_scsi *s, const lib_u8 *cdb, lib_u32 size)
{
    x86_disc *disc = &s->discs[s->target];
    s->offset = 0;
    s->used = 0;
    s->step = 4;
    s->result = 2;
    s->command.length = 0;
    if (!size || size > sizeof(s->command.cdb)) {
        disc->key = 5;
        disc->asc = 0x24;
    } else {
        lib_memory_set(s->command.cdb, 0, sizeof(s->command.cdb));
        lib_memory_copy(s->command.cdb, cdb, size);
        if (x86_mmc_execute(&s->command, disc, &s->drives[s->target])) s->result = 0;
    }
    signal_bus(s, s->command.length ? DATA_IN : STATUS_PHASE, SERVICE | COMPLETE);
}

static void select_target(x86_scsi *s, unsigned cmd)
{
    s->step = 0;
    s->target = s->reg[STATUS_ID] & 7u;
    if (s->target >= s->units || (cmd != 0x41 && s->used && (s->fifo[0] & 7u))) {
        s->used = 0;
        signal_bus(s, 0, DISCONNECT);
        return;
    }
    if (cmd == 0x43) {
        s->used = 0;
        s->step = 1;
        signal_bus(s, MSG_OUT, COMPLETE | SERVICE);
        return;
    }
    unsigned skip = cmd == 0x41 ? 0 : cmd == 0x46 ? 3 : 1;
    execute(s, s->fifo + skip, s->used > skip ? s->used - skip : 0);
}

static void transfer(x86_scsi *s)
{
    switch (s->phase & 7u) {
    case COMMAND_PHASE:
        execute(s, s->fifo, s->used);
        break;
    case MSG_OUT:
        /* Reject synchronous negotiation. Asynchronous transfers only. */
        s->used = 0;
        signal_bus(s, MSG_IN, SERVICE);
        break;
    case MSG_IN:
        s->fifo[0] = 7;
        s->used = 1;
        signal_bus(s, MSG_IN, COMPLETE);
        break;
    case DATA_IN:
        if (s->offset < s->command.length && s->used < sizeof(s->fifo))
            s->fifo[s->used++] = s->command.data[s->offset++];
        signal_bus(s, s->offset == s->command.length ? STATUS_PHASE : DATA_IN, SERVICE);
        break;
    default: signal_bus(s, s->phase, ILLEGAL); break;
    }
}

static void command(x86_scsi *s, lib_u8 op)
{
    if (op & 0x80u) {
        s->count = s->reg[0] | ((lib_u32)s->reg[1] << 8) |
            ((lib_u32)s->reg[TRANSFER_EXT] << 16);
        s->phase &= 7u;
        if (op != 0x80) {
            s->deferred = LIB_TRUE;
            s->bus.yield(s->bus.context);
            return;
        }
    }
    switch (op & 0x7fu) {
    case 0: break;
    case 1: s->used = 0; break;
    case 2: x86_scsi_reset(s); break;
    case 3:
        s->used = 0;
        s->deferred = LIB_FALSE;
        signal_bus(s, 0, (s->reg[CONFIG1] & 0x40) ? 0 : BUS_RESET);
        break;
    case 0x10: transfer(s); break;
    case 0x11:
        s->fifo[0] = s->result;
        s->fifo[1] = 0;
        s->used = 2;
        s->step = 0;
        signal_bus(s, MSG_IN, COMPLETE);
        break;
    case 0x12:
        s->used = 0;
        if (s->step == 1) signal_bus(s, COMMAND_PHASE, SERVICE);
        else signal_bus(s, 0, DISCONNECT);
        break;
    case 0x1a:
    case 0x1b:
    case 0x44:
    case 0x45: break;
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x46: select_target(s, op); break;
    default: signal_bus(s, s->phase, ILLEGAL); break;
    }
}

static lib_u8 read_chip(x86_scsi *s, unsigned index)
{
    lib_u8 value;
    switch (index) {
    case TRANSFER_LOW: return (lib_u8)s->count;
    case TRANSFER_HIGH: return (lib_u8)(s->count >> 8);
    case TRANSFER_EXT: return (lib_u8)(s->count >> 16);
    case FIFO:
        if (!s->used) return 0;
        value = s->fifo[0];
        --s->used;
        for (unsigned i = 0; i < s->used; ++i) s->fifo[i] = s->fifo[i+1];
        return value;
    case STATUS_ID: return s->phase | (s->cause ? 0x80 : 0);
    case STEP: return s->step;
    case FLAGS: return s->used;
    case INTERRUPT:
        value = s->cause;
        s->cause = 0;
        update(s);
        return value;
    default: return s->reg[index];
    }
}

lib_status x86_scsi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    x86_scsi *s = owner;
    (void)tick;
    unsigned index = (port & 127u) / 4u;
    *value = 0;
    if (index < 16) {
        if (!(port & 3u)) *value = read_chip(s, index);
    } else if (index < 24) {
        *value = s->dma[index - 16];
        if (index == 16 + DMA_STATUS && !(port & 3u)) {
            if (s->cause) *value |= 0x10u;
            s->dma[DMA_STATUS] = 0;
            update(s);
        }
        *value >>= (port & 3u) * 8u;
    }
    return LIB_STATUS_OK;
}

lib_status x86_scsi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    x86_scsi *s = owner;
    unsigned index = (port & 127u) / 4u;
    if (index < 16) {
        if (port & 3u) return LIB_STATUS_OK;
        s->reg[index] = (lib_u8)value;
        if (index == FIFO && s->used < sizeof(s->fifo)) s->fifo[s->used++] = (lib_u8)value;
        if (index == COMMAND) command(s, (lib_u8)value);
    } else if (index < 24) {
        unsigned shift = (port & 3u) * 8u;
        lib_u32 mask = (LIB_UINT32_MAX >> (32u - bytes * 8u)) << shift;
        lib_u32 *reg = &s->dma[index - 16];
        *reg = (*reg & ~mask) | ((value << shift) & mask);
        if (index == 16 && !shift) {
            if ((value & 3u) == 3u) {
                s->dma[WORK_COUNT] = s->dma[START_COUNT] & 0xffffffu;
                s->dma[WORK_ADDRESS] = s->dma[START_ADDRESS];
                s->dma[DMA_STATUS] = 0;
                s->bus.yield(s->bus.context);
            } else if ((value & 3u) == 2u) {
                s->deferred = LIB_FALSE;
                s->dma[DMA_STATUS] = 4;
            }
            update(s);
        }
    }
    return LIB_STATUS_OK;
}

lib_bool x86_scsi_service(x86_scsi *s)
{
    if (!s->deferred || (s->dma[DMA_COMMAND] & 3u) != 3u) return LIB_FALSE;
    lib_u32 size = s->dma[WORK_COUNT];
    if (size > s->count) size = s->count;
    const lib_bool incoming = (s->dma[DMA_COMMAND] & 128u) != 0;
    if (incoming && size > s->command.length - s->offset) size = s->command.length - s->offset;
    lib_bool valid = incoming ? (s->phase & 7u) == DATA_IN : size <= sizeof(s->fifo);
    if (!valid || !size || (s->dma[DMA_COMMAND] & 0x10u) ||
        !s->bus.dma(s->bus.context, s->dma[WORK_ADDRESS],
            incoming ? s->command.data + s->offset : s->fifo, size, incoming)) {
        s->deferred = LIB_FALSE;
        s->dma[DMA_STATUS] = 2;
        signal_bus(s, 0, ILLEGAL);
        return LIB_TRUE;
    }
    s->dma[WORK_ADDRESS] += size;
    s->dma[WORK_COUNT] -= size;
    if (!s->dma[WORK_COUNT]) s->dma[DMA_STATUS] |= 8;
    s->count -= size;
    s->deferred = LIB_FALSE;
    if (incoming) {
        s->offset += size;
        lib_u8 next = s->offset == s->command.length ? STATUS_PHASE : DATA_IN;
        signal_bus(s, next | (s->count ? 0 : 16), SERVICE);
    } else {
        s->used = (lib_u8)size;
        command(s, s->reg[COMMAND] & 0x7f);
        if (!s->count) s->phase |= 16;
    }
    return LIB_TRUE;
}
