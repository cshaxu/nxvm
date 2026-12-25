/* Copyright 2012-2014 Neko. */

#ifndef X86_CORE_SOFT_CPU_H
#define X86_CORE_SOFT_CPU_H


#include "x86-core-soft/cpu/cpu_interface.h"
#include "x86-core-soft/fpu/fpu_interface.h"
#include "lib/types/scalar_interface.h"
/* CPU-local arithmetic notation; no board support dependency. */
#define X86_CORE_SOFT_CPU_BIT_IS_SET(state, flag) (!!((state) & (flag)))
#define X86_CORE_SOFT_CPU_BIT_SET(destination, source) ((destination) |= (source))
#define X86_CORE_SOFT_CPU_BIT_CLEAR(destination, source) ((destination) &= ~(source))
#define X86_CORE_SOFT_CPU_BIT_MAKE(destination, source, enabled) \
    ((enabled) ? X86_CORE_SOFT_CPU_BIT_SET((destination), (source)) : \
        X86_CORE_SOFT_CPU_BIT_CLEAR((destination), (source)))

#define X86_CORE_SOFT_CPU_MASK_U8(value) ((lib_u8)(value))
#define X86_CORE_SOFT_CPU_MASK_U16(value) ((lib_u16)(value))
#define X86_CORE_SOFT_CPU_MASK_U24(value) ((lib_u32)(value) & 0x00ffffffu)
#define X86_CORE_SOFT_CPU_MASK_U32(value) ((lib_u32)(value))
#define X86_CORE_SOFT_CPU_MASK_U64(value) ((lib_u64)(value))

#define X86_CORE_SOFT_CPU_REFERENCE_OF(value) lib_pointer_to_uptr(&(value))

#define X86_CORE_SOFT_CPU_MSB_7 0x40u
#define X86_CORE_SOFT_CPU_MSB_8 0x80u
#define X86_CORE_SOFT_CPU_MSB_15 0x4000u
#define X86_CORE_SOFT_CPU_MSB_16 0x8000u
#define X86_CORE_SOFT_CPU_MSB_31 0x40000000u
#define X86_CORE_SOFT_CPU_MSB_32 0x80000000u
#define X86_CORE_SOFT_CPU_GET_MSB_7(value) (X86_CORE_SOFT_CPU_MASK_U8(value) & X86_CORE_SOFT_CPU_MSB_7)
#define X86_CORE_SOFT_CPU_GET_MSB_8(value) (X86_CORE_SOFT_CPU_MASK_U8(value) & X86_CORE_SOFT_CPU_MSB_8)
#define X86_CORE_SOFT_CPU_GET_MSB_15(value) (X86_CORE_SOFT_CPU_MASK_U16(value) & X86_CORE_SOFT_CPU_MSB_15)
#define X86_CORE_SOFT_CPU_GET_MSB_16(value) (X86_CORE_SOFT_CPU_MASK_U16(value) & X86_CORE_SOFT_CPU_MSB_16)
#define X86_CORE_SOFT_CPU_GET_MSB_31(value) (X86_CORE_SOFT_CPU_MASK_U32(value) & X86_CORE_SOFT_CPU_MSB_31)
#define X86_CORE_SOFT_CPU_GET_MSB_32(value) (X86_CORE_SOFT_CPU_MASK_U32(value) & X86_CORE_SOFT_CPU_MSB_32)
#define X86_CORE_SOFT_CPU_GET_LSB(value) X86_CORE_SOFT_CPU_BIT_IS_SET((value), 1u)
#define X86_CORE_SOFT_CPU_GET_LSB_U8(value) (X86_CORE_SOFT_CPU_MASK_U8(value) & 1u)
#define X86_CORE_SOFT_CPU_GET_LSB_U16(value) (X86_CORE_SOFT_CPU_MASK_U16(value) & 1u)
#define X86_CORE_SOFT_CPU_GET_LSB_U32(value) (X86_CORE_SOFT_CPU_MASK_U32(value) & 1u)

