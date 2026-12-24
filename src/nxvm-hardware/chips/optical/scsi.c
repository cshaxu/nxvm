#include "nxvm-hardware/chips/optical/optical.h"
#include "lib/types/memory_interface.h"

struct nxvm_hardware_chips_optical_scsi {
    nxvm_hardware_chips_optical_device drives[NXVM_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    lib_size units;
    nxvm_hardware_chips_optical_disc discs[NXVM_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    nxvm_hardware_chips_optical_mmc command;
    nxvm_hardware_chips_optical_bus bus;
    lib_u32 dma[8];
    lib_u32 offset, count;
    lib_u8 reg[16];
    lib_u8 fifo[16];
    lib_u8 used, target, phase, cause, step, result;
    lib_bool deferred;
};

nxvm_hardware_chips_optical_scsi *nxvm_hardware_chips_optical_scsi_create(nxvm_hardware_chips_optical_bus bus, const nxvm_hardware_chips_optical_device *drives, lib_size count)
{
    if (!count || count > NXVM_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS) return LIB_NULL;
    nxvm_hardware_chips_optical_scsi *s = lib_allocate_zero(1, sizeof(*s));
    if (!s) return LIB_NULL;
    s->bus = bus;
    s->units = count;
    lib_memory_copy(s->drives, drives, count * sizeof(*drives));
    nxvm_hardware_chips_optical_scsi_reset(s);
    return s;
}

void nxvm_hardware_chips_optical_scsi_destroy(nxvm_hardware_chips_optical_scsi *s)
{
    lib_release(s);
}

enum {
    NXVM_HARDWARE_CHIPS_OPTICAL_TRANSFER_LOW, NXVM_HARDWARE_CHIPS_OPTICAL_TRANSFER_HIGH, NXVM_HARDWARE_CHIPS_OPTICAL_FIFO, NXVM_HARDWARE_CHIPS_OPTICAL_COMMAND, NXVM_HARDWARE_CHIPS_OPTICAL_STATUS_ID, NXVM_HARDWARE_CHIPS_OPTICAL_INTERRUPT,
    NXVM_HARDWARE_CHIPS_OPTICAL_STEP, NXVM_HARDWARE_CHIPS_OPTICAL_FLAGS, NXVM_HARDWARE_CHIPS_OPTICAL_CONFIG1, NXVM_HARDWARE_CHIPS_OPTICAL_CLOCK_FACTOR, NXVM_HARDWARE_CHIPS_OPTICAL_TEST, NXVM_HARDWARE_CHIPS_OPTICAL_CONFIG2, NXVM_HARDWARE_CHIPS_OPTICAL_CONFIG3, NXVM_HARDWARE_CHIPS_OPTICAL_CONFIG4, NXVM_HARDWARE_CHIPS_OPTICAL_TRANSFER_EXT
};
enum { NXVM_HARDWARE_CHIPS_OPTICAL_DMA_COMMAND, NXVM_HARDWARE_CHIPS_OPTICAL_START_COUNT, NXVM_HARDWARE_CHIPS_OPTICAL_START_ADDRESS, NXVM_HARDWARE_CHIPS_OPTICAL_WORK_COUNT, NXVM_HARDWARE_CHIPS_OPTICAL_WORK_ADDRESS,
    NXVM_HARDWARE_CHIPS_OPTICAL_DMA_STATUS, NXVM_HARDWARE_CHIPS_OPTICAL_START_LIST, NXVM_HARDWARE_CHIPS_OPTICAL_WORK_LIST };
enum { NXVM_HARDWARE_CHIPS_OPTICAL_DATA_IN = 1, NXVM_HARDWARE_CHIPS_OPTICAL_COMMAND_PHASE = 2, NXVM_HARDWARE_CHIPS_OPTICAL_STATUS_PHASE = 3, NXVM_HARDWARE_CHIPS_OPTICAL_MSG_OUT = 6, NXVM_HARDWARE_CHIPS_OPTICAL_MSG_IN = 7 };
enum { NXVM_HARDWARE_CHIPS_OPTICAL_COMPLETE = 8, NXVM_HARDWARE_CHIPS_OPTICAL_SERVICE = 16, NXVM_HARDWARE_CHIPS_OPTICAL_DISCONNECT = 32, NXVM_HARDWARE_CHIPS_OPTICAL_ILLEGAL = 64, NXVM_HARDWARE_CHIPS_OPTICAL_BUS_RESET = 128 };

static void nxvm_hardware_chips_optical_update(nxvm_hardware_chips_optical_scsi *s)
{
    s->bus.irq(s->bus.context, s->cause ||
        ((s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_COMMAND] & 0x40) && (s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_STATUS] & 8)));
}

