#include "nxvm-hardware/chips/optical/optical.h"
#include "lib/types/memory_interface.h"

typedef struct nxvm_hardware_chips_optical_cd_unit {
    lib_u8 error, reason, sector, status;
    lib_u16 count;
    nxvm_hardware_chips_optical_disc disc;
} nxvm_hardware_chips_optical_cd_unit;

struct nxvm_hardware_chips_optical_atapi {
    nxvm_hardware_chips_optical_device drives[2];
    lib_size units;
    nxvm_hardware_chips_optical_irq irq;
    void *context;
    const char *model;
    nxvm_hardware_chips_optical_cd_unit unit[2];
    lib_u8 control, select, features;
    lib_bool pending, packet, dma;
    lib_u32 cursor, end, limit;
    nxvm_hardware_chips_optical_mmc command;
};

nxvm_hardware_chips_optical_atapi *nxvm_hardware_chips_optical_atapi_create(const nxvm_hardware_chips_optical_device *drives, lib_size count,
    const char *model, nxvm_hardware_chips_optical_irq irq, void *context)
{
    if (!count || count > 2) return LIB_NULL;
    nxvm_hardware_chips_optical_atapi *cd = lib_allocate_zero(1, sizeof(*cd));
    if (!cd) return LIB_NULL;
    cd->units = count;
    lib_memory_copy(cd->drives, drives, count * sizeof(*drives));
    cd->irq = irq;
    cd->context = context;
    cd->model = model;
    return cd;
}

void nxvm_hardware_chips_optical_atapi_destroy(nxvm_hardware_chips_optical_atapi *cd)
{
    lib_release(cd);
}

lib_u32 nxvm_hardware_chips_optical_atapi_dma(nxvm_hardware_chips_optical_atapi *cd, lib_u8 **data)
{
    if (!cd->dma) return 0;
    if (data) *data = cd->command.data;
    return cd->command.length;
}

enum { NXVM_HARDWARE_CHIPS_OPTICAL_READY = 0x40, NXVM_HARDWARE_CHIPS_OPTICAL_DRQ = 8, NXVM_HARDWARE_CHIPS_OPTICAL_ERR = 1, NXVM_HARDWARE_CHIPS_OPTICAL_NIEN = 2, NXVM_HARDWARE_CHIPS_OPTICAL_SRST = 4 };

static void nxvm_hardware_chips_optical_atapi_set_irq(nxvm_hardware_chips_optical_atapi *cd, lib_bool pending)
{
    cd->pending = pending;
    cd->irq(cd->context, pending && !(cd->control & NXVM_HARDWARE_CHIPS_OPTICAL_NIEN));
}

static void nxvm_hardware_chips_optical_signature(nxvm_hardware_chips_optical_cd_unit *unit)
{
    unit->error = 1;
    unit->reason = unit->sector = 1;
    unit->count = 0xeb14;
    unit->status = 0;
}

void nxvm_hardware_chips_optical_atapi_reset(nxvm_hardware_chips_optical_atapi *cd)
{
    cd->select = cd->control = cd->features = 0;
    cd->packet = cd->dma = LIB_FALSE;
    for (lib_size i = 0; i < cd->units; ++i) nxvm_hardware_chips_optical_signature(&cd->unit[i]);
    nxvm_hardware_chips_optical_atapi_set_irq(cd, LIB_FALSE);
}

void nxvm_hardware_chips_optical_atapi_complete(nxvm_hardware_chips_optical_atapi *cd, lib_bool success)
{
    nxvm_hardware_chips_optical_cd_unit *unit = &cd->unit[cd->select];
    if (!success && cd->dma) {
        unit->disc.key = 0x0b; /* aborted transport */
        unit->disc.asc = 0;
    }
    cd->dma = LIB_FALSE;
    unit->reason = 3;
    unit->error = success ? 0 : (lib_u8)((unit->disc.key << 4) | 4u);
    unit->status = success ? NXVM_HARDWARE_CHIPS_OPTICAL_READY : NXVM_HARDWARE_CHIPS_OPTICAL_READY | NXVM_HARDWARE_CHIPS_OPTICAL_ERR;
    nxvm_hardware_chips_optical_atapi_set_irq(cd, LIB_TRUE);
}