#ifdef __cplusplus
extern "C" {
#endif

#define X86_CORE_SOFT_CPU_DEVICE_CPU X86_CORE_SOFT_CPU_DEVICE_NAME
#define X86_CORE_SOFT_CPU_DEFAULT_SMBASE X86_CORE_BASE_SX_RESET_BASE

#define X86_CORE_SOFT_CPU_NEC_PSW_MD 0x8000u

static inline lib_bool x86_core_soft_cpu_profile_has_386_semantics(x86_core_base_cpu_profile profile)
{
    return profile == X86_CORE_BASE_CPU_PROFILE_80386 ||
        profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV;
}

static inline lib_u32 x86_core_soft_cpu_profile_external_address(x86_core_base_cpu_profile profile,
    lib_u32 physical)
{
    return profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV ? X86_CORE_SOFT_CPU_MASK_U24(physical) : physical;
}

/* Family capabilities are not an ordering of the public profile enum. */
static inline lib_bool x86_core_soft_cpu_profile_has_protected_architecture(x86_core_base_cpu_profile profile)
{
    return profile == X86_CORE_BASE_CPU_PROFILE_80286 ||
        x86_core_soft_cpu_profile_has_386_semantics(profile) ||
        profile == X86_CORE_BASE_CPU_PROFILE_80486SX;
}

static inline lib_bool x86_core_soft_cpu_profile_has_32bit_architecture(x86_core_base_cpu_profile profile)
{
    return x86_core_soft_cpu_profile_has_386_semantics(profile) ||
        profile == X86_CORE_BASE_CPU_PROFILE_80486SX;
}

static inline lib_bool x86_core_soft_cpu_profile_has_186_integer(x86_core_base_cpu_profile profile)
{
    return profile == X86_CORE_BASE_CPU_PROFILE_80186 ||
        profile == X86_CORE_BASE_CPU_PROFILE_V30 ||
        x86_core_soft_cpu_profile_has_protected_architecture(profile);
}

static inline lib_bool x86_core_soft_cpu_profile_allows_minimum(x86_core_base_cpu_profile profile,
    x86_core_base_cpu_profile minimum)
{
    switch (minimum) {
    case X86_CORE_BASE_CPU_PROFILE_8086:
        return x86_core_soft_cpu_profile_has_8086_semantics(profile) ||
            x86_core_soft_cpu_profile_has_186_integer(profile);
    case X86_CORE_BASE_CPU_PROFILE_80186:
        return x86_core_soft_cpu_profile_has_186_integer(profile);
    case X86_CORE_BASE_CPU_PROFILE_80286:
        return x86_core_soft_cpu_profile_has_protected_architecture(profile);
    case X86_CORE_BASE_CPU_PROFILE_AM386SXLV:
        return profile == X86_CORE_BASE_CPU_PROFILE_AM386SXLV;
    case X86_CORE_BASE_CPU_PROFILE_80386:
        return x86_core_soft_cpu_profile_has_32bit_architecture(profile);
    case X86_CORE_BASE_CPU_PROFILE_80486SX:
        return profile == X86_CORE_BASE_CPU_PROFILE_80486SX;
    case X86_CORE_BASE_CPU_PROFILE_V30:
        return profile == X86_CORE_BASE_CPU_PROFILE_V30;
    default:
        return LIB_FALSE;
    }
}

static inline lib_u8 x86_core_soft_cpu_profile_prefetch_capacity(x86_core_base_cpu_profile profile)
{
    if (profile == X86_CORE_BASE_CPU_PROFILE_8088) return 4u;
    if (profile == X86_CORE_BASE_CPU_PROFILE_V30) return 6u;
    return 15u;
}

typedef enum {
    X86_CORE_SOFT_CPU_SREG_DATA,
    X86_CORE_SOFT_CPU_SREG_STACK,
    X86_CORE_SOFT_CPU_SREG_CODE,
    X86_CORE_SOFT_CPU_SREG_LDTR,
    X86_CORE_SOFT_CPU_SREG_TR,
    X86_CORE_SOFT_CPU_SREG_GDTR,
    X86_CORE_SOFT_CPU_SREG_IDTR
} x86_core_soft_cpu_data_sreg_type;

_Static_assert(X86_CORE_SOFT_CPU_SREG_IDTR <= 7u, "segment kind must fit its storage");

typedef struct {
    /* Descriptor cache and visible selector. */
    lib_u32 base;
    lib_u32 limit;
    lib_u16 selector;
    lib_bool flagValid : 1;
    lib_u8 sregtype : 3; /* t_cpu_data_sreg_type value */
    lib_u8 dpl : 2; /* if segment is cs, this is cpl */
    lib_bool accessed : 1;
    union {
        union {
            /* Keeps the existing alias with the system descriptor type. */
            lib_u8 executable : 4;
            struct {
                lib_u8 : 4;
                lib_bool defsize : 1; /* 16-bit (0) or 32-bit (1) */
                lib_bool conform : 1;
                lib_bool readable : 1;
            } exec;
            struct {
                lib_u8 : 4;
                lib_bool big : 1;
                lib_bool expdown : 1;
                lib_bool writable : 1;
            } data;
        } seg;
        struct {
            lib_u8 type : 4;
        } sys;
    };
} x86_core_soft_cpu_data_sreg;

typedef struct {
    /* general registers */
    union {
        union {
            struct {
                lib_u8 al,ah;
            };
            lib_u16 ax;
        };
        lib_u32 eax;
    };
    union {
        union {
            struct {
                lib_u8 bl,bh;
            };
            lib_u16 bx;
        };
        lib_u32 ebx;
    };
    union {
        union {
            struct {
                lib_u8 cl,ch;
            };
            lib_u16 cx;
        };
        lib_u32 ecx;
    };
    union {
        union {
            struct {
                lib_u8 dl,dh;
            };
            lib_u16 dx;
        };
        lib_u32 edx;
    };
    union {
        lib_u16 sp;
        lib_u32 esp;
    };
    union {
        lib_u16 bp;
        lib_u32 ebp;
    };
    union {
        lib_u16 si;
        lib_u32 esi;
    };
    union {
        lib_u16 di;
        lib_u32 edi;
    };
    union {
        lib_u16 ip;
        lib_u32 eip;
    };
    union {
        lib_u16 flags;
        lib_u32 eflags;
    };
    /* segment registers */
    x86_core_soft_cpu_data_sreg es, cs, ss, ds, fs, gs;
    x86_core_soft_cpu_data_sreg ldtr, tr, gdtr, idtr;
    /* control registers */
    lib_u32 cr0, cr1, cr2, cr3, cr4;
    lib_u32 dr0, dr1, dr2, dr3, dr6, dr7;
    lib_u32 tr3, tr4, tr5, tr6, tr7;
    /* control flags */
    lib_u8 flagHalt;
} x86_core_soft_cpu_data;

typedef struct {
    x86_core_soft_cpu_data data;
} x86_core_soft_cpu_registers;

#define X86_CORE_SOFT_CPU_VCPU_PAGESIZE 0x1000

#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF 0x00000001
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF 0x00000004
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF 0x00000010
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF 0x00000040
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF 0x00000080
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF 0x00000100
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF 0x00000200
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF 0x00000400
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF 0x00000800
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPLL 0x00001000
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPLH 0x00002000
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL  0x00003000
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT    0x00004000
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF    0x00010000
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM    0x00020000
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED 0xfffc802a
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_AC    0x00040000
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_ID    0x00200000
#define X86_CORE_SOFT_CPU_VCPU_486SX_SIGNATURE 0x0000042bu
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF   0x00080000u
#define X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP   0x00100000u
#define X86_CORE_SOFT_CPU_VCPU_CR4_VME      0x00000001u

static inline lib_u32 x86_core_soft_cpu_eflags_reserved_mask(x86_core_base_cpu_profile profile)
{
    return profile == X86_CORE_BASE_CPU_PROFILE_80486SX ?
        X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED & ~(X86_CORE_SOFT_CPU_VCPU_EFLAGS_AC | X86_CORE_SOFT_CPU_VCPU_EFLAGS_ID |
            X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF | X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP) : X86_CORE_SOFT_CPU_VCPU_EFLAGS_RESERVED;
}

static inline lib_u32 x86_core_soft_cpu_eflags_normalize(
    x86_core_base_cpu_profile profile, lib_u32 flags)
{
    if (profile == X86_CORE_BASE_CPU_PROFILE_80486SX)
        flags &= ~x86_core_soft_cpu_eflags_reserved_mask(profile);
    return flags | 0x02u;
}

static inline lib_bool x86_core_soft_cpu_cr4_value_valid(
    x86_core_base_cpu_profile profile, lib_u32 value)
{
    return profile == X86_CORE_BASE_CPU_PROFILE_80486SX &&
        (value & ~X86_CORE_SOFT_CPU_VCPU_CR4_VME) == 0u;
}
#define X86_CORE_SOFT_CPU_GET_EFLAGS_CF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_PF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_AF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_ZF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_SF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_TF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_IF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_DF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_OF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_IOPLL (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPLL))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_IOPLH (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPLH))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_IOPL  ((X86_CORE_SOFT_CPU_STATE.data.eflags & X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL) >> 12)
#define X86_CORE_SOFT_CPU_GET_EFLAGS_NT    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_RF    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_VM    (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_VIF   (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIF))
#define X86_CORE_SOFT_CPU_GET_EFLAGS_VIP   (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VIP))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_CF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_PF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_AF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_ZF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_SF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_TF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_IF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_DF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_OF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_IOPLL (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPLL))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_IOPLH (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPLH))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_IOPL  (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL)
#define X86_CORE_SOFT_CPU_SET_EFLAGS_NT    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_RF    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF))
#define X86_CORE_SOFT_CPU_SET_EFLAGS_VM    (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_CF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_CF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_PF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_PF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_AF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_AF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_ZF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_ZF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_SF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_SF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_TF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_TF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_IF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_DF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_DF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_OF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_OF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_IOPLL (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPLL))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_IOPLH (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPLH))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_IOPL  (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_IOPL)
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_NT    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_NT))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_RF    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_RF))
#define X86_CORE_SOFT_CPU_CLR_EFLAGS_VM    (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.eflags, X86_CORE_SOFT_CPU_VCPU_EFLAGS_VM))