void nxvm_hardware_chips_optical_scsi_reset(nxvm_hardware_chips_optical_scsi *s)
{
    lib_memory_set(s->reg, 0, sizeof(s->reg));
    lib_memory_set(s->dma, 0, sizeof(s->dma));
    s->reg[NXVM_HARDWARE_CHIPS_OPTICAL_CONFIG1] = 7;
    s->deferred = LIB_FALSE;
    s->offset = s->count = 0;
    s->used = s->target = s->phase = s->cause = s->step = 0;
    nxvm_hardware_chips_optical_update(s);
}

static void nxvm_hardware_chips_optical_signal_bus(nxvm_hardware_chips_optical_scsi *s, lib_u8 phase, lib_u8 cause)
{
    s->phase = phase;
    s->cause = cause;
    nxvm_hardware_chips_optical_update(s);
}

static void nxvm_hardware_chips_optical_execute(nxvm_hardware_chips_optical_scsi *s, const lib_u8 *cdb, lib_u32 size)
{
    nxvm_hardware_chips_optical_disc *disc = &s->discs[s->target];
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
        if (nxvm_hardware_chips_optical_mmc_execute(&s->command, disc, &s->drives[s->target])) s->result = 0;
    }
    nxvm_hardware_chips_optical_signal_bus(s, s->command.length ? NXVM_HARDWARE_CHIPS_OPTICAL_DATA_IN : NXVM_HARDWARE_CHIPS_OPTICAL_STATUS_PHASE, NXVM_HARDWARE_CHIPS_OPTICAL_SERVICE | NXVM_HARDWARE_CHIPS_OPTICAL_COMPLETE);
}

static void nxvm_hardware_chips_optical_select_target(nxvm_hardware_chips_optical_scsi *s, unsigned cmd)
{
    s->step = 0;
    s->target = s->reg[NXVM_HARDWARE_CHIPS_OPTICAL_STATUS_ID] & 7u;
    if (s->target >= s->units || (cmd != 0x41 && s->used && (s->fifo[0] & 7u))) {
        s->used = 0;
        nxvm_hardware_chips_optical_signal_bus(s, 0, NXVM_HARDWARE_CHIPS_OPTICAL_DISCONNECT);
        return;
    }
    if (cmd == 0x43) {
        s->used = 0;
        s->step = 1;
        nxvm_hardware_chips_optical_signal_bus(s, NXVM_HARDWARE_CHIPS_OPTICAL_MSG_OUT, NXVM_HARDWARE_CHIPS_OPTICAL_COMPLETE | NXVM_HARDWARE_CHIPS_OPTICAL_SERVICE);
        return;
    }
    unsigned skip = cmd == 0x41 ? 0 : cmd == 0x46 ? 3 : 1;
    nxvm_hardware_chips_optical_execute(s, s->fifo + skip, s->used > skip ? s->used - skip : 0);
}

static void nxvm_hardware_chips_optical_transfer(nxvm_hardware_chips_optical_scsi *s)
{
    switch (s->phase & 7u) {
    case NXVM_HARDWARE_CHIPS_OPTICAL_COMMAND_PHASE:
        nxvm_hardware_chips_optical_execute(s, s->fifo, s->used);
        break;
    case NXVM_HARDWARE_CHIPS_OPTICAL_MSG_OUT:
        /* Reject synchronous negotiation. Asynchronous transfers only. */
        s->used = 0;
        nxvm_hardware_chips_optical_signal_bus(s, NXVM_HARDWARE_CHIPS_OPTICAL_MSG_IN, NXVM_HARDWARE_CHIPS_OPTICAL_SERVICE);
        break;
    case NXVM_HARDWARE_CHIPS_OPTICAL_MSG_IN:
        s->fifo[0] = 7;
        s->used = 1;
        nxvm_hardware_chips_optical_signal_bus(s, NXVM_HARDWARE_CHIPS_OPTICAL_MSG_IN, NXVM_HARDWARE_CHIPS_OPTICAL_COMPLETE);
        break;
    case NXVM_HARDWARE_CHIPS_OPTICAL_DATA_IN:
        if (s->offset < s->command.length && s->used < sizeof(s->fifo))
            s->fifo[s->used++] = s->command.data[s->offset++];
        nxvm_hardware_chips_optical_signal_bus(s, s->offset == s->command.length ? NXVM_HARDWARE_CHIPS_OPTICAL_STATUS_PHASE : NXVM_HARDWARE_CHIPS_OPTICAL_DATA_IN, NXVM_HARDWARE_CHIPS_OPTICAL_SERVICE);
        break;
    default: nxvm_hardware_chips_optical_signal_bus(s, s->phase, NXVM_HARDWARE_CHIPS_OPTICAL_ILLEGAL); break;
    }
}

