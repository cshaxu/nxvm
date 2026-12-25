#ifndef X86_CORE_SOFT_CPU_TRACE_H
#define X86_CORE_SOFT_CPU_TRACE_H

/*
 * The decoder's exception-flow notation is local to the CPU implementation.
 * CPU_TRACE_ERROR and CPU_TRACE_SET_ERROR are supplied by its execution unit.
 */
#define X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(call) \
    do { (call); if (X86_CORE_SOFT_CPU_TRACE_ERROR) { return; } } while (0)
#define X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(call) \
    do { (call); if (X86_CORE_SOFT_CPU_TRACE_ERROR) { return 0; } } while (0)
#define X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN(X86_CORE_SOFT_CPU_TRACE_SET_ERROR)
#define X86_CORE_SOFT_CPU_TRACE_IMPOSSIBLE_RETURN_ZERO \
    X86_CORE_SOFT_CPU_TRACE_CHECK_RETURN_ZERO(X86_CORE_SOFT_CPU_TRACE_SET_ERROR)

#endif