#define X86_CORE_SOFT_CPU_GET_CR0_PE (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_PE))
#define X86_CORE_SOFT_CPU_GET_CR0_PG (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_PG))
#define X86_CORE_SOFT_CPU_SET_CR0_TS (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_TS))

#define X86_CORE_SOFT_CPU_MAKE_PAGE_FAULT_ERROR_CODE(p, wr, us) ((p) | ((wr) << 1) | ((us) << 2))


#define X86_CORE_SOFT_CPU_VCPU_PGENTRY_D     0x00000040 /* dirty */
#define X86_CORE_SOFT_CPU_VCPU_PGENTRY_A     0x00000020 /* accessed */
#define X86_CORE_SOFT_CPU_VCPU_PGENTRY_US    0x00000004 /* user/supervisor */
#define X86_CORE_SOFT_CPU_VCPU_PGENTRY_RW    0x00000002 /* writable */
#define X86_CORE_SOFT_CPU_VCPU_PGENTRY_P     0x00000001 /* present */
#define X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_P(pge)      (X86_CORE_SOFT_CPU_BIT_IS_SET((pge), X86_CORE_SOFT_CPU_VCPU_PGENTRY_P))
#define X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_RW(pge)     (X86_CORE_SOFT_CPU_BIT_IS_SET((pge), X86_CORE_SOFT_CPU_VCPU_PGENTRY_RW))
#define X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_US(pge)     (X86_CORE_SOFT_CPU_BIT_IS_SET((pge), X86_CORE_SOFT_CPU_VCPU_PGENTRY_US))
#define X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_A(pge)      (X86_CORE_SOFT_CPU_BIT_IS_SET((pge), X86_CORE_SOFT_CPU_VCPU_PGENTRY_A))
#define X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_D(pge)      (X86_CORE_SOFT_CPU_BIT_IS_SET((pge), X86_CORE_SOFT_CPU_VCPU_PGENTRY_D))
#define X86_CORE_SOFT_CPU_SET_PAGE_ENTRY_A(pge)      (X86_CORE_SOFT_CPU_BIT_SET((pge), X86_CORE_SOFT_CPU_VCPU_PGENTRY_A))
#define X86_CORE_SOFT_CPU_SET_PAGE_ENTRY_D(pge)      (X86_CORE_SOFT_CPU_BIT_SET((pge), X86_CORE_SOFT_CPU_VCPU_PGENTRY_D))
#define X86_CORE_SOFT_CPU_IS_PAGE_ENTRY_PRESENT(pge)  X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_P(pge)
#define X86_CORE_SOFT_CPU_IS_PAGE_ENTRY_WRITABLE(pge) X86_CORE_SOFT_CPU_GET_PAGE_ENTRY_RW(pge)
#define X86_CORE_SOFT_CPU_GET_PAGE_SIZE              X86_CORE_SOFT_CPU_VCPU_PAGESIZE

