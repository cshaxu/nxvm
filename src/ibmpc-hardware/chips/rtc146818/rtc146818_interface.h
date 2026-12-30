/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_RTC146818_RTC146818_INTERFACE_H
#define IBMPC_HARDWARE_CHIPS_RTC146818_RTC146818_INTERFACE_H
#include "lib/types/scalar_interface.h"

/* Classic MC146818 registers occupy 00h--3Fh; compatible extended NVRAM
 * occupies 00h--7Fh. Construction selects the implemented address space. */
#define IBMPC_HARDWARE_CHIPS_RTC146818_DEFAULT_REGISTER_COUNT 0x40u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REGISTER_COUNT 0x80u

#define IBMPC_HARDWARE_CHIPS_RTC146818_SECOND       0x00u
#define IBMPC_HARDWARE_CHIPS_RTC146818_SECOND_ALARM 0x01u
#define IBMPC_HARDWARE_CHIPS_RTC146818_MINUTE       0x02u
#define IBMPC_HARDWARE_CHIPS_RTC146818_MINUTE_ALARM 0x03u
#define IBMPC_HARDWARE_CHIPS_RTC146818_HOUR         0x04u
#define IBMPC_HARDWARE_CHIPS_RTC146818_HOUR_ALARM   0x05u
#define IBMPC_HARDWARE_CHIPS_RTC146818_DAY_WEEK     0x06u
#define IBMPC_HARDWARE_CHIPS_RTC146818_DAY_MONTH    0x07u
#define IBMPC_HARDWARE_CHIPS_RTC146818_MONTH        0x08u
#define IBMPC_HARDWARE_CHIPS_RTC146818_YEAR         0x09u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_A        0x0au
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_B        0x0bu
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_C        0x0cu
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_D        0x0du

#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_A_UIP 0x80u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SET 0x80u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_PIE 0x40u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_AIE 0x20u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_UIE 0x10u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_SQWE 0x08u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_DM  0x04u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_B_24H 0x02u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_IRQF 0x80u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_PF 0x40u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_AF 0x20u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_C_UF 0x10u
#define IBMPC_HARDWARE_CHIPS_RTC146818_REG_D_VRT 0x80u

typedef struct ibmpc_hardware_chips_rtc146818_device ibmpc_hardware_chips_rtc146818_device;
typedef void (*ibmpc_hardware_chips_rtc146818_output_provider)(void *context, lib_bool asserted);
typedef struct ibmpc_hardware_chips_rtc146818_config {
    lib_u32 ticks_per_second;
    lib_u32 uip_lead_ticks;
    lib_u32 update_ticks;
    /* False selects classic 64 registers; true selects compatible 128. */
    lib_bool extended_registers;
} ibmpc_hardware_chips_rtc146818_config;

/* One execution owner, no concurrent calls. Config is copied; the output
 * context is borrowed until destroy. Output callbacks deliver logical IRQ
 * levels and must not recursively execute or destroy this RTC.
 * Durations use the configured ticks/second, never host time. Zero phase
 * inputs use 244 microseconds lead and 248/1984 microseconds update for
 * fast/32-kHz bases, rounded down
 * with a one-tick minimum; the caller owns its precision/provenance claim. */
lib_status ibmpc_hardware_chips_rtc146818_create(const ibmpc_hardware_chips_rtc146818_config *config,
    ibmpc_hardware_chips_rtc146818_output_provider output, void *context, ibmpc_hardware_chips_rtc146818_device **out_rtc);
void ibmpc_hardware_chips_rtc146818_destroy(ibmpc_hardware_chips_rtc146818_device *rtc);
/* RESET retains calendar, phase and RAM, clears enabled IRQ delivery. */
void ibmpc_hardware_chips_rtc146818_reset(ibmpc_hardware_chips_rtc146818_device *rtc);
/* Direct chip register selectors only; board index/NMI latches are external.
 * Reading C acknowledges flags/IRQ. Invalid reads return zero; invalid writes
 * are ignored. Guest-supplied malformed calendar data is not L3-qualified. */
lib_u8 ibmpc_hardware_chips_rtc146818_read_register(ibmpc_hardware_chips_rtc146818_device *rtc, lib_u8 index);
void ibmpc_hardware_chips_rtc146818_write_register(ibmpc_hardware_chips_rtc146818_device *rtc, lib_u8 index, lib_u8 value);
void ibmpc_hardware_chips_rtc146818_advance(ibmpc_hardware_chips_rtc146818_device *rtc, lib_u64 elapsed_ticks);
lib_bool ibmpc_hardware_chips_rtc146818_get_square_wave(const ibmpc_hardware_chips_rtc146818_device *rtc);
/* Observation only: OK returns a positive distance; INVALID_STATE means no
 * scheduled IRQ, including a stopped divider. Bad arguments are separate. */
lib_status ibmpc_hardware_chips_rtc146818_ticks_until_irq(const ibmpc_hardware_chips_rtc146818_device *rtc, lib_u64 *out_ticks);
#endif