static void nxvm_hardware_chips_optical_next_phase(nxvm_hardware_chips_optical_atapi *cd)
{
    nxvm_hardware_chips_optical_cd_unit *unit = &cd->unit[cd->select];
    if (cd->cursor >= cd->command.length) {
        nxvm_hardware_chips_optical_atapi_complete(cd, LIB_TRUE);
        return;
    }
    lib_u32 bytes = cd->command.length - cd->cursor;
    if (bytes > cd->limit) bytes = cd->limit;
    unit->count = (lib_u16)bytes;
    unit->reason = 2;
    unit->status = NXVM_HARDWARE_CHIPS_OPTICAL_READY | NXVM_HARDWARE_CHIPS_OPTICAL_DRQ;
    cd->end = cd->cursor + bytes;
    nxvm_hardware_chips_optical_atapi_set_irq(cd, LIB_TRUE);
}

static lib_u16 nxvm_hardware_chips_optical_read_word(nxvm_hardware_chips_optical_atapi *cd, nxvm_hardware_chips_optical_cd_unit *unit)
{
    if (!(unit->status & NXVM_HARDWARE_CHIPS_OPTICAL_DRQ) || cd->packet) return 0xffff;
    lib_u16 word = cd->command.data[cd->cursor++];
    if (cd->cursor < cd->end) word |= (lib_u16)cd->command.data[cd->cursor++] << 8;
    if (cd->cursor == cd->end) {
        if (unit->reason == 2) nxvm_hardware_chips_optical_next_phase(cd);
        else unit->status = NXVM_HARDWARE_CHIPS_OPTICAL_READY;
    }
    return word;
}

lib_status nxvm_hardware_chips_optical_atapi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value)
{
    (void)tick;
    nxvm_hardware_chips_optical_atapi *cd = owner;
    port &= 0x207u;
    nxvm_hardware_chips_optical_cd_unit *unit = &cd->unit[cd->select];
    if (cd->select >= cd->units) {
        *value = 0;
        return LIB_STATUS_OK;
    }
    switch (port) {
    case 0: *value = nxvm_hardware_chips_optical_read_word(cd, unit); break;
    case 1: *value = unit->error; break;
    case 2: *value = unit->reason; break;
    case 3: *value = unit->sector; break;
    case 4: *value = unit->count & 255u; break;
    case 5: *value = unit->count >> 8; break;
    case 6: *value = 0xa0u | (cd->select << 4); break;
    default:
        if (port == 7) nxvm_hardware_chips_optical_atapi_set_irq(cd, LIB_FALSE);
        *value = cd->control & NXVM_HARDWARE_CHIPS_OPTICAL_SRST ? 0x80u : unit->status;
        break;
    }
    return LIB_STATUS_OK;
}

static void nxvm_hardware_chips_optical_identify(nxvm_hardware_chips_optical_atapi *cd, nxvm_hardware_chips_optical_cd_unit *unit)
{
    lib_u16 words[256] = {
        [0] = 0x8580, [49] = 0x0300, [53] = 2, [63] = 7,
        [64] = 3, [80] = 0x003e
    };
    const char *model = cd->model;
    for (lib_u32 i = 0; i < 20u; ++i)
        words[27 + i] = (lib_u16)((model[i * 2] << 8) | model[i * 2 + 1]);
    lib_memory_copy(cd->command.data, words, sizeof(words));
    cd->end = sizeof(words);
    unit->status = NXVM_HARDWARE_CHIPS_OPTICAL_READY | NXVM_HARDWARE_CHIPS_OPTICAL_DRQ;
    unit->reason = 0;
    nxvm_hardware_chips_optical_atapi_set_irq(cd, LIB_TRUE);
}