#define X86_CORE_SOFT_CPU_VCPU_SELECTOR_RPL 0x0003 /* requestor's privilege level */
#define X86_CORE_SOFT_CPU_VCPU_SELECTOR_TI  0x0004 /* table indicator */
#define X86_CORE_SOFT_CPU_VCPU_SELECTOR_IDX 0xfff8 /* index */
#define X86_CORE_SOFT_CPU_GET_SELECTOR_RPL(selector)    (((selector) & X86_CORE_SOFT_CPU_VCPU_SELECTOR_RPL) >> 0)
#define X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector)     (X86_CORE_SOFT_CPU_BIT_IS_SET((selector), X86_CORE_SOFT_CPU_VCPU_SELECTOR_TI))
#define X86_CORE_SOFT_CPU_GET_SELECTOR_INDEX(selector)  (((selector) & X86_CORE_SOFT_CPU_VCPU_SELECTOR_IDX) >> 3)
#define X86_CORE_SOFT_CPU_GET_SELECTOR_OFFSET(selector) (((selector) & X86_CORE_SOFT_CPU_VCPU_SELECTOR_IDX) >> 0)
#define X86_CORE_SOFT_CPU_IS_SELECTOR_NULL(selector)     (!X86_CORE_SOFT_CPU_GET_SELECTOR_TI(selector) && !X86_CORE_SOFT_CPU_GET_SELECTOR_INDEX(selector))

