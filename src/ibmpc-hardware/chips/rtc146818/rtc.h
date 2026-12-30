/* Copyright 2012-2026 Neko. */
#ifndef IBMPC_HARDWARE_CHIPS_RTC146818_RTC_H
#define IBMPC_HARDWARE_CHIPS_RTC146818_RTC_H
#include "ibmpc-hardware/chips/rtc146818/rtc146818_interface.h"

typedef struct ibmpc_hardware_chips_rtc146818_calendar {
    lib_u8 second;
    lib_u8 minute;
    lib_u8 hour;
    lib_u8 day_week;
    lib_u8 day_month;
    lib_u8 month;
    lib_u8 year;
    lib_u64 second_ticks;
    lib_u64 periodic_ticks;
} ibmpc_hardware_chips_rtc146818_calendar;

struct ibmpc_hardware_chips_rtc146818_device {
    lib_u8 registers[IBMPC_HARDWARE_CHIPS_RTC146818_REGISTER_COUNT];
    lib_u8 register_count;
    ibmpc_hardware_chips_rtc146818_calendar calendar;
    ibmpc_hardware_chips_rtc146818_output_provider output;
    void *output_context;
    lib_u32 ticks_per_second;
    lib_u32 uip_lead_ticks;
    lib_u32 update_ticks;
    lib_bool daylight_fallback_done;
};

#endif
