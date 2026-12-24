#ifndef X86_NXVM_OPTICAL_INTERFACE_H
#define X86_NXVM_OPTICAL_INTERFACE_H

#include "lib/types/scalar_interface.h"

#define X86_CD_SECTOR 2048u
#define X86_SCSI_TARGETS 7u
#define X86_USB_PORTS 8u

/* Executor-only. Bindings are copied, contexts and fixed-width identity
 * bytes are borrowed through disconnect. Probe reports sector count (zero
 * for empty) and a change since the previous observation, including swaps
 * at identical capacity. Read receives a validated nonempty block range. */
typedef struct x86_optical {
    lib_u32 (*probe)(void *context, lib_bool *changed);
    lib_bool (*read)(void *context, lib_u32 lba, lib_u32 count, lib_u8 *bytes);
    const char *inquiry; /* 28 bytes, vendor, product and revision */
    void *context;
} x86_optical;

typedef struct x86_atapi x86_atapi;
typedef void (*x86_optical_irq)(void *context, lib_bool asserted);

/* One or two units. The model contains 40 padded bytes. Register callbacks
 * accept either legacy IDE task file and alternate control address. */
x86_atapi *x86_atapi_create(const x86_optical *drives, lib_size count,
    const char *model, x86_optical_irq irq, void *context);
void x86_atapi_destroy(x86_atapi *cd);
void x86_atapi_reset(x86_atapi *cd);
lib_status x86_atapi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value);
lib_status x86_atapi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value);
/* Nonempty staging data is borrowed until complete or reset. */
lib_u32 x86_atapi_dma(x86_atapi *cd, lib_u8 **data);
void x86_atapi_complete(x86_atapi *cd, lib_bool success);

/* Synchronous transfers cover the full range. The board checks bus
 * mastering and guest RAM. Yield requests an executor service boundary. */
typedef struct x86_optical_bus {
    x86_optical_irq irq;
    lib_bool (*dma)(void *context, lib_u32 address, void *data, lib_size bytes,
        lib_bool to_memory);
    void (*yield)(void *context);
    void *context;
} x86_optical_bus;

typedef struct x86_scsi x86_scsi;

/* Am53C974 narrow bus. ID 7 is the initiator. */
x86_scsi *x86_scsi_create(x86_optical_bus bus, const x86_optical *drives, lib_size count);
void x86_scsi_destroy(x86_scsi *s);
void x86_scsi_reset(x86_scsi *s);
lib_bool x86_scsi_service(x86_scsi *s);
lib_status x86_scsi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value);
lib_status x86_scsi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value);

/* LSI 53C1030 SPI. Both BARs expose the same dword registers. */
typedef struct x86_mpt x86_mpt;
x86_mpt *x86_mpt_create(x86_optical_bus bus, const x86_optical *drives, lib_size count);
void x86_mpt_destroy(x86_mpt *m);
lib_bool x86_mpt_service(x86_mpt *m);
void x86_mpt_reset(x86_mpt *m);
lib_u32 x86_mpt_read(x86_mpt *m, lib_u32 offset);
void x86_mpt_write(x86_mpt *m, lib_u32 offset, lib_u32 value);

typedef struct x86_ohci x86_ohci;

/* USB identity packs VID in the low word and PID in the high word.
 * Ports are zero based. Disconnect with a null source before releasing
 * the provider. Hc register indices are dwords, service time is ns. */
x86_ohci *x86_ohci_create(x86_optical_bus bus, lib_u32 identity);
void x86_ohci_destroy(x86_ohci *hc);
void x86_ohci_reset(x86_ohci *hc);
void x86_ohci_connect(x86_ohci *hc, unsigned port, const x86_optical *source);
lib_u32 x86_ohci_read(const x86_ohci *hc, unsigned index);
void x86_ohci_write(x86_ohci *hc, unsigned index, lib_u32 value);
lib_bool x86_ohci_service(x86_ohci *hc, lib_u64 ticks, lib_bool master);

#endif