/* DESCRIPTOR DEFITION I: General Part */
#define X86_CORE_SOFT_CPU_VCPU_DESC_TYPE 0x00000f0000000000 /* descriptor type */
#define X86_CORE_SOFT_CPU_VCPU_DESC_S    0x0000100000000000 /* system segment (0) or user segment (1) */
#define X86_CORE_SOFT_CPU_VCPU_DESC_DPL  0x0000600000000000 /* descriptor previlege level */
#define X86_CORE_SOFT_CPU_VCPU_DESC_P    0x0000800000000000 /* descriptor presence */

/* descriptor type */
#define X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) (((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_TYPE) >> 40)
/* system segment (0) or user segment (1) */
#define X86_CORE_SOFT_CPU_GET_DESC_S(descriptor)    (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_S))
/* descriptor previlege level */
#define X86_CORE_SOFT_CPU_GET_DESC_DPL(descriptor)  (((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_DPL) >> 45)
/* descriptor presence */
#define X86_CORE_SOFT_CPU_GET_DESC_P(descriptor)    (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_P))

#define X86_CORE_SOFT_CPU_IS_DESC_USER(descriptor)    (X86_CORE_SOFT_CPU_GET_DESC_S(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor)     (!X86_CORE_SOFT_CPU_GET_DESC_S(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_PRESENT(descriptor) (X86_CORE_SOFT_CPU_GET_DESC_P(descriptor))

/* DESCRIPTOR DEFINITION II: System Gate Part */
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_0 0x0000010000000000
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_1 0x0000020000000000
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_2 0x0000040000000000
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_3 0x0000080000000000

#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_E  X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_3 /* 32-bit sys desc */
#define X86_CORE_SOFT_CPU_VCPU_DESC_GATE_TYPE_E X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_E /* 32-bit gate */
#define X86_CORE_SOFT_CPU_VCPU_DESC_TSS_TYPE_B  X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_1  /* busy tss */
#define X86_CORE_SOFT_CPU_VCPU_DESC_TSS_TYPE_E  X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_E /* 32-bit tss */
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_AVL  0x01
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_LDT         0x02
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY 0x03
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_CALLGATE_16 0x04
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TASKGATE    0x05
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_16  0x06
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_16 0x07
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_AVL  0x09
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY 0x0b
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_CALLGATE_32 0x0c
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_32  0x0e
#define X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_32 0x0f

#define X86_CORE_SOFT_CPU_GET_DESC_SYS_TYPE_E(descriptor)   (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_TSS_TYPE_E))
#define X86_CORE_SOFT_CPU_GET_DESC_TSS_TYPE_B(descriptor)   (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_TSS_TYPE_B))
#define X86_CORE_SOFT_CPU_SET_DESC_TSS_TYPE_B(descriptor)   (X86_CORE_SOFT_CPU_BIT_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_TSS_TYPE_B))
#define X86_CORE_SOFT_CPU_CLR_DESC_TSS_TYPE_B(descriptor)   (X86_CORE_SOFT_CPU_BIT_CLEAR((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_TSS_TYPE_B))

