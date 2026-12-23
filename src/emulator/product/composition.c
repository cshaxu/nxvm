#include "kvm/base/publisher_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/file_interface.h"
#include "emulator/product/composition_interface.h"

typedef struct emulator_product {
    kvm_publisher publisher;
    emulator_product_machine machine;
    emulator_machine *emulator_machine;
    emulator_session *session;
} emulator_product;

static emulator_session_machine_state emulator_product_machine_state(
    const emulator_product *product, emulator_machine_state state)
{
    if (product->machine.map_state != LIB_NULL)
        return product->machine.map_state(product->machine.state_context, state);
    switch (state) {
    case EMULATOR_MACHINE_RUNNING: return EMULATOR_SESSION_MACHINE_RUNNING;
    case EMULATOR_MACHINE_PAUSED: return EMULATOR_SESSION_MACHINE_PAUSED;
    case EMULATOR_MACHINE_RESET_COMPLETED:
        return EMULATOR_SESSION_MACHINE_RESET_COMPLETED;
    case EMULATOR_MACHINE_ERROR: return EMULATOR_SESSION_MACHINE_ERROR;
    default: return EMULATOR_SESSION_MACHINE_STOPPED;
    }
}

static void emulator_product_machine_state_completed(void *context,
    emulator_machine_state state, lib_u32 run_generation)
{
    emulator_product *product = context;

    (void)emulator_session_enqueue_runtime_completed(product->session,
        emulator_product_machine_state(product, state), run_generation);
}

static void emulator_product_machine_frame_published(void *context, lib_u32 sequence,
    lib_bool graphics, lib_u32 run_generation)
{
    emulator_product *product = context;
    (void)sequence;
    (void)graphics;

    (void)emulator_session_enqueue_frame_completed(product->session, run_generation);
}

static lib_status emulator_product_create(const emulator_product_machine *machine,
    emulator_product **out_product)
{
    emulator_product *product;

    *out_product = LIB_NULL;
    product = lib_allocate_zero(1u, sizeof(*product));
    if (product == LIB_NULL) return LIB_STATUS_NO_MEMORY;
    lib_status status = kvm_publisher_initialize(&product->publisher);
    if (status != LIB_STATUS_OK) {
        lib_release(product);
        return status;
    }
    product->machine = *machine;
    *out_product = product;
    return LIB_STATUS_OK;
}

static lib_status emulator_product_destroy(emulator_product *product)
{
    lib_status shutdown_status;
    lib_status session_status;

    shutdown_status = emulator_machine_shutdown(product->emulator_machine);
    if (shutdown_status != LIB_STATUS_OK)
        return shutdown_status;
    session_status = emulator_session_destroy(product->session);
    product->session = LIB_NULL;
    shutdown_status = product->machine.bind(product->machine.machine, LIB_NULL);
    if (shutdown_status != LIB_STATUS_OK)
        return shutdown_status;
    shutdown_status = emulator_machine_destroy(product->emulator_machine);
    if (shutdown_status != LIB_STATUS_OK)
        return shutdown_status;
    product->emulator_machine = LIB_NULL;
    shutdown_status = product->machine.destroy(product->machine.machine);
    if (shutdown_status != LIB_STATUS_OK)
        return shutdown_status;
    kvm_publisher_dispose(&product->publisher);
    lib_release(product);
    return session_status;
}

static lib_status emulator_product_compose_machine(emulator_product *product)
{
    emulator_machine *emulator_machine;
    lib_status status = emulator_machine_create(&product->machine.driver,
        kvm_publisher_output(&product->publisher), &emulator_machine);
    if (status != LIB_STATUS_OK) return status;
    status = product->machine.bind(product->machine.machine, emulator_machine);
    if (status != LIB_STATUS_OK) {
        lib_status cleanup_status = emulator_machine_destroy(emulator_machine);

        if (cleanup_status != LIB_STATUS_OK) {
            product->emulator_machine = emulator_machine;
            return cleanup_status;
        }
        return status;
    }
    product->emulator_machine = emulator_machine;
    return LIB_STATUS_OK;
}

static lib_status emulator_product_compose_session(emulator_product *product,
    emulator_session_options *options)
{
    emulator_machine *machine = product->emulator_machine;
    emulator_machine_state state = emulator_machine_state_get(machine);
    if (state != EMULATOR_MACHINE_STOPPED) return LIB_STATUS_INVALID_STATE;
    options->machine = machine;
    options->initial_state = emulator_product_machine_state(product, state);
    options->presentation.publisher = &product->publisher;
    lib_status status = emulator_session_create(options, &product->session);
    if (status != LIB_STATUS_OK) return status;
    emulator_machine_set_state_sink(machine, emulator_product_machine_state_completed, product);
    emulator_machine_set_frame_sink(machine, emulator_product_machine_frame_published, product);
    return LIB_STATUS_OK;
}

lib_i32 emulator_product_run(const emulator_product_definition *definition)
{
    emulator_product *product = LIB_NULL;
    emulator_session_options session_options = {0};
    lib_status status;
    lib_status destroy_status;

    if (definition == LIB_NULL || definition->banner == LIB_NULL ||
        definition->build_timestamp == LIB_NULL ||
        definition->machine.machine == LIB_NULL ||
        definition->machine.bind == LIB_NULL ||
        definition->machine.destroy == LIB_NULL ||
        definition->configure == LIB_NULL)
        return 1;
    lib_c_printf("%s\n\nBuilt on %s\n\n", definition->banner, definition->build_timestamp);
    status = emulator_product_create(&definition->machine, &product);
    if (status == LIB_STATUS_OK) status = emulator_product_compose_machine(product);
    if (status == LIB_STATUS_OK)
        status = definition->configure(definition->context,
            product->emulator_machine, &session_options);
    if (status == LIB_STATUS_OK)
        status = emulator_product_compose_session(product, &session_options);
    if (status == LIB_STATUS_OK && !emulator_session_run(product->session))
        status = LIB_STATUS_INTERNAL_ERROR;
    if (product != LIB_NULL)
        destroy_status = emulator_product_destroy(product);
    else
        destroy_status = definition->machine.destroy(definition->machine.machine);
    return status != LIB_STATUS_OK || destroy_status != LIB_STATUS_OK;
}
