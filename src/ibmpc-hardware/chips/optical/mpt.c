#include "ibmpc-hardware/chips/optical/optical.h"
#include "lib/types/memory_interface.h"

/* Fusion-MPT SPI, single bus. MPI frames and SGEs are little endian. */
enum { IBMPC_HARDWARE_CHIPS_OPTICAL_DOORBELL = 1, IBMPC_HARDWARE_CHIPS_OPTICAL_REPLY = 8, IBMPC_HARDWARE_CHIPS_OPTICAL_DEPTH = 128, IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME_WORDS = 128 };
typedef union ibmpc_hardware_chips_optical_mpt_frame {
    lib_u32 word[IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME_WORDS];
    lib_u8 byte[IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME_WORDS * 4];
} ibmpc_hardware_chips_optical_mpt_frame;

typedef struct ibmpc_hardware_chips_optical_fifo {
    lib_u32 data[IBMPC_HARDWARE_CHIPS_OPTICAL_DEPTH];
    unsigned first, count;
} ibmpc_hardware_chips_optical_fifo;

struct ibmpc_hardware_chips_optical_mpt {
    ibmpc_hardware_chips_optical_bus bus;
    const char *board_name;
    ibmpc_hardware_chips_optical_device drive[IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    ibmpc_hardware_chips_optical_disc disc[IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS];
    ibmpc_hardware_chips_optical_mmc command;
    ibmpc_hardware_chips_optical_fifo available, ready, pending;
    ibmpc_hardware_chips_optical_mpt_frame request, response;
    lib_u32 state, mask, status;
    lib_bool end;
    unsigned expected, received, half, remaining, reply_bytes;
    lib_u8 who;
    lib_u32 ioc[4], port[4], devices[16][4];
};

static void ibmpc_hardware_chips_optical_interrupt(ibmpc_hardware_chips_optical_mpt *m)
{
    m->bus.irq(m->bus.context, (m->status & ~m->mask) != 0);
}

void ibmpc_hardware_chips_optical_mpt_reset(ibmpc_hardware_chips_optical_mpt *m)
{
    lib_memory_set(m->devices, 0, sizeof(m->devices));
    lib_memory_set(m->port, 0, sizeof(m->port));
    lib_memory_set(m->ioc, 0, sizeof(m->ioc));
    m->ioc[3] = 0xff00;
    m->port[1] = 0x00800007;
    m->reply_bytes = 0;
    m->state = 0x10000000;
    m->mask = IBMPC_HARDWARE_CHIPS_OPTICAL_DOORBELL | IBMPC_HARDWARE_CHIPS_OPTICAL_REPLY;
    m->status = m->who = 0;
    m->end = LIB_FALSE;
    m->expected = m->remaining = 0;
    m->pending = m->available = m->ready = (ibmpc_hardware_chips_optical_fifo){0};
    lib_memory_set(m->disc, 0, sizeof(m->disc));
    ibmpc_hardware_chips_optical_interrupt(m);
}

ibmpc_hardware_chips_optical_mpt *ibmpc_hardware_chips_optical_mpt_create(ibmpc_hardware_chips_optical_bus bus,
    const ibmpc_hardware_chips_optical_device *drives, lib_size count, const char board_name[16])
{
    if (count > IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS) return LIB_NULL;
    ibmpc_hardware_chips_optical_mpt *m = lib_allocate_zero(1, sizeof(*m));
    if (!m) return LIB_NULL;
    m->bus = bus;
    m->board_name = board_name;
    lib_memory_copy(m->drive, drives, count * sizeof(*drives));
    ibmpc_hardware_chips_optical_mpt_reset(m);
    return m;
}

void ibmpc_hardware_chips_optical_mpt_destroy(ibmpc_hardware_chips_optical_mpt *m)
{
    lib_release(m);
}

static lib_u32 ibmpc_hardware_chips_optical_take(ibmpc_hardware_chips_optical_fifo *q)
{
    lib_u32 value = q->data[q->first];
    q->first = (q->first + 1) % IBMPC_HARDWARE_CHIPS_OPTICAL_DEPTH;
    --q->count;
    return value;
}

static void ibmpc_hardware_chips_optical_post(ibmpc_hardware_chips_optical_mpt *m, ibmpc_hardware_chips_optical_fifo *q, lib_u32 value)
{
    if (q->count == IBMPC_HARDWARE_CHIPS_OPTICAL_DEPTH) {
        m->state = 0x40008100;
        return;
    }
    q->data[(q->first + q->count++) % IBMPC_HARDWARE_CHIPS_OPTICAL_DEPTH] = value;
}

static lib_bool ibmpc_hardware_chips_optical_transfer(ibmpc_hardware_chips_optical_mpt *m, lib_u32 address, void *data, lib_u32 bytes, lib_bool write)
{
    return m->bus.dma(m->bus.context, address, data, bytes, write);
}

/* Fit an unaligned 128 KiB transfer even with 64-bit SGEs. No chain
 * capability is advertised. Reject DMA above the board address width. */
static lib_bool ibmpc_hardware_chips_optical_scatter(ibmpc_hardware_chips_optical_mpt *m, const ibmpc_hardware_chips_optical_mpt_frame *q, lib_u32 bytes)
{
    lib_u32 done = 0;
    for (unsigned i = 12; i + 1 < IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME_WORDS && done < bytes; ) {
        lib_u32 flags = q->word[i++];
        lib_u32 length = flags & 0xffffffu;
        lib_u32 address = q->word[i++];
        if ((flags & 0x34000000u) != 0x10000000u) return LIB_FALSE;
        if ((flags & 0x02000000u) && (i == IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME_WORDS || q->word[i++])) return LIB_FALSE;
        if (length > bytes - done) length = bytes - done;
        if (length && !ibmpc_hardware_chips_optical_transfer(m, address, m->command.data + done, length, LIB_TRUE))
            return LIB_FALSE;
        done += length;
        if (flags & 0x81000000u) break;
    }
    return done == bytes;
}

static void ibmpc_hardware_chips_optical_mpt_scsi(ibmpc_hardware_chips_optical_mpt *m, const ibmpc_hardware_chips_optical_mpt_frame *q, ibmpc_hardware_chips_optical_mpt_frame *r)
{
    unsigned id = q->byte[0];
    r->byte[2] = 9;
    r->word[1] = q->word[1];
    if (q->byte[1] || id >= IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS || !m->drive[id].probe ||
        q->word[3] || q->word[4]) {
        r->word[3] = 0x00430800; /* device absent, no status */
        return;
    }
    ibmpc_hardware_chips_optical_mmc *cd = &m->command;
    lib_memory_copy(cd->cdb, q->byte + 24, sizeof(cd->cdb));
    if (!ibmpc_hardware_chips_optical_mmc_execute(cd, &m->disc[id], &m->drive[id])) {
        lib_u8 sense[18] = {0x70, 0, m->disc[id].key, 0, 0, 0, 0, 10};
        sense[12] = m->disc[id].asc;
        lib_u32 n = q->byte[5] < 18 ? q->byte[5] : 18;
        r->word[3] = 2;
        if (n && ibmpc_hardware_chips_optical_transfer(m, q->word[11], sense, n, LIB_TRUE)) {
            r->byte[13] = 1;
            r->word[6] = n;
            m->disc[id].key = m->disc[id].asc = 0;
        }
        return;
    }
    lib_u32 bytes = q->word[10];
    if (cd->length < bytes) {
        bytes = cd->length;
        r->word[3] = 0x00450000; /* underrun */
    }
    if (!ibmpc_hardware_chips_optical_scatter(m, q, bytes)) r->word[3] = 0x00460000;
    else r->word[5] = bytes;
}

static void ibmpc_hardware_chips_optical_facts(const ibmpc_hardware_chips_optical_mpt *m, ibmpc_hardware_chips_optical_mpt_frame *r)
{
    r->word[0] = 0x03100102;
    r->word[1] = 0x0d00;
    r->byte[21] = m->who;
    r->byte[22] = 8;
    r->word[6] = (IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME_WORDS << 16) | IBMPC_HARDWARE_CHIPS_OPTICAL_DEPTH;
    r->word[7] = 0x01200000;
    r->word[9] = 0x10020;
    r->word[11] = 0x01080000u | m->reply_bytes;
    r->word[14] = 0x01030000;
}

static void ibmpc_hardware_chips_optical_configuration(ibmpc_hardware_chips_optical_mpt *m, const ibmpc_hardware_chips_optical_mpt_frame *q, ibmpc_hardware_chips_optical_mpt_frame *r)
{
    lib_u32 data[19] = {0};
    lib_u32 *page = data;
    /* Page lengths in dwords and MPI revision, indexed by type and number.
     * No RAID volumes, physical disks or enclosure processors. */
    static const struct { lib_u8 words, version; } pages[10][5] = {
        [0] = {{3, 0}, {2, 2}, {8, 2}},
        [1] = {{7, 1}, {4, 3}, {3, 4}, {2, 0}, {2, 0}},
        [3] = {{3, 2}, {4, 3}, {19, 2}},
        [4] = {{3, 4}, {4, 5}},
        [9] = {{19, 0}}
    };
    unsigned type = q->byte[23] & 15u;
    unsigned number = q->byte[22];
    r->byte[2] = 6;
    r->word[5] = q->word[5];
    if (type >= 10 || number >= 5 || !pages[type][number].words ||
        (type == 4 && q->word[6] >= 16)) {
        r->word[3] = 0x00220000;
        return;
    }
    lib_u32 count = pages[type][number].words;
    switch (type * 256 + number) {
    case 0: page[1] = 0x00301000; break;
    case 0x100:
        page[3] = 0x00301000;
        page[4] = 1;
        page[5] = 0x010000;
        break;
    case 0x101: page = m->ioc; break;
    case 0x300: page[1] = 0xff00; page[2] = 3; break;
    case 0x301: page = m->port; break;
    case 0x302:
        page[2] = 0xb7;
        for (unsigned i = 3; i < count; ++i) page[i] = 0x00170000;
        break;
    case 0x900:
        lib_memory_copy(page + 1, "LSI53C1030", 10);
        lib_memory_copy(page + 5, "01", 2);
        lib_memory_copy(page + 7, m->board_name, 16);
        break;
    case 0x401: page = m->devices[q->byte[24]]; break;
    }
    page[0] = (type << 24) | (number << 16) | (count << 8) | pages[type][number].version;
    if (page != data) page[0] |= 0x10000000u;
    r->word[5] = page[0];
    if (!q->byte[0]) return;
    lib_bool writing = q->byte[0] == 2 && page != data;
    if (!writing && q->byte[0] != 1 && q->byte[0] != 6) {
        r->word[3] = 0x00210000;
        return;
    }
    if ((q->word[7] & 0xffffffu) < count * 4 || !ibmpc_hardware_chips_optical_transfer(m, q->word[8], page, count * 4, !writing))
        r->word[3] = 0x00230000;
}

static void ibmpc_hardware_chips_optical_dispatch(ibmpc_hardware_chips_optical_mpt *m, const ibmpc_hardware_chips_optical_mpt_frame *q, ibmpc_hardware_chips_optical_mpt_frame *r)
{
    *r = (ibmpc_hardware_chips_optical_mpt_frame){0};
    r->word[0] = (q->word[0] & 0xff00ffffu) | (5u << 16);
    r->word[2] = q->word[2];
    switch (q->byte[3]) {
    case 0: ibmpc_hardware_chips_optical_mpt_scsi(m, q, r); break;
    case 2: /* IOC Init */
        m->who = q->byte[0] & 7u;
        m->reply_bytes = q->word[3] & 0xffffu;
        m->state = 0x20000000;
        r->word[1] = q->word[1];
        break;
    case 3: ibmpc_hardware_chips_optical_facts(m, r); break;
    case 4: ibmpc_hardware_chips_optical_configuration(m, q, r); break;
    case 5: /* SPI port facts */
        r->byte[2] = 10;
        r->word[1] = q->word[1];
        r->word[5] = 0x00080100;
        r->word[6] = 0x00080007;
        break;
    case 6: r->word[1] = q->word[1]; break;
    case 7: /* Event notification state */
        r->byte[2] = 8;
        r->word[0] &= 0xffff0000u;
        r->word[5] = 0x0a;
        r->word[7] = q->byte[0];
        r->byte[0] = 1;
        break;
    default: r->word[3] = 0x00010000; break;
    }
}

static void ibmpc_hardware_chips_optical_enqueue(ibmpc_hardware_chips_optical_mpt *m, lib_u32 address)
{
    ibmpc_hardware_chips_optical_mpt_frame q, r;
    if (!ibmpc_hardware_chips_optical_transfer(m, address & ~3u, &q, sizeof(q), LIB_FALSE)) {
        m->state = 0x40008112;
        return;
    }
    ibmpc_hardware_chips_optical_dispatch(m, &q, &r);
    lib_u32 reply = q.word[2];
    if (q.byte[3] || r.word[3]) {
        if (!m->available.count) {
            m->state = 0x40008108;
            return;
        }
        lib_u32 slot = ibmpc_hardware_chips_optical_take(&m->available);
        lib_u32 bytes = r.byte[2] * 4u;
        if (bytes > m->reply_bytes) bytes = m->reply_bytes;
        if (bytes && !ibmpc_hardware_chips_optical_transfer(m, slot, &r, bytes, LIB_TRUE)) {
            m->state = 0x40008113;
            return;
        }
        reply = 0x80000000u | (slot >> 1);
    }
    ibmpc_hardware_chips_optical_post(m, &m->ready, reply);
    m->status |= IBMPC_HARDWARE_CHIPS_OPTICAL_REPLY;
}

static void ibmpc_hardware_chips_optical_doorbell(ibmpc_hardware_chips_optical_mpt *m, lib_u32 value)
{
    if (m->expected) {
        m->request.word[m->received++] = value;
        if (m->received < m->expected) return;
        m->expected = 0;
        ibmpc_hardware_chips_optical_dispatch(m, &m->request, &m->response);
        m->half = 0;
        m->remaining = 2u * m->response.byte[2];
    } else if ((value >> 24) == 0x40) {
        ibmpc_hardware_chips_optical_mpt_reset(m);
    } else if ((value >> 24) == 0x42) {
        m->request = (ibmpc_hardware_chips_optical_mpt_frame){0};
        m->received = 0;
        m->expected = (value >> 16) & 255u;
        if (m->expected > IBMPC_HARDWARE_CHIPS_OPTICAL_FRAME_WORDS) m->expected = 0;
    }
    m->status |= IBMPC_HARDWARE_CHIPS_OPTICAL_DOORBELL;
}

lib_u32 ibmpc_hardware_chips_optical_mpt_read(ibmpc_hardware_chips_optical_mpt *m, lib_u32 offset)
{
    switch (offset) {
    case 0: {
        lib_u32 value = m->state | ((lib_u32)m->who << 24);
        if (m->expected || m->remaining) value |= 0x08000000u;
        if (m->remaining) {
            unsigned h = m->half++;
            value |= (m->response.word[h / 2] >> (16 * (h & 1u))) & 0xffffu;
            m->end = --m->remaining == 0;
        }
        return value;
    }
    case 0x30: return m->status;
    case 0x34: return m->mask;
    case 0x44:
        if (m->ready.count) return ibmpc_hardware_chips_optical_take(&m->ready);
        m->status &= ~(lib_u32)IBMPC_HARDWARE_CHIPS_OPTICAL_REPLY;
        ibmpc_hardware_chips_optical_interrupt(m);
        return LIB_UINT32_MAX;
    default: return 0;
    }
}

void ibmpc_hardware_chips_optical_mpt_write(ibmpc_hardware_chips_optical_mpt *m, lib_u32 offset, lib_u32 value)
{
    switch (offset) {
    case 0: ibmpc_hardware_chips_optical_doorbell(m, value); break;
    case 8: if (value & 4u) ibmpc_hardware_chips_optical_mpt_reset(m); break;
    case 0x30:
        if (m->end) m->end = LIB_FALSE;
        else if (!m->remaining) m->status &= ~(lib_u32)IBMPC_HARDWARE_CHIPS_OPTICAL_DOORBELL;
        break;
    case 0x34: m->mask = value; break;
    case 0x40:
        ibmpc_hardware_chips_optical_post(m, &m->pending, value);
        m->bus.yield(m->bus.context);
        break;
    case 0x44: ibmpc_hardware_chips_optical_post(m, &m->available, value); break;
    default: return;
    }
    ibmpc_hardware_chips_optical_interrupt(m);
}

lib_bool ibmpc_hardware_chips_optical_mpt_service(ibmpc_hardware_chips_optical_mpt *m)
{
    if (!m->pending.count) return LIB_FALSE;
    ibmpc_hardware_chips_optical_enqueue(m, ibmpc_hardware_chips_optical_take(&m->pending));
    ibmpc_hardware_chips_optical_interrupt(m);
    return LIB_TRUE;
}