static void nxvm_hardware_chips_optical_command(nxvm_hardware_chips_optical_atapi *cd, nxvm_hardware_chips_optical_cd_unit *unit, lib_u8 opcode)
{
    cd->cursor = 0;
    unit->error = 0;
    switch (opcode) {
    case 0x08:
        nxvm_hardware_chips_optical_signature(unit);
        break;
    case 0xa1:
        nxvm_hardware_chips_optical_identify(cd, unit);
        break;
    case 0xa0:
        cd->limit = unit->count & 0xfffeu;
        if (!cd->limit) cd->limit = 0xfffeu;
        cd->packet = LIB_TRUE;
        unit->reason = 1;
        unit->status = NXVM_HARDWARE_CHIPS_OPTICAL_READY | NXVM_HARDWARE_CHIPS_OPTICAL_DRQ;
        break;
    case 0xef:
        nxvm_hardware_chips_optical_atapi_complete(cd, cd->features == 3u);
        break;
    default:
        nxvm_hardware_chips_optical_signature(unit);
        nxvm_hardware_chips_optical_atapi_complete(cd, LIB_FALSE);
        break;
    }
}

static void nxvm_hardware_chips_optical_packet(nxvm_hardware_chips_optical_atapi *cd, lib_u8 bytes, lib_u32 value)
{
    if (!cd->packet || bytes > sizeof(cd->command.cdb) - cd->cursor) return;
    for (lib_u8 i = 0; i < bytes; ++i, value >>= 8)
        cd->command.cdb[cd->cursor++] = (lib_u8)value;
    if (cd->cursor < sizeof(cd->command.cdb)) return;
    cd->packet = LIB_FALSE;
    cd->cursor = 0;
    if (!nxvm_hardware_chips_optical_mmc_execute(&cd->command, &cd->unit[cd->select].disc, &cd->drives[cd->select])) nxvm_hardware_chips_optical_atapi_complete(cd, LIB_FALSE);
    else if (cd->command.length && (cd->features & 1u)) {
        cd->unit[cd->select].status = 0x80;
        cd->dma = LIB_TRUE;
    } else nxvm_hardware_chips_optical_next_phase(cd);
}

lib_status nxvm_hardware_chips_optical_atapi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value)
{
    nxvm_hardware_chips_optical_atapi *cd = owner;
    port &= 0x207u;
    nxvm_hardware_chips_optical_cd_unit *unit = &cd->unit[cd->select];
    const lib_u8 v = (lib_u8)value;
    if (port == 0x206) {
        if (v & NXVM_HARDWARE_CHIPS_OPTICAL_SRST) nxvm_hardware_chips_optical_atapi_reset(cd);
        cd->control = v;
        nxvm_hardware_chips_optical_atapi_set_irq(cd, cd->pending);
    } else if (port == 0) {
        nxvm_hardware_chips_optical_packet(cd, bytes, value);
    } else if (!(unit->status & (0x80 | NXVM_HARDWARE_CHIPS_OPTICAL_DRQ)) && !(cd->control & NXVM_HARDWARE_CHIPS_OPTICAL_SRST)) {
        if (port == 6) cd->select = (v >> 4) & 1u;
        else if (cd->select < cd->units) {
            switch (port) {
            case 1: cd->features = v; break;
            case 2: unit->reason = v; break;
            case 3: unit->sector = v; break;
            case 4: unit->count = (unit->count & 0xff00u) | v; break;
            case 5: unit->count = (unit->count & 255u) | (v << 8); break;
            case 7:
                nxvm_hardware_chips_optical_atapi_set_irq(cd, LIB_FALSE);
                nxvm_hardware_chips_optical_command(cd, unit, v);
                break;
            }
        }
    }
    return LIB_STATUS_OK;
}
