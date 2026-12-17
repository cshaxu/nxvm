#ifndef TEST_MYDESKPRO386_D4_PLATFORM_H
#define TEST_MYDESKPRO386_D4_PLATFORM_H

#include "app-mydeskpro386/d4_platform_interface.h"
#include "x86-nxvm/board-base/machine_board_interface.h"

/* Board-only fixtures leave memory configuration to each test. */
typedef struct model40_d4_construction {
    const mydeskpro386_d4_platform_config *config;
    mydeskpro386_d4_platform *candidate;
} model40_d4_construction;

static lib_status model40_d4_factory(const x86_nxvm_board_profile_services *services,
    void *context, x86_nxvm_board_profile_binding *out_binding)
{
    model40_d4_construction *construction = context;
    lib_status status = mydeskpro386_d4_platform_create(services->core, services->pit,
        services->auxiliary_pit, construction->config, services->speaker,
        services->speaker_context, &construction->candidate);

    if (status == LIB_STATUS_OK)
        *out_binding = mydeskpro386_d4_platform_binding(construction->candidate);
    return status;
}

static lib_status mydeskpro386_d4_platform_attach(x86_nxvm_board_state *board,
    const mydeskpro386_d4_platform_config *config,
    mydeskpro386_d4_platform **out_platform)
{
    model40_d4_construction construction = {config, LIB_NULL};
    lib_status status;

    if (out_platform == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_platform = LIB_NULL;
    status = x86_nxvm_board_construct_profile(board, model40_d4_factory, &construction);
    if (status == LIB_STATUS_OK) *out_platform = construction.candidate;
    return status;
}

#endif
