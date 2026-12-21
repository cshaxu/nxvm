#include "ddc_interface.h"

/* Analog EDID 1.3, 1280x1024 at 60 Hz, 108 MHz, no extension block. */
static const lib_u8 monitor[128] = {
    0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x4a, 0xae, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x01, 0x0a, 0x01, 0x03, 0x08, 0x22, 0x1b, 0x78, 0x0a, 0xee, 0x91, 0xa3, 0x54, 0x4c, 0x99, 0x26,
    0x0f, 0x50, 0x54, 0x21, 0x08, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x30, 0x2a, 0x00, 0x98, 0x51, 0x00, 0x2a, 0x40, 0x30, 0x70,
    0x13, 0x00, 0x52, 0x0e, 0x11, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0xfd, 0x00, 0x32, 0x4b, 0x1e,
    0x51, 0x0b, 0x00, 0x0a, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x00, 0x00, 0x00, 0xfc, 0x00, 0x52,
    0x75, 0x6e, 0x4f, 0x53, 0x20, 0x31, 0x32, 0x38, 0x30, 0x0a, 0x20, 0x20, 0x00, 0x00, 0x00, 0x10,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04
};

/* GPIO data occupies byte 1. Released DDC lines are pulled high unless
 * the display is driving SDA low. Sample before selecting the read lane. */
lib_u32 runos_ddc_gpio(const runos_ddc *bus, lib_u32 value, lib_u32 lane)
{
    value |= ~(value >> 16) & 0x3000u;
    if (bus->low) value &= ~0x1000u;
    return value >> (lane * 8u);
}

enum { IDLE, ADDRESS, OFFSET, TRANSMIT, ACK, WAIT_ACK };

static void receive(runos_ddc *bus, lib_bool bit)
{
    bus->data = (lib_u8)((bus->data << 1) | bit);
    if (++bus->bits != 8u) return;
    if (bus->phase == ADDRESS) {
        if ((bus->data >> 1) != 0x50u) {
            bus->phase = IDLE;
            return;
        }
        bus->next = (bus->data & 1u) ? TRANSMIT : OFFSET;
    } else {
        bus->offset = bus->data;
        bus->next = IDLE;
    }
    bus->phase = ACK;
    bus->bits = 0;
}

static void sample(runos_ddc *bus, lib_bool bit)
{
    switch (bus->phase) {
    case ADDRESS:
    case OFFSET:
        receive(bus, bit);
        break;
    case ACK:
        bus->phase = bus->next;
        break;
    case TRANSMIT:
        if (++bus->bits == 8u) {
            ++bus->offset;
            bus->phase = WAIT_ACK;
            bus->bits = 0;
        }
        break;
    case WAIT_ACK:
        bus->phase = bit ? IDLE : TRANSMIT;
        break;
    }
}

/* Sample SDA on rising edges. Change the monitor's open-drain drive
 * only on falling edges, including the ninth (acknowledgement) bit. */
void runos_ddc_drive(runos_ddc *bus, lib_bool clock, lib_bool line)
{
    if (clock && bus->clock && line != bus->line && !bus->low) {
        bus->phase = line ? IDLE : ADDRESS;
        bus->bits = 0;
        bus->data = 0;
    } else if (clock && !bus->clock) {
        sample(bus, line);
    } else if (!clock && bus->clock) {
        bus->low = bus->phase == ACK ||
            (bus->phase == TRANSMIT &&
                !(monitor[bus->offset & 127u] & (0x80u >> bus->bits)));
    }
    bus->clock = clock;
    bus->line = line;
}
