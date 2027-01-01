#ifndef IBMPC_HARDWARE_CHIPS_OPTICAL_OPTICAL_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_OPTICAL_OPTICAL_INTERFACE_H

#include "lib/types/scalar_interface.h"

#define IBMPC_HARDWARE_CHIPS_OPTICAL_CD_SECTOR 2048u
#define IBMPC_HARDWARE_CHIPS_OPTICAL_SCSI_TARGETS 7u
#define IBMPC_HARDWARE_CHIPS_OPTICAL_USB_PORTS 8u
#define IBMPC_HARDWARE_CHIPS_OPTICAL_OHCI_PORTS 15u

/* Executor-only. Bindings are copied, contexts and fixed-width identity
 * bytes are borrowed through disconnect. Probe reports sector count (zero
 * for empty) and a change since the previous observation, including swaps
 * at identical capacity. Read receives a validated nonempty block range. */
typedef struct ibmpc_hardware_chips_optical_device {
    lib_u32 (*probe)(void *context, lib_bool *changed);
    lib_bool (*read)(void *context, lib_u32 lba, lib_u32 count, lib_u8 *bytes);
    const char *inquiry; /* 28 bytes, vendor, product and revision */
    void *context;
} ibmpc_hardware_chips_optical_device;

typedef struct ibmpc_hardware_chips_optical_atapi ibmpc_hardware_chips_optical_atapi;
typedef void (*ibmpc_hardware_chips_optical_irq)(void *context, lib_bool asserted);

/* One or two units. The model contains 40 padded bytes. Register callbacks
 * accept either legacy IDE task file and alternate control address. */
ibmpc_hardware_chips_optical_atapi *ibmpc_hardware_chips_optical_atapi_create(const ibmpc_hardware_chips_optical_device *drives, lib_size count,
    const char *model, ibmpc_hardware_chips_optical_irq irq, void *context);
void ibmpc_hardware_chips_optical_atapi_destroy(ibmpc_hardware_chips_optical_atapi *cd);
void ibmpc_hardware_chips_optical_atapi_reset(ibmpc_hardware_chips_optical_atapi *cd);
lib_status ibmpc_hardware_chips_optical_atapi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value);
lib_status ibmpc_hardware_chips_optical_atapi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value);
/* Nonempty staging data is borrowed until complete or reset. */
lib_u32 ibmpc_hardware_chips_optical_atapi_dma(ibmpc_hardware_chips_optical_atapi *cd, lib_u8 **data);
void ibmpc_hardware_chips_optical_atapi_complete(ibmpc_hardware_chips_optical_atapi *cd, lib_bool success);

/* Synchronous transfers cover the full range. The board checks bus
 * mastering and guest RAM. Yield requests an executor service boundary. */
typedef struct ibmpc_hardware_chips_optical_bus {
    ibmpc_hardware_chips_optical_irq irq;
    lib_bool (*dma)(void *context, lib_u32 address, void *data, lib_size bytes,
        lib_bool to_memory);
    void (*yield)(void *context);
    void *context;
} ibmpc_hardware_chips_optical_bus;

typedef struct ibmpc_hardware_chips_optical_scsi ibmpc_hardware_chips_optical_scsi;

/* Am53C974 narrow bus. ID 7 is the initiator. */
ibmpc_hardware_chips_optical_scsi *ibmpc_hardware_chips_optical_scsi_create(ibmpc_hardware_chips_optical_bus bus, const ibmpc_hardware_chips_optical_device *drives, lib_size count);
void ibmpc_hardware_chips_optical_scsi_destroy(ibmpc_hardware_chips_optical_scsi *s);
void ibmpc_hardware_chips_optical_scsi_reset(ibmpc_hardware_chips_optical_scsi *s);
lib_bool ibmpc_hardware_chips_optical_scsi_service(ibmpc_hardware_chips_optical_scsi *s);
lib_status ibmpc_hardware_chips_optical_scsi_read(void *owner, lib_u16 port, lib_u64 tick, lib_u32 *value);
lib_status ibmpc_hardware_chips_optical_scsi_write(void *owner, lib_u16 port, lib_u8 bytes, lib_u32 value);

/* LSI 53C1030 SPI. Both BARs expose the same dword registers.
 * Manufacturing page 0 borrows the 16-byte board name until destroy. */
typedef struct ibmpc_hardware_chips_optical_mpt ibmpc_hardware_chips_optical_mpt;
ibmpc_hardware_chips_optical_mpt *ibmpc_hardware_chips_optical_mpt_create(ibmpc_hardware_chips_optical_bus bus,
    const ibmpc_hardware_chips_optical_device *drives, lib_size count, const char board_name[16]);
void ibmpc_hardware_chips_optical_mpt_destroy(ibmpc_hardware_chips_optical_mpt *m);
lib_bool ibmpc_hardware_chips_optical_mpt_service(ibmpc_hardware_chips_optical_mpt *m);
void ibmpc_hardware_chips_optical_mpt_reset(ibmpc_hardware_chips_optical_mpt *m);
lib_u32 ibmpc_hardware_chips_optical_mpt_read(ibmpc_hardware_chips_optical_mpt *m, lib_u32 offset);
void ibmpc_hardware_chips_optical_mpt_write(ibmpc_hardware_chips_optical_mpt *m, lib_u32 offset, lib_u32 value);

typedef struct ibmpc_hardware_chips_optical_ohci ibmpc_hardware_chips_optical_ohci;

#define IBMPC_HARDWARE_CHIPS_OPTICAL_USB_NAK (-2)

/* Executor-only. Attach copies the binding and borrows its context and
 * address until disconnect. Reset restores address zero. The device
 * commits SET_ADDRESS after its status packet. Directions 0/1/2 mean
 * SETUP/OUT/IN. Return the accepted byte count, -1 for STALL or NAK
 * without consuming the packet. An empty successful IN is a real ZLP. */
typedef struct ibmpc_hardware_chips_optical_usb_function {
    void *context;
    void (*reset)(void *context);
    int (*packet)(void *context, unsigned endpoint, unsigned direction, lib_u8 *data, lib_u32 bytes);
    lib_u8 *address;
} ibmpc_hardware_chips_optical_usb_function;

/* USB identity packs VID in the low word and PID in the high word.
 * Ports are zero based. Disconnect with a null source before releasing
 * the provider. Hc register indices are dwords, service time is ns. */
ibmpc_hardware_chips_optical_ohci *ibmpc_hardware_chips_optical_ohci_create(ibmpc_hardware_chips_optical_bus bus, lib_u32 identity);
void ibmpc_hardware_chips_optical_ohci_destroy(ibmpc_hardware_chips_optical_ohci *hc);
void ibmpc_hardware_chips_optical_ohci_reset(ibmpc_hardware_chips_optical_ohci *hc);
void ibmpc_hardware_chips_optical_ohci_connect(ibmpc_hardware_chips_optical_ohci *hc, unsigned port, const ibmpc_hardware_chips_optical_device *source);
void ibmpc_hardware_chips_optical_ohci_attach(ibmpc_hardware_chips_optical_ohci *hc, unsigned port, const ibmpc_hardware_chips_optical_usb_function *function);
lib_u32 ibmpc_hardware_chips_optical_ohci_read(const ibmpc_hardware_chips_optical_ohci *hc, unsigned index);
void ibmpc_hardware_chips_optical_ohci_write(ibmpc_hardware_chips_optical_ohci *hc, unsigned index, lib_u32 value);
lib_bool ibmpc_hardware_chips_optical_ohci_service(ibmpc_hardware_chips_optical_ohci *hc, lib_u64 ticks, lib_bool master);

#endif