static void nxvm_hardware_chips_optical_command(nxvm_hardware_chips_optical_scsi *s, lib_u8 op)
{
    if (op & 0x80u) {
        s->count = s->reg[0] | ((lib_u32)s->reg[1] << 8) |
            ((lib_u32)s->reg[NXVM_HARDWARE_CHIPS_OPTICAL_TRANSFER_EXT] << 16);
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
    case 2: nxvm_hardware_chips_optical_scsi_reset(s); break;
    case 3:
        s->used = 0;
        s->deferred = LIB_FALSE;
        nxvm_hardware_chips_optical_signal_bus(s, 0, (s->reg[NXVM_HARDWARE_CHIPS_OPTICAL_CONFIG1] & 0x40) ? 0 : NXVM_HARDWARE_CHIPS_OPTICAL_BUS_RESET);
        break;
    case 0x10: nxvm_hardware_chips_optical_transfer(s); break;
    case 0x11:
        s->fifo[0] = s->result;
        s->fifo[1] = 0;
        s->used = 2;
        s->step = 0;
        nxvm_hardware_chips_optical_signal_bus(s, NXVM_HARDWARE_CHIPS_OPTICAL_MSG_IN, NXVM_HARDWARE_CHIPS_OPTICAL_COMPLETE);
        break;
    case 0x12:
        s->used = 0;
        if (s->step == 1) nxvm_hardware_chips_optical_signal_bus(s, NXVM_HARDWARE_CHIPS_OPTICAL_COMMAND_PHASE, NXVM_HARDWARE_CHIPS_OPTICAL_SERVICE);
        else nxvm_hardware_chips_optical_signal_bus(s, 0, NXVM_HARDWARE_CHIPS_OPTICAL_DISCONNECT);
        break;
    case 0x1a:
    case 0x1b:
    case 0x44:
    case 0x45: break;
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x46: nxvm_hardware_chips_optical_select_target(s, op); break;
    default: nxvm_hardware_chips_optical_signal_bus(s, s->phase, NXVM_HARDWARE_CHIPS_OPTICAL_ILLEGAL); break;
    }
}

static lib_u8 nxvm_hardware_chips_optical_read_chip(nxvm_hardware_chips_optical_scsi *s, unsigned index)
{
    lib_u8 value;
    switch (index) {
    case NXVM_HARDWARE_CHIPS_OPTICAL_TRANSFER_LOW: return (lib_u8)s->count;
    case NXVM_HARDWARE_CHIPS_OPTICAL_TRANSFER_HIGH: return (lib_u8)(s->count >> 8);
    case NXVM_HARDWARE_CHIPS_OPTICAL_TRANSFER_EXT: return (lib_u8)(s->count >> 16);
    case NXVM_HARDWARE_CHIPS_OPTICAL_FIFO:
        if (!s->used) return 0;
        value = s->fifo[0];
        --s->used;
        for (unsigned i = 0; i < s->used; ++i) s->fifo[i] = s->fifo[i+1];
        return value;
    case NXVM_HARDWARE_CHIPS_OPTICAL_STATUS_ID: return s->phase | (s->cause ? 0x80 : 0);
    case NXVM_HARDWARE_CHIPS_OPTICAL_STEP: return s->step;
    case NXVM_HARDWARE_CHIPS_OPTICAL_FLAGS: return s->used;
    case NXVM_HARDWARE_CHIPS_OPTICAL_INTERRUPT:
        value = s->cause;
        s->cause = 0;
        nxvm_hardware_chips_optical_update(s);
        return value;
    default: return s->reg[index];
    }
}

