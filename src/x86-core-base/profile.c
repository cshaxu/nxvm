#include "x86-core-base/processor_interface.h"

const char *x86_core_base_cpu_profile_name(x86_core_base_cpu_profile profile)
{
    switch (profile) {
    case X86_CORE_BASE_CPU_PROFILE_8086: return "8086";
    case X86_CORE_BASE_CPU_PROFILE_8088: return "8088";
    case X86_CORE_BASE_CPU_PROFILE_80186: return "80186";
    case X86_CORE_BASE_CPU_PROFILE_80286: return "80286";
    case X86_CORE_BASE_CPU_PROFILE_80386: return "80386";
    case X86_CORE_BASE_CPU_PROFILE_80486SX: return "80486SX";
    case X86_CORE_BASE_CPU_PROFILE_V30: return "V30";
    case X86_CORE_BASE_CPU_PROFILE_AM386SXLV: return "Am386SXLV";
    case X86_CORE_BASE_CPU_PROFILE_DEFAULT: return "default";
    }
    return "invalid";
}
