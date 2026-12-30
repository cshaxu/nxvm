#include "ibmpc-hardware/chips/dma8237/dma8237_interface.h"

typedef struct ibmpc_hardware_test_chips_dma8237_transfer_probe {
    lib_u32 cycles;
    lib_u32 terminals;
    lib_u8 channel;
    lib_u16 address;
    ibmpc_hardware_chips_dma8237_cycle kind;
    lib_status result;
    lib_u8 byte;
} ibmpc_hardware_test_chips_dma8237_transfer_probe;

static lib_status ibmpc_hardware_test_chips_dma8237_cycle(void *context, ibmpc_hardware_chips_dma8237_cycle kind, lib_u8 channel,
    lib_u16 address, lib_u8 *byte)
{
    ibmpc_hardware_test_chips_dma8237_transfer_probe *probe = context;
    ++probe->cycles;
    probe->channel = channel;
    probe->address = address;
    probe->kind = kind;
    if (kind == IBMPC_HARDWARE_CHIPS_DMA8237_MEMORY_READ) *byte = 0xa5u;
    probe->byte = *byte;
    return probe->result;
}

static void ibmpc_hardware_test_chips_dma8237_terminal(void *context, lib_u8 channel)
{
    ibmpc_hardware_test_chips_dma8237_transfer_probe *probe = context;
    ++probe->terminals;
    probe->channel = channel;
}

static lib_u16 ibmpc_hardware_test_chips_dma8237_read_word(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 selector)
{
    lib_u8 low = 0u;
    lib_u8 high = 0u;
    ibmpc_hardware_chips_dma8237_write_register(dma, 12u, 0u);
    ibmpc_hardware_chips_dma8237_read_register(dma, selector, &low);
    ibmpc_hardware_chips_dma8237_read_register(dma, selector, &high);
    return (lib_u16)(low | (lib_u16)high << 8);
}

static void ibmpc_hardware_test_chips_dma8237_write_word(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 selector, lib_u16 value)
{
    ibmpc_hardware_chips_dma8237_write_register(dma, 12u, 0u);
    ibmpc_hardware_chips_dma8237_write_register(dma, selector, (lib_u8)value);
    ibmpc_hardware_chips_dma8237_write_register(dma, selector, (lib_u8)(value >> 8));
}