#define X86_CORE_SOFT_CPU_IS_DESC_SYS32(descriptor)      (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_SYS_TYPE_E(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_LDT(descriptor)        (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_LDT))
#define X86_CORE_SOFT_CPU_IS_DESC_TASK_GATE(descriptor)   (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TASKGATE))
#define X86_CORE_SOFT_CPU_IS_DESC_TSS(descriptor)        (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && ((X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) & 0x05) == 0x01))
#define X86_CORE_SOFT_CPU_IS_DESC_TSS_AVL(descriptor)     (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && ((X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) & 0x07) == 0x01))
#define X86_CORE_SOFT_CPU_IS_DESC_TSS_BUSY(descriptor)    (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && ((X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) & 0x07) == 0x03))
#define X86_CORE_SOFT_CPU_SET_DESC_TSS_BUSY(descriptor)   (X86_CORE_SOFT_CPU_SET_DESC_TSS_TYPE_B(descriptor))
#define X86_CORE_SOFT_CPU_CLR_DESC_TSS_BUSY(descriptor)   (X86_CORE_SOFT_CPU_CLR_DESC_TSS_TYPE_B(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_TSS32(descriptor)      (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && ((X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) & 0x0d) == 0x09))
#define X86_CORE_SOFT_CPU_IS_DESC_TSS16AVL(descriptor)   (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_AVL))
#define X86_CORE_SOFT_CPU_IS_DESC_TSS16BUSY(descriptor)  (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_16_BUSY))
#define X86_CORE_SOFT_CPU_IS_DESC_TSS32AVL(descriptor)   (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_AVL))
#define X86_CORE_SOFT_CPU_IS_DESC_TSS32BUSY(descriptor)  (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TSS_32_BUSY))
#define X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE(descriptor)   (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && ((X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) & 0x07) == 0x04))
#define X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE16(descriptor) (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_CALLGATE_16))
#define X86_CORE_SOFT_CPU_IS_DESC_CALL_GATE32(descriptor) (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_CALLGATE_32))
#define X86_CORE_SOFT_CPU_IS_DESC_INT_GATE(descriptor)    (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && ((X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) & 0x07) == 0x06))
#define X86_CORE_SOFT_CPU_IS_DESC_INT_GATE16(descriptor)  (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_16))
#define X86_CORE_SOFT_CPU_IS_DESC_INT_GATE32(descriptor)  (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_INTGATE_32))
#define X86_CORE_SOFT_CPU_IS_DESC_TRAP_GATE(descriptor)   (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && ((X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) & 0x07) == 0x07))
#define X86_CORE_SOFT_CPU_IS_DESC_TRAP_GATE16(descriptor) (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_16))
#define X86_CORE_SOFT_CPU_IS_DESC_TRAP_GATE32(descriptor) (X86_CORE_SOFT_CPU_IS_DESC_SYS(descriptor) && (X86_CORE_SOFT_CPU_GET_DESC_TYPE(descriptor) == X86_CORE_SOFT_CPU_VCPU_DESC_SYS_TYPE_TRAPGATE_32))

/* DESCRIPTOR DEFINITION II: Segment Part */
#define X86_CORE_SOFT_CPU_VCPU_DESC_SEG_LIMIT_0  0x000000000000ffff
#define X86_CORE_SOFT_CPU_VCPU_DESC_SEG_LIMIT_1  0x000f000000000000
#define X86_CORE_SOFT_CPU_VCPU_DESC_SEG_BASE_0   0x000000ffffff0000
#define X86_CORE_SOFT_CPU_VCPU_DESC_SEG_BASE_1   0xff00000000000000
#define X86_CORE_SOFT_CPU_VCPU_DESC_SEG_G        0x0080000000000000 /* granularity */
#define X86_CORE_SOFT_CPU_VCPU_DESC_USER_AVL     0x0010000000000000 /* available for programmers */
#define X86_CORE_SOFT_CPU_VCPU_DESC_USER_TYPE_A  0x0000010000000000 /* descriptor type: accessed (code/data) */
#define X86_CORE_SOFT_CPU_VCPU_DESC_DATA_TYPE_W  0x0000020000000000 /* descriptor type: writable    (data) */
#define X86_CORE_SOFT_CPU_VCPU_DESC_DATA_TYPE_E  0x0000040000000000 /* descriptor type: expand-down (data) */
#define X86_CORE_SOFT_CPU_VCPU_DESC_CODE_TYPE_R  0x0000020000000000 /* descriptor type: readable    (code) */
#define X86_CORE_SOFT_CPU_VCPU_DESC_CODE_TYPE_C  0x0000040000000000 /* descriptor type: conforming  (code) */
#define X86_CORE_SOFT_CPU_VCPU_DESC_USER_TYPE_CD 0x0000080000000000 /* descriptor type: executable */
#define X86_CORE_SOFT_CPU_VCPU_DESC_DATA_B       0x0040000000000000 /* big segment (data) */
#define X86_CORE_SOFT_CPU_VCPU_DESC_CODE_D       0x0040000000000000 /* default size (code) */

