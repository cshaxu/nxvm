#ifndef NXVM_HARDWARE_CHIPS_OPTICAL_OPTICAL_INTERFACE_H
#define NXVM_HARDWARE_CHIPS_OPTICAL_OPTICAL_INTERFACE_H

#include "lib/types/scalar_interface.h"

#define NXVM_HARDWARE_CHIPS_OPTICAL_CD_SECTOR 2048u
#define NXVM_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS 7u
#define NXVM_HARDWARE_CHIPS_OPTICAL_USB_PORTS 8u
#define NXVM_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS 15u

/* Executor-only. Bindings are copied, contexts and fixed-width identity
 * bytes are borrowed through disconnect. Probe reports sector count (zero
 * for empty) and a change since the previous observation, including swaps
 * at identical capacity. Read receives a validated nonempty block range. */
typedef struct nxvm_hardware_chips_optical_device {
    lib_u32 (*probe)(void *context, lib_bool *changed);
    lib_bool (*read)(void *context, lib_u32 lba, lib_u32 count, lib_u8 *bytes);
    const char *inquiry; /* 28 bytes, vendor, product and revision */
    void *context;
} nxvm_hardware_chips_optical_device;

typedef struct nxvm_hardware_chips_optical_atapi nxvm_hardware_chips_optical_atapi;
typedef void (*nxvm_hardware_chips_optical_irq)(void *context, lib_bool asserted);

/* One or two units. The model contains 40 padded bytes. Register callbacks
 * accept either legacy IDE task file and alternate control address. */
nxvm_hardware_chips_optical_atapi *nxvm_hardware_chips_optical_atapi_create(const nxvm_hardware_chips_optical_device *drives, lib_size count,
    const char *model, nxvm_hardware_chips_optical_irq irq, void *context);
void nxvm_hardware_chips_optical_atapi_destroy(nxvm_hardware_chips_optical_atapi *cd);
void nxvm_hardware_chips_optical_atapi_reset(nxvm_hardware_chips_optical_atapi *cd);
lib_status nxvm_hardware_chips_optical_atapi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value);
lib_status nxvm_hardware_chips_optical_atapi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value);
/* Nonempty staging data is borrowed until complete or reset. */
lib_u32 nxvm_hardware_chips_optical_atapi_dma(nxvm_hardware_chips_optical_atapi *cd, lib_u8 **data);
void nxvm_hardware_chips_optical_atapi_complete(nxvm_hardware_chips_optical_atapi *cd, lib_bool success);

/* Synchronous transfers cover the full range. The board checks bus
 * mastering and guest RAM. Yield requests an executor service boundary. */
typedef struct nxvm_hardware_chips_optical_bus {
    nxvm_hardware_chips_optical_irq irq;
    lib_bool (*dma)(void *context, lib_u32 address, void *data, lib_size bytes,
        lib_bool to_memory);
    void (*yield)(void *context);
    void *context;
} nxvm_hardware_chips_optical_bus;

typedef struct nxvm_hardware_chips_optical_scsi nxvm_hardware_chips_optical_scsi;

/* Am53C974 narrow bus. ID 7 is the initiator. */
nxvm_hardware_chips_optical_scsi *nxvm_hardware_chips_optical_scsi_create(nxvm_hardware_chips_optical_bus bus, const nxvm_hardware_chips_optical_device *drives, lib_size count);
void nxvm_hardware_chips_optical_scsi_destroy(nxvm_hardware_chips_optical_scsi *s);
void nxvm_hardware_chips_optical_scsi_reset(nxvm_hardware_chips_optical_scsi *s);
lib_bool nxvm_hardware_chips_optical_scsi_service(nxvm_hardware_chips_optical_scsi *s);
lib_status nxvm_hardware_chips_optical_scsi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value);
lib_status nxvm_hardware_chips_optical_scsi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value);

/* LSI 53C1030 SPI. Both BARs expose the same dword registers. */
typedef struct nxvm_hardware_chips_optical_mpt nxvm_hardware_chips_optical_mpt;
nxvm_hardware_chips_optical_mpt *nxvm_hardware_chips_optical_mpt_create(nxvm_hardware_chips_optical_bus bus, const nxvm_hardware_chips_optical_device *drives, lib_size count);
void nxvm_hardware_chips_optical_mpt_destroy(nxvm_hardware_chips_optical_mpt *m);
lib_bool nxvm_hardware_chips_optical_mpt_service(nxvm_hardware_chips_optical_mpt *m);
void nxvm_hardware_chips_optical_mpt_reset(nxvm_hardware_chips_optical_mpt *m);
lib_u32 nxvm_hardware_chips_optical_mpt_read(nxvm_hardware_chips_optical_mpt *m, lib_u32 offset);
void nxvm_hardware_chips_optical_mpt_write(nxvm_hardware_chips_optical_mpt *m, lib_u32 offset, lib_u32 value);

typedef struct nxvm_hardware_chips_optical_ohci nxvm_hardware_chips_optical_ohci;

#define NXVM_HARDWARE_CHIPS_OPTICAL_USB_NAK (-2)

/* Executor-only. Attach copies the binding and borrows its context and
 * address until disconnect. Reset restores address zero. The device
 * commits SET_ADDRESS after its status packet. Directions 0/1/2 mean
 * SETUP/OUT/IN. Return the accepted byte count, -1 for STALL or NAK
 * without consuming the packet. An empty successful IN is a real ZLP. */
typedef struct nxvm_hardware_chips_optical_usb_function {
    void *context;
    void (*reset)(void *context);
    int (*packet)(void *context, unsigned endpoint, unsigned direction, lib_u8 *data, lib_u32 bytes);
    lib_u8 *address;
} nxvm_hardware_chips_optical_usb_function;

/* USB identity packs VID in the low word and PID in the high word.
 * Ports are zero based. Disconnect with a null source before releasing
 * the provider. Hc register indices are dwords, service time is ns. */
nxvm_hardware_chips_optical_ohci *nxvm_hardware_chips_optical_ohci_create(nxvm_hardware_chips_optical_bus bus, lib_u32 identity);
void nxvm_hardware_chips_optical_ohci_destroy(nxvm_hardware_chips_optical_ohci *hc);
void nxvm_hardware_chips_optical_ohci_reset(nxvm_hardware_chips_optical_ohci *hc);
void nxvm_hardware_chips_optical_ohci_connect(nxvm_hardware_chips_optical_ohci *hc, unsigned port, const nxvm_hardware_chips_optical_device *source);
void nxvm_hardware_chips_optical_ohci_attach(nxvm_hardware_chips_optical_ohci *hc, unsigned port, const nxvm_hardware_chips_optical_usb_function *function);
lib_u32 nxvm_hardware_chips_optical_ohci_read(const nxvm_hardware_chips_optical_ohci *hc, unsigned index);
void nxvm_hardware_chips_optical_ohci_write(nxvm_hardware_chips_optical_ohci *hc, unsigned index, lib_u32 value);
lib_bool nxvm_hardware_chips_optical_ohci_service(nxvm_hardware_chips_optical_ohci *hc, lib_u64 ticks, lib_bool master);

#endif