static lib_bool ibmpc_hardware_test_chips_dma8237_first_transfer(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 channel, lib_u8 mode,
    lib_u8 kind, lib_bool compressed, lib_bool fail)
{
    ibmpc_hardware_test_chips_dma8237_transfer_probe probe = { 0u };
    ibmpc_hardware_chips_dma8237_bus bus = { ibmpc_hardware_test_chips_dma8237_cycle, ibmpc_hardware_test_chips_dma8237_terminal, &probe };
    lib_u8 clocks = compressed ? 3u : 4u;
    lib_u8 index;
    lib_u8 status = 0u;
    lib_bool failed = LIB_FALSE;
    ibmpc_hardware_chips_dma8237_reset(dma);
    probe.result = fail ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
    ibmpc_hardware_test_chips_dma8237_write_word(dma, channel * 2u, 0x1234u);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, channel * 2u + 1u, 0u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 8u, compressed ? 8u : 0u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 11u, (lib_u8)(mode << 6 | kind << 2 | channel));
    ibmpc_hardware_chips_dma8237_write_register(dma, 10u, channel);
    ibmpc_hardware_chips_dma8237_set_request(dma, channel, LIB_TRUE);
    failed |= ibmpc_hardware_chips_dma8237_select(dma, ibmpc_hardware_chips_dma8237_get_signals(dma).requests) != channel;
    ibmpc_hardware_chips_dma8237_grant(dma, channel, LIB_FALSE);
    for (index = 0u; index < clocks - 1u; ++index) {
        ibmpc_hardware_chips_dma8237_advance(dma, &bus);
        failed |= probe.cycles != 0u || probe.terminals != 0u;
        failed |= ibmpc_hardware_test_chips_dma8237_read_word(dma, channel * 2u) != 0x1234u;
    }
    ibmpc_hardware_chips_dma8237_advance(dma, &bus);
    failed |= probe.cycles != 1u || probe.channel != channel;
    failed |= probe.address != 0x1234u || probe.kind != (ibmpc_hardware_chips_dma8237_cycle)kind;
    failed |= ibmpc_hardware_test_chips_dma8237_read_word(dma, channel * 2u) != (fail ? 0x1234u : 0x1235u);
    failed |= ibmpc_hardware_test_chips_dma8237_read_word(dma, channel * 2u + 1u) != (fail ? 0u : 0xffffu);
    failed |= probe.terminals != (fail ? 0u : 1u);
    failed |= ibmpc_hardware_chips_dma8237_get_signals(dma).active_channel != 4u;
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &status);
    failed |= (status & 15u) != (fail ? 0u : (1u << channel));
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &status);
    failed |= (status & 15u) != 0u;
    ibmpc_hardware_chips_dma8237_advance(dma, &bus);
    failed |= probe.cycles != 1u;
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_dma8237_memory_to_memory(ibmpc_hardware_chips_dma8237_device *dma)
{
    ibmpc_hardware_test_chips_dma8237_transfer_probe probe = { 0u };
    ibmpc_hardware_chips_dma8237_bus bus = { ibmpc_hardware_test_chips_dma8237_cycle, ibmpc_hardware_test_chips_dma8237_terminal, &probe };
    lib_u8 clock;
    lib_u8 value = 0u;
    lib_bool failed = LIB_FALSE;
    ibmpc_hardware_chips_dma8237_reset(dma);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 0u, 0x2345u);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 2u, 0x6789u);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 3u, 0u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 8u, 1u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 9u, 4u);
    failed |= ibmpc_hardware_chips_dma8237_get_signals(dma).requests != 1u;
    ibmpc_hardware_chips_dma8237_grant(dma, 0u, LIB_FALSE);
    for (clock = 0u; clock < 3u; ++clock) {
        ibmpc_hardware_chips_dma8237_advance(dma, &bus);
        failed |= probe.cycles != 0u;
    }
    ibmpc_hardware_chips_dma8237_advance(dma, &bus);
    failed |= probe.cycles != 1u || probe.kind != IBMPC_HARDWARE_CHIPS_DMA8237_MEMORY_READ;
    failed |= probe.channel != 0u || probe.address != 0x2345u;
    ibmpc_hardware_chips_dma8237_read_register(dma, 13u, &value);
    failed |= value != 0xa5u;
    failed |= ibmpc_hardware_test_chips_dma8237_read_word(dma, 0u) != 0x2345u || ibmpc_hardware_test_chips_dma8237_read_word(dma, 2u) != 0x6789u;
    for (clock = 0u; clock < 3u; ++clock) {
        ibmpc_hardware_chips_dma8237_advance(dma, &bus);
        failed |= probe.cycles != 1u;
    }
    ibmpc_hardware_chips_dma8237_advance(dma, &bus);
    failed |= probe.cycles != 2u || probe.kind != IBMPC_HARDWARE_CHIPS_DMA8237_MEMORY_WRITE;
    failed |= probe.channel != 1u || probe.address != 0x6789u || probe.byte != 0xa5u;
    failed |= ibmpc_hardware_test_chips_dma8237_read_word(dma, 0u) != 0x2346u || ibmpc_hardware_test_chips_dma8237_read_word(dma, 2u) != 0x678au;
    failed |= ibmpc_hardware_test_chips_dma8237_read_word(dma, 3u) != 0xffffu || probe.terminals != 2u;
    failed |= ibmpc_hardware_chips_dma8237_get_signals(dma).active_channel != 4u;
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &value);
    failed |= (value & 15u) != 2u;
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_dma8237_reset_and_cascade(ibmpc_hardware_chips_dma8237_device *dma)
{
    ibmpc_hardware_test_chips_dma8237_transfer_probe probe = { 0u };
    ibmpc_hardware_chips_dma8237_bus bus = { ibmpc_hardware_test_chips_dma8237_cycle, ibmpc_hardware_test_chips_dma8237_terminal, &probe };
    lib_u8 channel;
    lib_u8 clock;
    lib_bool failed = LIB_FALSE;
    ibmpc_hardware_chips_dma8237_reset(dma);
    /* A guest-programmed cascade slot must release without a local cycle. */
    ibmpc_hardware_chips_dma8237_write_register(dma, 11u, 0xc0u);
    ibmpc_hardware_chips_dma8237_grant(dma, 0u, LIB_FALSE);
    for (clock = 0u; clock < 4u; ++clock) ibmpc_hardware_chips_dma8237_advance(dma, &bus);
    failed |= probe.cycles != 0u || probe.terminals != 0u;
    failed |= ibmpc_hardware_chips_dma8237_get_signals(dma).active_channel != 4u;
    /* Master clear resets control, requests and grants, not programmed
     * addresses/counts/modes. Software block requests remain non-maskable. */
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 4u, 0x1234u);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 5u, 0x5678u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 11u, 0x82u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 9u, 6u);
    ibmpc_hardware_chips_dma8237_grant(dma, 2u, LIB_FALSE);
    ibmpc_hardware_chips_dma8237_terminate(dma);
    ibmpc_hardware_chips_dma8237_write_register(dma, 13u, 0u);
    failed |= ibmpc_hardware_chips_dma8237_get_signals(dma).requests != 0u;
    failed |= ibmpc_hardware_chips_dma8237_get_signals(dma).active_channel != 4u;
    failed |= ibmpc_hardware_test_chips_dma8237_read_word(dma, 4u) != 0x1234u || ibmpc_hardware_test_chips_dma8237_read_word(dma, 5u) != 0x5678u;
    ibmpc_hardware_chips_dma8237_write_register(dma, 9u, 6u);
    failed |= ibmpc_hardware_chips_dma8237_get_signals(dma).requests != 4u;
    ibmpc_hardware_chips_dma8237_write_register(dma, 9u, 2u);
    for (channel = 0u; channel < 4u; ++channel) ibmpc_hardware_chips_dma8237_set_request(dma, channel, LIB_TRUE);
    failed |= ibmpc_hardware_chips_dma8237_get_signals(dma).requests != 0u;
    ibmpc_hardware_chips_dma8237_write_register(dma, 14u, 0u);
    failed |= ibmpc_hardware_chips_dma8237_get_signals(dma).requests != 15u;
    return failed;
}