/* segment limit */
#define X86_CORE_SOFT_CPU_GET_DESC_SEG_LIMIT(descriptor) \
    ((((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_SEG_LIMIT_0) >> 0) | (((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_SEG_LIMIT_1) >> 32))
/* segment base */
#define X86_CORE_SOFT_CPU_GET_DESC_SEG_BASE(descriptor) \
    ((((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_SEG_BASE_0) >> 16) | (((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_SEG_BASE_1) >> 32))
/* segment granularity */
#define X86_CORE_SOFT_CPU_GET_DESC_SEG_G(descriptor)        (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_SEG_G))

#define X86_CORE_SOFT_CPU_GET_DESC_USER_AVL(descriptor)     (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_USER_AVL))
#define X86_CORE_SOFT_CPU_GET_DESC_USER_TYPE_A(descriptor)  (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_USER_TYPE_A))
#define X86_CORE_SOFT_CPU_SET_DESC_USER_TYPE_A(descriptor)  (X86_CORE_SOFT_CPU_BIT_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_USER_TYPE_A))
#define X86_CORE_SOFT_CPU_GET_DESC_DATA_TYPE_W(descriptor)  (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_DATA_TYPE_W))
#define X86_CORE_SOFT_CPU_GET_DESC_DATA_TYPE_E(descriptor)  (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_DATA_TYPE_E))
#define X86_CORE_SOFT_CPU_GET_DESC_CODE_TYPE_R(descriptor)  (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_CODE_TYPE_R))
#define X86_CORE_SOFT_CPU_GET_DESC_CODE_TYPE_C(descriptor)  (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_CODE_TYPE_C))
#define X86_CORE_SOFT_CPU_GET_DESC_USER_TYPE_CD(descriptor) (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_USER_TYPE_CD))
#define X86_CORE_SOFT_CPU_GET_DESC_DATA_B(descriptor)       (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_DATA_B))
#define X86_CORE_SOFT_CPU_GET_DESC_CODE_D(descriptor)       (X86_CORE_SOFT_CPU_BIT_IS_SET((descriptor), X86_CORE_SOFT_CPU_VCPU_DESC_CODE_D))

#define X86_CORE_SOFT_CPU_IS_DESC_SEG_GRANULAR_LARGE(descriptor)  (X86_CORE_SOFT_CPU_GET_DESC_SEG_G(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_USER_ACCESSED(descriptor)      (X86_CORE_SOFT_CPU_IS_DESC_USER(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_USER_TYPE_A(descriptor))
#define X86_CORE_SOFT_CPU_SET_DESC_USER_ACCESSED(descriptor)     (X86_CORE_SOFT_CPU_SET_DESC_USER_TYPE_A(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_USER_EXECUTABLE(descriptor)    (X86_CORE_SOFT_CPU_IS_DESC_USER(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_USER_TYPE_CD(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor)              (X86_CORE_SOFT_CPU_IS_DESC_USER(descriptor) && X86_CORE_SOFT_CPU_IS_DESC_USER_EXECUTABLE(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_DATA(descriptor)              (X86_CORE_SOFT_CPU_IS_DESC_USER(descriptor) && !X86_CORE_SOFT_CPU_IS_DESC_USER_EXECUTABLE(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_DATA_WRITABLE(descriptor)      (X86_CORE_SOFT_CPU_IS_DESC_DATA(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_DATA_TYPE_W(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_DATA_EXP_DOWN(descriptor)       (X86_CORE_SOFT_CPU_IS_DESC_DATA(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_DATA_TYPE_E(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_CODE_READABLE(descriptor)      (X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_CODE_TYPE_R(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_CODE_CONFORM(descriptor)       (X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_CODE_TYPE_C(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_CODE_NON_CONFORM(descriptor)    (X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor) && !X86_CORE_SOFT_CPU_GET_DESC_CODE_TYPE_C(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_DATA_BIG(descriptor)           (X86_CORE_SOFT_CPU_IS_DESC_DATA(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_DATA_B(descriptor))
#define X86_CORE_SOFT_CPU_IS_DESC_CODE32(descriptor)            (X86_CORE_SOFT_CPU_IS_DESC_CODE(descriptor) && X86_CORE_SOFT_CPU_GET_DESC_CODE_D(descriptor))

#define X86_CORE_SOFT_CPU_MAKE_DESC_SEG(base, limit, type, s, dpl, p, avl, db, g) \
    (((lib_u64)((base)  & 0xff000000) << 32) | \
     ((lib_u64)((g)     & 0x00000001) << 55) | \
     ((lib_u64)((db)    & 0x00000001) << 54) | \
     ((lib_u64)((avl)   & 0x00000001) << 52) | \
     ((lib_u64)((limit) & 0x000f0000) << 32) | \
     ((lib_u64)((p)     & 0x00000001) << 47) | \
     ((lib_u64)((dpl)   & 0x00000003) << 45) | \
     ((lib_u64)((s)     & 0x00000001) << 44) | \
     ((lib_u64)((type)  & 0x0000000f) << 40) | \
     ((lib_u64)((base)  & 0x00ffffff) << 16) | \
     ((lib_u64)((limit) & 0x0000ffff) << 0))

/* DESCRIPTOR DEFINITION III: System Part */
#define X86_CORE_SOFT_CPU_VCPU_DESC_GATE_SELECTOR 0x00000000ffff0000
#define X86_CORE_SOFT_CPU_VCPU_DESC_GATE_OFFSET_0 0x000000000000ffff
#define X86_CORE_SOFT_CPU_VCPU_DESC_GATE_OFFSET_1 0xffff000000000000 /* offset of call/int/trap gate */
#define X86_CORE_SOFT_CPU_VCPU_DESC_CALL_COUNT    0x0000001f00000000 /* parameter count of call gate */

#define X86_CORE_SOFT_CPU_GET_DESC_GATE_SELECTOR(descriptor) (((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_GATE_SELECTOR) >> 16)
#define X86_CORE_SOFT_CPU_GET_DESC_GATE_OFFSET(descriptor) \
    (((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_GATE_OFFSET_0) | (((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_GATE_OFFSET_1) >> 32))
#define X86_CORE_SOFT_CPU_GET_DESC_CALL_COUNT(descriptor)    (((descriptor) & X86_CORE_SOFT_CPU_VCPU_DESC_CALL_COUNT) >> 32)

#define X86_CORE_SOFT_CPU_GET_CR0_PE (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_PE))
#define X86_CORE_SOFT_CPU_GET_CR0_MP (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_MP))
#define X86_CORE_SOFT_CPU_GET_CR0_EM (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_EM))
#define X86_CORE_SOFT_CPU_GET_CR0_TS (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_TS))
#define X86_CORE_SOFT_CPU_GET_CR0_ET (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_ET))
#define X86_CORE_SOFT_CPU_GET_CR0_PG (X86_CORE_SOFT_CPU_BIT_IS_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_PG))
#define X86_CORE_SOFT_CPU_SET_CR0_TS (X86_CORE_SOFT_CPU_BIT_SET(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_TS))
#define X86_CORE_SOFT_CPU_CLR_CR0_TS (X86_CORE_SOFT_CPU_BIT_CLEAR(X86_CORE_SOFT_CPU_STATE.data.cr0, X86_CORE_BASE_VCPU_CR0_TS))

#define X86_CORE_SOFT_CPU_VCPU_CR3_BASE   0xfffff000
#define X86_CORE_SOFT_CPU_VCPU_CR3_PWT    0x00000008u
#define X86_CORE_SOFT_CPU_VCPU_CR3_PCD    0x00000010u

#define X86_CORE_SOFT_CPU_IS_PAGING (X86_CORE_SOFT_CPU_GET_CR0_PE && X86_CORE_SOFT_CPU_GET_CR0_PG)
#define X86_CORE_SOFT_CPU_IS_PROTECTED (X86_CORE_SOFT_CPU_GET_CR0_PE && !X86_CORE_SOFT_CPU_GET_EFLAGS_VM)
#define X86_CORE_SOFT_CPU_GET_CPL  (X86_CORE_SOFT_CPU_GET_CR0_PE ? (X86_CORE_SOFT_CPU_GET_EFLAGS_VM ? 3 : X86_CORE_SOFT_CPU_STATE.data.cs.dpl) : 0)
#define X86_CORE_SOFT_CPU_MAKE_CPL(cpl) (X86_CORE_SOFT_CPU_STATE.data.cs.dpl = (cpl))

#ifdef __cplusplus
}/*_EOCD_*/
#endif

#endif
