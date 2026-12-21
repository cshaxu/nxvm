#include "board/ddc_interface.h"
#include "lib/types/test_interface.h"

static void start(runos_ddc *bus)
{
    runos_ddc_drive(bus, 0, 1);
    runos_ddc_drive(bus, 1, 1);
    runos_ddc_drive(bus, 1, 0);
}

static lib_bool bit(runos_ddc *bus, lib_bool data)
{
    runos_ddc_drive(bus, 0, data);
    runos_ddc_drive(bus, 1, data);
    const lib_u32 gpio = data ? 0u : 0x10000000u;
    const lib_u32 word = runos_ddc_gpio(bus, gpio, 0);
    const lib_u32 lane = runos_ddc_gpio(bus, gpio, 1);
    lib_test_assert((word >> 8) == lane && (lane & 0x20u));
    lib_test_assert(((lane & 0x10u) != 0) == (data && !bus->low));
    return (lane & 0x10u) != 0;
}

static lib_bool send(runos_ddc *bus, lib_u8 value)
{
    for (unsigned mask = 128u; mask; mask >>= 1)
        bit(bus, (value & mask) != 0);
    return !bit(bus, 1);
}

static lib_u8 read_byte(runos_ddc *bus, lib_bool last)
{
    lib_u8 value = 0;
    for (unsigned i = 0; i < 8u; ++i)
        value = (lib_u8)(value * 2u + bit(bus, 1));
    bit(bus, last);
    return value;
}

int main(void)
{
    runos_ddc bus = {0};
    start(&bus);
    lib_test_assert(!send(&bus, 0xa2));
    start(&bus);
    lib_test_assert(send(&bus, 0xa0));
    lib_test_assert(send(&bus, 0));
    start(&bus);
    lib_test_assert(send(&bus, 0xa1));
    lib_u8 bytes[128], sum = 0;
    for (unsigned i = 0; i < sizeof(bytes); ++i) {
        bytes[i] = read_byte(&bus, i == 127u);
        sum += bytes[i];
    }
    lib_test_assert(!sum && bytes[1] == 255 && bytes[126] == 0);
    lib_test_assert((bytes[56] | ((bytes[58] & 0xf0u) << 4)) == 1280u);
    lib_test_assert((bytes[59] | ((bytes[61] & 0xf0u) << 4)) == 1024u);
    start(&bus);
    lib_test_assert(send(&bus, 0xa0));
    lib_test_assert(send(&bus, 54));
    start(&bus);
    lib_test_assert(send(&bus, 0xa1));
    lib_test_assert(read_byte(&bus, 1) == 0x30);
    runos_ddc_drive(&bus, 0, 0);
    runos_ddc_drive(&bus, 1, 0);
    runos_ddc_drive(&bus, 1, 1);
    lib_test_assert(!bus.low);
    return 0;
}