static lib_bool ibmpc_hardware_test_chips_dma8237_maximum_count(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 mode)
{
    ibmpc_hardware_test_chips_dma8237_transfer_probe probe = {0};
    const ibmpc_hardware_chips_dma8237_bus bus = {ibmpc_hardware_test_chips_dma8237_cycle, ibmpc_hardware_test_chips_dma8237_terminal, &probe};
    lib_u32 transfer;
    lib_u8 status = 0u;

    ibmpc_hardware_chips_dma8237_reset(dma);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 4u, 0x1234u);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 5u, 0xffffu);
    ibmpc_hardware_chips_dma8237_write_register(dma, 11u, (lib_u8)(mode << 6u | 6u));
    ibmpc_hardware_chips_dma8237_write_register(dma, 10u, 2u);
    ibmpc_hardware_chips_dma8237_set_request(dma, 2u, LIB_TRUE);
    for (transfer = 0u; transfer < 65536u; ++transfer) {
        if (ibmpc_hardware_chips_dma8237_get_signals(dma).active_channel == 4u)
            ibmpc_hardware_chips_dma8237_grant(dma, 2u, LIB_FALSE);
        for (lib_u8 clock = 0u; clock < 4u && probe.cycles == transfer; ++clock)
            ibmpc_hardware_chips_dma8237_advance(dma, &bus);
        if (probe.cycles != transfer + 1u ||
            ibmpc_hardware_test_chips_dma8237_read_word(dma, 5u) != (lib_u16)(0xfffeu - transfer) ||
            probe.terminals != (transfer == 65535u ? 1u : 0u)) return LIB_TRUE;
    }
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &status);
    return ibmpc_hardware_test_chips_dma8237_read_word(dma, 4u) != 0x1234u || (status & 15u) != 4u ||
        ibmpc_hardware_chips_dma8237_get_signals(dma).active_channel != 4u;
}

