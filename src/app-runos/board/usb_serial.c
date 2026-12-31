#include "usb_serial.h"
#include "lib/types/memory_interface.h"

typedef app_runos_board_usb_serial app_runos_board_serial;

static void app_runos_board_serial_reset(void *context)
{
    app_runos_board_serial *s = context;
    *s = (app_runos_board_serial){
        .function = s->function, .number = s->number,
        .coding = {0x80, 0x25, 0, 0, 0, 0, 8}
    };
}

static int app_runos_board_serial_string(app_runos_board_serial *s, unsigned index)
{
    static const char *const names[] = {"", "RunOS", "USB Serial", "COM"};
    if (index > 3) return -1;
    unsigned n = 2;
    for (const char *p = names[index]; *p; ++p) {
        s->reply[n++] = (lib_u8)*p;
        s->reply[n++] = 0;
    }
    if (index == 3) {
        unsigned divisor = s->number >= 100 ? 100 : s->number >= 10 ? 10 : 1;
        for (; divisor; divisor /= 10) {
            s->reply[n++] = (lib_u8)('0' + s->number / divisor % 10);
            s->reply[n++] = 0;
        }
    }
    s->reply[0] = (lib_u8)n;
    s->reply[1] = 3;
    return (int)n;
}

static int app_runos_board_serial_descriptor(app_runos_board_serial *s, unsigned type, unsigned index)
{
    static const lib_u8 device[] = {
        18,1,0x10,1,2,0,0,64,0x55,0x52,7,0,0,1,1,2,3,1
    };
    static const lib_u8 config[] = {
        9,2,67,0,2,1,0,0x80,50,
        9,4,0,0,1,2,2,1,0,
        5,0x24,0,0x10,1, 5,0x24,1,0,1, 4,0x24,2,2, 5,0x24,6,0,1,
        7,5,0x83,3,16,0,16,
        9,4,1,0,2,10,0,0,0,
        7,5,0x81,2,64,0,0, 7,5,2,2,64,0,0
    };
    static const lib_u8 language[] = {4,3,9,4};
    if (type == 3 && index) return app_runos_board_serial_string(s, index);
    if (index) return -1;
    switch (type) {
    case 1: lib_memory_copy(s->reply, device, sizeof(device)); return sizeof(device);
    case 2: lib_memory_copy(s->reply, config, sizeof(config)); return sizeof(config);
    case 3: lib_memory_copy(s->reply, language, sizeof(language)); return sizeof(language);
    default: return -1;
    }
}

static int app_runos_board_serial_request(app_runos_board_serial *s, const lib_u8 *p)
{
    if ((p[0] & 0x60u) == 0x20u && (!s->configuration || p[4] || p[5])) return -1;
    switch (p[0] * 256u + p[1]) {
    case 0x8006: return app_runos_board_serial_descriptor(s, p[3], p[2]);
    case 0x8000: case 0x8100: case 0x8200:
        s->reply[0] = s->reply[1] = 0;
        return 2;
    case 0x8008: s->reply[0] = s->configuration; return 1;
    case 0x810a: s->reply[0] = 0; return 1;
    case 0x0005: return p[2] < 128 && !p[3] ? 0 : -1;
    case 0x0009: return p[2] <= 1 && !p[3] ? 0 : -1;
    case 0x010b: case 0x0201: return !p[2] && !p[3] ? 0 : -1;
    case 0x2120: return p[6] == 7 && !p[7] ? 0 : -1;
    case 0xa121:
        if (p[6] != 7 || p[7]) return -1;
        lib_memory_copy(s->reply, s->coding, 7); return 7;
    case 0x2122: return p[6] || p[7] ? -1 : 0;
    default: return -1;
    }
}

static int app_runos_board_serial_control(app_runos_board_serial *s, unsigned direction, lib_u8 *data, lib_u32 bytes)
{
    if (!direction) {
        s->request = 0xff;
        if (bytes != 8) return -1;
        int size = app_runos_board_serial_request(s, data);
        if (size < 0) return -1;
        unsigned limit = data[6] + 256u * data[7];
        s->request = data[1];
        s->value = data[2];
        s->offset = 0;
        s->length = (lib_u8)((unsigned)size < limit ? (unsigned)size : limit);
        return 8;
    }
    if (s->request == 0xff) return -1;
    if (direction == 1) {
        if (!bytes) {
            s->request = 0xff;
            return 0;
        }
        if (s->request != 0x20 || bytes != 7) return -1;
        lib_memory_copy(s->coding, data, 7);
        s->request = 0;
        return 7;
    }
    if (!bytes) {
        lib_u8 request = s->request;
        s->request = 0xff;
        switch (request) {
        case 5: s->address = s->value; break;
        case 9: s->configuration = s->value; s->notify = LIB_TRUE; break;
        case 0x22: s->lines = s->value; s->notify = LIB_TRUE; break;
        }
        return 0;
    }
    unsigned left = s->length - s->offset;
    if (bytes > left) bytes = left;
    if (bytes) lib_memory_copy(data, s->reply + s->offset, bytes);
    s->offset += (lib_u8)bytes;
    return (int)bytes;
}

/* A disconnected cable. No loopback, carrier, or host traffic. */
static int app_runos_board_serial_packet(void *context, unsigned endpoint, unsigned direction, lib_u8 *data, lib_u32 bytes)
{
    app_runos_board_serial *s = context;
    if (!endpoint) return app_runos_board_serial_control(s, direction, data, bytes);
    if (!s->configuration) return -1;
    if (endpoint == 2 && direction == 1) return (int)bytes;
    if (endpoint == 1 && direction == 2) return IBMPC_HARDWARE_CHIPS_OPTICAL_USB_NAK;
    if (endpoint != 3 || direction != 2) return -1;
    if (!s->notify) return IBMPC_HARDWARE_CHIPS_OPTICAL_USB_NAK;
    static const lib_u8 state[] = {0xa1,0x20,0,0,0,0,2,0,0,0};
    if (bytes < sizeof(state)) return -1;
    lib_memory_copy(data, state, sizeof(state));
    s->notify = LIB_FALSE;
    return sizeof(state);
}

void app_runos_board_usb_serial_init(app_runos_board_usb_serial *serial, lib_u8 number)
{
    serial->number = number;
    serial->function = (ibmpc_hardware_chips_optical_usb_function){
        serial, app_runos_board_serial_reset, app_runos_board_serial_packet, &serial->address
    };
    app_runos_board_serial_reset(serial);
}