lib_status nxvm_hardware_chips_optical_scsi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    nxvm_hardware_chips_optical_scsi *s = owner;
    (void)tick;
    unsigned index = (port & 127u) / 4u;
    *value = 0;
    if (index < 16) {
        if (!(port & 3u)) *value = nxvm_hardware_chips_optical_read_chip(s, index);
    } else if (index < 24) {
        *value = s->dma[index - 16];
        if (index == 16 + NXVM_HARDWARE_CHIPS_OPTICAL_DMA_STATUS && !(port & 3u)) {
            if (s->cause) *value |= 0x10u;
            s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_STATUS] = 0;
            nxvm_hardware_chips_optical_update(s);
        }
        *value >>= (port & 3u) * 8u;
    }
    return LIB_STATUS_OK;
}

lib_status nxvm_hardware_chips_optical_scsi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    nxvm_hardware_chips_optical_scsi *s = owner;
    unsigned index = (port & 127u) / 4u;
    if (index < 16) {
        if (port & 3u) return LIB_STATUS_OK;
        s->reg[index] = (lib_u8)value;
        if (index == NXVM_HARDWARE_CHIPS_OPTICAL_FIFO && s->used < sizeof(s->fifo)) s->fifo[s->used++] = (lib_u8)value;
        if (index == NXVM_HARDWARE_CHIPS_OPTICAL_COMMAND) nxvm_hardware_chips_optical_command(s, (lib_u8)value);
    } else if (index < 24) {
        unsigned shift = (port & 3u) * 8u;
        lib_u32 mask = (LIB_UINT32_MAX >> (32u - bytes * 8u)) << shift;
        lib_u32 *reg = &s->dma[index - 16];
        *reg = (*reg & ~mask) | ((value << shift) & mask);
        if (index == 16 && !shift) {
            if ((value & 3u) == 3u) {
                s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_WORK_COUNT] = s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_START_COUNT] & 0xffffffu;
                s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_WORK_ADDRESS] = s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_START_ADDRESS];
                s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_STATUS] = 0;
                s->bus.yield(s->bus.context);
            } else if ((value & 3u) == 2u) {
                s->deferred = LIB_FALSE;
                s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_STATUS] = 4;
            }
            nxvm_hardware_chips_optical_update(s);
        }
    }
    return LIB_STATUS_OK;
}

lib_bool nxvm_hardware_chips_optical_scsi_service(nxvm_hardware_chips_optical_scsi *s)
{
    if (!s->deferred || (s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_COMMAND] & 3u) != 3u) return LIB_FALSE;
    lib_u32 size = s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_WORK_COUNT];
    if (size > s->count) size = s->count;
    const lib_bool incoming = (s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_COMMAND] & 128u) != 0;
    if (incoming && size > s->command.length - s->offset) size = s->command.length - s->offset;
    lib_bool valid = incoming ? (s->phase & 7u) == NXVM_HARDWARE_CHIPS_OPTICAL_DATA_IN : size <= sizeof(s->fifo);
    if (!valid || !size || (s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_COMMAND] & 0x10u) ||
        !s->bus.dma(s->bus.context, s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_WORK_ADDRESS],
            incoming ? s->command.data + s->offset : s->fifo, size, incoming)) {
        s->deferred = LIB_FALSE;
        s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_STATUS] = 2;
        nxvm_hardware_chips_optical_signal_bus(s, 0, NXVM_HARDWARE_CHIPS_OPTICAL_ILLEGAL);
        return LIB_TRUE;
    }
    s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_WORK_ADDRESS] += size;
    s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_WORK_COUNT] -= size;
    if (!s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_WORK_COUNT]) s->dma[NXVM_HARDWARE_CHIPS_OPTICAL_DMA_STATUS] |= 8;
    s->count -= size;
    s->deferred = LIB_FALSE;
    if (incoming) {
        s->offset += size;
        lib_u8 next = s->offset == s->command.length ? NXVM_HARDWARE_CHIPS_OPTICAL_STATUS_PHASE : NXVM_HARDWARE_CHIPS_OPTICAL_DATA_IN;
        nxvm_hardware_chips_optical_signal_bus(s, next | (s->count ? 0 : 16), NXVM_HARDWARE_CHIPS_OPTICAL_SERVICE);
    } else {
        s->used = (lib_u8)size;
        nxvm_hardware_chips_optical_command(s, s->reg[NXVM_HARDWARE_CHIPS_OPTICAL_COMMAND] & 0x7f);
        if (!s->count) s->phase |= 16;
    }
    return LIB_TRUE;
}