static lib_bool ibmpc_hardware_test_chips_dma8237_maximum_memory_to_memory(ibmpc_hardware_chips_dma8237_device *dma)
{
    ibmpc_hardware_test_chips_dma8237_transfer_probe probe = {0};
    const ibmpc_hardware_chips_dma8237_bus bus = {ibmpc_hardware_test_chips_dma8237_cycle, ibmpc_hardware_test_chips_dma8237_terminal, &probe};

    ibmpc_hardware_chips_dma8237_reset(dma);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 0u, 0x2345u);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 2u, 0x6789u);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 3u, 0xffffu);
    ibmpc_hardware_chips_dma8237_write_register(dma, 8u, 1u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 9u, 4u);
    ibmpc_hardware_chips_dma8237_grant(dma, 0u, LIB_FALSE);
    for (lib_u8 clock = 0u; clock < 8u; ++clock) ibmpc_hardware_chips_dma8237_advance(dma, &bus);
    return probe.cycles != 2u || probe.terminals != 0u ||
        ibmpc_hardware_test_chips_dma8237_read_word(dma, 0u) != 0x2346u || ibmpc_hardware_test_chips_dma8237_read_word(dma, 2u) != 0x678au ||
        ibmpc_hardware_test_chips_dma8237_read_word(dma, 3u) != 0xfffeu;
}

static lib_bool ibmpc_hardware_test_chips_dma8237_completion(ibmpc_hardware_chips_dma8237_device *dma, lib_u8 mode,
    lib_bool autoinitialize, lib_bool masked, lib_bool external_eop)
{
    ibmpc_hardware_test_chips_dma8237_transfer_probe probe = {0};
    const ibmpc_hardware_chips_dma8237_bus bus = {ibmpc_hardware_test_chips_dma8237_cycle, ibmpc_hardware_test_chips_dma8237_terminal, &probe};
    lib_u8 status = 0u;

    ibmpc_hardware_chips_dma8237_reset(dma);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 4u, 0x1234u);
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 5u, external_eop ? 5u : 0u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 11u,
        (lib_u8)(mode << 6u | (autoinitialize ? 0x10u : 0u) | 6u));
    ibmpc_hardware_chips_dma8237_write_register(dma, 10u, 2u);
    ibmpc_hardware_chips_dma8237_set_request(dma, 2u, LIB_TRUE);
    ibmpc_hardware_chips_dma8237_grant(dma, 2u, LIB_FALSE);
    if (masked) ibmpc_hardware_chips_dma8237_write_register(dma, 10u, 6u);
    if (external_eop) ibmpc_hardware_chips_dma8237_terminate(dma);
    for (lib_u8 clock = 0u; clock < 4u; ++clock) ibmpc_hardware_chips_dma8237_advance(dma, &bus);
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &status);
    if (probe.cycles != (external_eop ? 0u : 1u) || probe.terminals != 1u ||
        ibmpc_hardware_test_chips_dma8237_read_word(dma, 4u) !=
            (autoinitialize || external_eop ? 0x1234u : 0x1235u) ||
        ibmpc_hardware_test_chips_dma8237_read_word(dma, 5u) !=
            (external_eop ? 5u : (autoinitialize ? 0u : 0xffffu)) ||
        (status & 15u) != 4u ||
        ibmpc_hardware_chips_dma8237_get_signals(dma).active_channel != 4u ||
        ibmpc_hardware_chips_dma8237_get_signals(dma).requests !=
            (autoinitialize && !masked ? 4u : 0u)) return LIB_TRUE;
    ibmpc_hardware_chips_dma8237_write_register(dma, 10u, 2u);
    return ibmpc_hardware_chips_dma8237_get_signals(dma).requests != 4u;
}

static lib_bool ibmpc_hardware_test_chips_dma8237_software_request_status(ibmpc_hardware_chips_dma8237_device *dma)
{
    ibmpc_hardware_test_chips_dma8237_transfer_probe probe = {0};
    const ibmpc_hardware_chips_dma8237_bus bus = {ibmpc_hardware_test_chips_dma8237_cycle, ibmpc_hardware_test_chips_dma8237_terminal, &probe};
    lib_u8 status = 0u;
    ibmpc_hardware_chips_dma8237_reset(dma);
    ibmpc_hardware_chips_dma8237_write_register(dma, 11u, 0x82u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 9u, 6u);
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &status);
    if (status != 0x40u || ibmpc_hardware_chips_dma8237_get_signals(dma).requests != 4u)
        return LIB_TRUE;
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &status);
    if (status != 0x40u) return LIB_TRUE;
    ibmpc_hardware_chips_dma8237_write_register(dma, 9u, 2u);
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &status);
    if (status != 0u || ibmpc_hardware_chips_dma8237_get_signals(dma).requests != 0u)
        return LIB_TRUE;
    ibmpc_hardware_test_chips_dma8237_write_word(dma, 5u, 0u);
    ibmpc_hardware_chips_dma8237_write_register(dma, 9u, 6u);
    ibmpc_hardware_chips_dma8237_grant(dma, 2u, LIB_FALSE);
    for (lib_u8 clock = 0u; clock < 4u; ++clock) ibmpc_hardware_chips_dma8237_advance(dma, &bus);
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &status);
    if (status != 4u || probe.cycles != 1u || probe.terminals != 1u)
        return LIB_TRUE;
    ibmpc_hardware_chips_dma8237_read_register(dma, 8u, &status);
    return status != 0u || ibmpc_hardware_chips_dma8237_get_signals(dma).requests != 0u;
}

int main(void)
{
    ibmpc_hardware_chips_dma8237_device *dma = LIB_NULL;
    lib_u8 channel;
    lib_u8 mode;
    lib_u8 kind;
    lib_u8 compressed;
    lib_bool failed = LIB_FALSE;
    if (ibmpc_hardware_chips_dma8237_create(&dma) != LIB_STATUS_OK) return 1;
    for (channel = 0u; channel < 4u; ++channel) {
        for (mode = 0u; mode < 3u; ++mode) {
            for (kind = 0u; kind < 3u; ++kind) {
                for (compressed = 0u; compressed < 2u; ++compressed) {
                    failed |= ibmpc_hardware_test_chips_dma8237_first_transfer(dma, channel, mode, kind,
                        compressed != 0u, LIB_FALSE);
                    failed |= ibmpc_hardware_test_chips_dma8237_first_transfer(dma, channel, mode, kind,
                        compressed != 0u, LIB_TRUE);
                }
            }
        }
    }
    failed |= ibmpc_hardware_test_chips_dma8237_memory_to_memory(dma);
    failed |= ibmpc_hardware_test_chips_dma8237_reset_and_cascade(dma);
    failed |= ibmpc_hardware_test_chips_dma8237_software_request_status(dma);
    for (mode = 0u; mode < 3u; ++mode) {
        failed |= ibmpc_hardware_test_chips_dma8237_maximum_count(dma, mode);
        for (lib_u8 flags = 0u; flags < 8u; ++flags) {
            failed |= ibmpc_hardware_test_chips_dma8237_completion(dma, mode,
                (flags & 1u) != 0u, (flags & 2u) != 0u,
                (flags & 4u) != 0u);
        }
    }
    failed |= ibmpc_hardware_test_chips_dma8237_maximum_memory_to_memory(dma);
    ibmpc_hardware_chips_dma8237_destroy(dma);
    return failed ? 1 : 0;
}
