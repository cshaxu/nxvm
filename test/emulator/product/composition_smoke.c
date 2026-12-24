#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "kvm/base/publisher_interface.h"
#include "emulator/product/composition_interface.h"

struct emulator_product_test_fixture_machine { emulator_machine *bound; lib_bool live; };
struct emulator_machine { lib_bool live; };
struct emulator_session { lib_bool live; };

typedef enum emulator_product_test_composition_failure {
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_PUBLISHER,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_EMULATOR_MACHINE_CREATE,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_UNBIND,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_CONFIGURE,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_CREATE,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_RUN
} emulator_product_test_composition_failure;

typedef struct emulator_product_test_composition_fixture {
    emulator_product_test_composition_failure failure;
    struct emulator_product_test_fixture_machine machine;
    struct emulator_machine emulator_machine;
    kvm_base_publisher *publisher;
    void *state_context;
    struct emulator_session session;
    lib_u32 machine_destroy_count;
    lib_u32 emulator_machine_destroy_count;
    lib_u32 session_destroy_count;
    lib_u32 teardown_sequence;
    lib_u32 unbind_attempt_count;
    lib_u32 unbind_sequence;
    lib_u32 emulator_machine_destroy_sequence;
    lib_u32 unconfigure_count;
    lib_u32 shutdown_count;
    lib_status shutdown_status;
    lib_status session_destroy_status;
    lib_status machine_destroy_status;
    emulator_machine_state initial_state;
    lib_u32 mapped;
} emulator_product_test_composition_fixture;

static emulator_product_test_composition_fixture emulator_product_test_fixture;
lib_status kvm_base_publisher_initialize(kvm_base_publisher *publisher)
{
    lib_test_assert(publisher != LIB_NULL && emulator_product_test_fixture.publisher == LIB_NULL);
    if (emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_PUBLISHER) return LIB_STATUS_NO_MEMORY;
    emulator_product_test_fixture.publisher = publisher;
    return LIB_STATUS_OK;
}

void kvm_base_publisher_dispose(kvm_base_publisher *publisher)
{
    lib_test_assert(publisher == emulator_product_test_fixture.publisher &&
        !emulator_product_test_fixture.emulator_machine.live);
    emulator_product_test_fixture.publisher = LIB_NULL;
}

kvm_types_frame_output kvm_base_publisher_output(kvm_base_publisher *publisher)
{
    lib_test_assert(publisher == emulator_product_test_fixture.publisher);
    return (kvm_types_frame_output){ .context = publisher };
}

static char emulator_product_test_opening[256];

int emulator_product_test_composition_smoke_printf(const char *format, ...)
{
    lib_c_va_list arguments;
    int result;

    lib_c_va_start(arguments, format);
    result = lib_c_vsnprintf(emulator_product_test_opening, sizeof(emulator_product_test_opening), format, arguments);
    lib_c_va_end(arguments);
    return result;
}

static void emulator_product_test_composition_fixture_reset(emulator_product_test_composition_failure failure)
{
    lib_memory_set(&emulator_product_test_fixture, 0, sizeof(emulator_product_test_fixture));
    emulator_product_test_fixture.failure = failure;
    emulator_product_test_fixture.shutdown_status = LIB_STATUS_OK;
    emulator_product_test_fixture.session_destroy_status = LIB_STATUS_OK;
    emulator_product_test_fixture.machine_destroy_status = LIB_STATUS_OK;
    emulator_product_test_fixture.initial_state = EMULATOR_MACHINE_STOPPED;
    emulator_product_test_fixture.machine.live = LIB_TRUE;
}

static lib_i32 emulator_product_test_composition_fixture_clean(void)
{
    return emulator_product_test_fixture.publisher == LIB_NULL && !emulator_product_test_fixture.machine.live && !emulator_product_test_fixture.emulator_machine.live &&
        !emulator_product_test_fixture.session.live &&
        emulator_product_test_fixture.machine.bound == LIB_NULL;
}

static lib_status emulator_product_test_destroy(void *opaque)
{
    struct emulator_product_test_fixture_machine *machine = opaque;
    if (machine == LIB_NULL) return LIB_STATUS_OK;
    ++emulator_product_test_fixture.machine_destroy_count;
    machine->bound = LIB_NULL;
    machine->live = LIB_FALSE;
    return LIB_STATUS_OK;
}

static lib_status emulator_product_test_bind(void *opaque, emulator_machine *emulator)
{
    struct emulator_product_test_fixture_machine *machine = opaque;
    if (machine == LIB_NULL || !machine->live) return LIB_STATUS_INVALID_STATE;
    if (emulator != LIB_NULL && emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND)
        return LIB_STATUS_INVALID_STATE;
    if (emulator == LIB_NULL) {
        ++emulator_product_test_fixture.unbind_attempt_count;
        if (emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_UNBIND)
            return LIB_STATUS_IO_ERROR;
        emulator_product_test_fixture.unbind_sequence = ++emulator_product_test_fixture.teardown_sequence;
    }
    machine->bound = emulator;
    return LIB_STATUS_OK;
}

static emulator_session_machine_state emulator_product_test_map_state(void *context, emulator_machine_state state)
{
    lib_test_assert(context == &emulator_product_test_fixture && emulator_product_test_fixture.machine.bound);
    ++emulator_product_test_fixture.mapped;
    if (state == EMULATOR_MACHINE_STOPPED) return EMULATOR_SESSION_MACHINE_STOPPED;
    lib_test_assert(state == EMULATOR_MACHINE_PAUSED);
    /* A distinct result proves the product mapping reaches Session. */
    return EMULATOR_SESSION_MACHINE_RESET_COMPLETED;
}

static const emulator_product_machine emulator_product_test_composition_machine = {
    .machine = &emulator_product_test_fixture.machine, .bind = emulator_product_test_bind, .destroy = emulator_product_test_destroy,
    .map_state = emulator_product_test_map_state, .state_context = &emulator_product_test_fixture
};

lib_status emulator_machine_create(const emulator_machine_driver *driver,
    kvm_types_frame_output output, emulator_machine **out_machine)
{
    lib_test_assert(output.context != LIB_NULL && output.context == emulator_product_test_fixture.publisher);
    if (out_machine == LIB_NULL || driver == LIB_NULL || emulator_product_test_fixture.emulator_machine.live ||
        emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_EMULATOR_MACHINE_CREATE)
        return LIB_STATUS_INVALID_ARGUMENT;
    emulator_product_test_fixture.emulator_machine.live = LIB_TRUE;
    *out_machine = &emulator_product_test_fixture.emulator_machine;
    return LIB_STATUS_OK;
}

lib_status emulator_machine_shutdown(emulator_machine *machine)
{
    (void)machine;
    ++emulator_product_test_fixture.shutdown_count;
    return emulator_product_test_fixture.shutdown_status;
}

lib_status emulator_machine_destroy(emulator_machine *machine)
{
    if (machine == LIB_NULL) return LIB_STATUS_OK;
    if (emulator_product_test_fixture.session.live) return LIB_STATUS_INTERNAL_ERROR;
    emulator_product_test_fixture.emulator_machine_destroy_sequence = ++emulator_product_test_fixture.teardown_sequence;
    ++emulator_product_test_fixture.emulator_machine_destroy_count;
    if (emulator_product_test_fixture.machine_destroy_status != LIB_STATUS_OK)
        return emulator_product_test_fixture.machine_destroy_status;
    machine->live = LIB_FALSE;
    return LIB_STATUS_OK;
}

void emulator_machine_set_state_sink(emulator_machine *machine,
    emulator_machine_state_sink sink, void *context)
{
    lib_test_assert(machine == emulator_product_test_fixture.machine.bound);
    emulator_product_test_fixture.state_context = context;
    sink(context, EMULATOR_MACHINE_PAUSED, 17u);
}

void emulator_machine_set_frame_sink(emulator_machine *machine,
    emulator_machine_frame_sink sink, void *context)
{
    lib_test_assert(machine == emulator_product_test_fixture.machine.bound);
    sink(context, 1u, LIB_TRUE, 17u);
}

emulator_machine_state emulator_machine_state_get(const emulator_machine *machine)
{ (void)machine; return emulator_product_test_fixture.initial_state; }

lib_u32 emulator_machine_run_generation(const emulator_machine *machine)
{ (void)machine; return 0u; }

lib_status emulator_session_create(const emulator_session_options *options,
    emulator_session **out_session)
{
    if (out_session == LIB_NULL || options == LIB_NULL || emulator_product_test_fixture.session.live ||
        emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_CREATE)
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_test_assert(options->presentation.publisher == emulator_product_test_fixture.publisher);
    lib_test_assert(options->machine == emulator_product_test_fixture.machine.bound);
    lib_test_assert(options->initial_state == EMULATOR_SESSION_MACHINE_STOPPED);
    emulator_product_test_fixture.session.live = LIB_TRUE;
    *out_session = &emulator_product_test_fixture.session;
    return LIB_STATUS_OK;
}

lib_status emulator_session_destroy(emulator_session *session)
{
    if (session == LIB_NULL) return LIB_STATUS_OK;
    ++emulator_product_test_fixture.session_destroy_count;
    session->live = LIB_FALSE;
    return emulator_product_test_fixture.session_destroy_status;
}

lib_bool emulator_session_enqueue_runtime_completed(emulator_session *session,
    emulator_session_machine_state state, lib_u32 generation)
{
    lib_test_assert(session == &emulator_product_test_fixture.session && session->live);
    lib_test_assert(state == EMULATOR_SESSION_MACHINE_RESET_COMPLETED && generation == 17u);
    return LIB_TRUE;
}

lib_bool emulator_session_enqueue_frame_completed(emulator_session *session,
    lib_u32 generation)
{
    lib_test_assert(session == &emulator_product_test_fixture.session && session->live && generation == 17u);
    return LIB_TRUE;
}

lib_bool emulator_session_run(emulator_session *session)
{ (void)session; return emulator_product_test_fixture.failure != EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_RUN; }

/* Staged assembly is implementation-private. Include this component's source
 * in its owner-local fixture to retain teardown-order coverage without making
 * the individual stages public API. */
#include "emulator/product/composition.c"

static lib_i32 emulator_product_test_composition_machine_failure_recovers(emulator_product_test_composition_failure failure)
{
    emulator_product *app = LIB_NULL;

    emulator_product_test_composition_fixture_reset(failure);
    if (emulator_product_create(&emulator_product_test_composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) == LIB_STATUS_OK ||
        emulator_product_test_fixture.emulator_machine.live || !emulator_product_test_fixture.machine.live ||
        (failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND && emulator_product_test_fixture.unbind_attempt_count != 0u))
        return 0;
    emulator_product_test_fixture.failure = EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE;
    if (emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        !emulator_product_test_fixture.emulator_machine.live) return 0;
    return emulator_product_destroy(app) == LIB_STATUS_OK && emulator_product_test_composition_fixture_clean();
}

static lib_i32 emulator_product_test_composition_destroy_before_compose(void)
{
    emulator_product *app = LIB_NULL;

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&emulator_product_test_composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_destroy(app) != LIB_STATUS_OK || !emulator_product_test_composition_fixture_clean())
        return 0;
    return emulator_product_test_fixture.machine_destroy_count == 1u &&
        emulator_product_test_fixture.emulator_machine_destroy_count == 0u &&
        emulator_product_test_fixture.session_destroy_count == 0u;
}

static lib_i32 emulator_product_test_composition_destroy_unbinds_before_wrapper(void)
{
    emulator_product *app = LIB_NULL;

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&emulator_product_test_composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        emulator_product_destroy(app) != LIB_STATUS_OK || !emulator_product_test_composition_fixture_clean())
        return 0;
    return emulator_product_test_fixture.unbind_sequence != 0u &&
        emulator_product_test_fixture.emulator_machine_destroy_sequence != 0u &&
        emulator_product_test_fixture.unbind_sequence < emulator_product_test_fixture.emulator_machine_destroy_sequence;
}

static lib_i32 emulator_product_test_composition_destroy_unbind_failure_recovers(void)
{
    emulator_product *app = LIB_NULL;

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&emulator_product_test_composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK) return 0;
    emulator_product_test_fixture.failure = EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_UNBIND;
    if (emulator_product_destroy(app) != LIB_STATUS_IO_ERROR || !emulator_product_test_fixture.machine.live ||
        !emulator_product_test_fixture.emulator_machine.live ||
        emulator_product_test_fixture.machine.bound != &emulator_product_test_fixture.emulator_machine ||
        emulator_product_test_fixture.machine_destroy_count != 0u ||
        emulator_product_test_fixture.emulator_machine_destroy_count != 0u) return 0;
    emulator_product_test_fixture.failure = EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE;
    return emulator_product_destroy(app) == LIB_STATUS_OK && emulator_product_test_composition_fixture_clean() &&
        emulator_product_test_fixture.machine_destroy_count == 1u &&
        emulator_product_test_fixture.emulator_machine_destroy_count == 1u;
}

static lib_i32 emulator_product_test_composition_session_failure_recovers(void)
{
    emulator_product *app = LIB_NULL;
    emulator_session_options options = {0};

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_CREATE);
    if (emulator_product_create(&emulator_product_test_composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        emulator_product_compose_session(app, &options) != LIB_STATUS_INVALID_ARGUMENT ||
        !emulator_product_test_fixture.machine.live ||
        !emulator_product_test_fixture.emulator_machine.live || emulator_product_test_fixture.session.live) return 0;
    emulator_product_test_fixture.failure = EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE;
    if (emulator_product_compose_session(app, &options) != LIB_STATUS_OK ||
        !emulator_product_test_fixture.session.live) return 0;
    return emulator_product_destroy(app) == LIB_STATUS_OK && emulator_product_test_composition_fixture_clean();
}

static lib_i32 emulator_product_test_composition_destroy_failure_recovers(void)
{
    emulator_product *app = LIB_NULL;
    emulator_session_options session_options = {0};

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&emulator_product_test_composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        emulator_product_compose_session(app, &session_options) != LIB_STATUS_OK) return 0;
    emulator_product_test_fixture.shutdown_status = LIB_STATUS_IO_ERROR;
    if (emulator_product_destroy(app) != LIB_STATUS_IO_ERROR || !emulator_product_test_fixture.machine.live ||
        !emulator_product_test_fixture.emulator_machine.live || !emulator_product_test_fixture.session.live ||
        emulator_product_test_fixture.machine_destroy_count != 0u || emulator_product_test_fixture.emulator_machine_destroy_count != 0u ||
        emulator_product_test_fixture.session_destroy_count != 0u) return 0;
    emulator_product_test_fixture.shutdown_status = LIB_STATUS_OK;
    return emulator_product_destroy(app) == LIB_STATUS_OK && emulator_product_test_composition_fixture_clean();
}

static lib_i32 emulator_product_test_composition_initial_state_checked(void)
{
    emulator_product *app = LIB_NULL;
    emulator_session_options options = {0};

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    emulator_product_test_fixture.initial_state = EMULATOR_MACHINE_RUNNING;
    return emulator_product_create(&emulator_product_test_composition_machine, &app) == LIB_STATUS_OK &&
        emulator_product_compose_machine(app) == LIB_STATUS_OK &&
        emulator_product_compose_session(app, &options) == LIB_STATUS_INVALID_STATE &&
        !emulator_product_test_fixture.session.live && emulator_product_destroy(app) == LIB_STATUS_OK &&
        emulator_product_test_composition_fixture_clean();
}

static lib_i32 emulator_product_test_composition_machine_cleanup_failure_recovers(void)
{
    emulator_product *app = LIB_NULL;

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND);
    emulator_product_test_fixture.machine_destroy_status = LIB_STATUS_IO_ERROR;
    if (emulator_product_create(&emulator_product_test_composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_IO_ERROR ||
        !emulator_product_test_fixture.emulator_machine.live || !emulator_product_test_fixture.machine.live ||
        emulator_product_test_fixture.machine_destroy_count != 0u) return 0;
    emulator_product_test_fixture.machine_destroy_status = LIB_STATUS_OK;
    return emulator_product_destroy(app) == LIB_STATUS_OK && emulator_product_test_composition_fixture_clean() &&
        emulator_product_test_fixture.emulator_machine_destroy_count == 2u && emulator_product_test_fixture.machine_destroy_count == 1u;
}

static lib_i32 emulator_product_test_composition_session_destroy_failure_consumes(void)
{
    emulator_product *app = LIB_NULL;
    emulator_session_options options = {0};

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    emulator_product_test_fixture.session_destroy_status = LIB_STATUS_IO_ERROR;
    return emulator_product_create(&emulator_product_test_composition_machine, &app) == LIB_STATUS_OK &&
        emulator_product_compose_machine(app) == LIB_STATUS_OK &&
        emulator_product_compose_session(app, &options) == LIB_STATUS_OK &&
        emulator_product_destroy(app) == LIB_STATUS_IO_ERROR && emulator_product_test_composition_fixture_clean() &&
        emulator_product_test_fixture.session_destroy_count == 1u && emulator_product_test_fixture.emulator_machine_destroy_count == 1u &&
        emulator_product_test_fixture.machine_destroy_count == 1u;
}

static lib_status emulator_product_test_composition_configure(void *context,
    emulator_machine *machine, emulator_session_options *out_options)
{
    (void)context;
    if (machine == LIB_NULL || out_options == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_options = (emulator_session_options){0};
    return emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_CONFIGURE ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static void emulator_product_test_composition_unconfigure(void *context)
{
    lib_test_assert(context == &emulator_product_test_fixture && emulator_product_test_fixture.machine.bound == &emulator_product_test_fixture.emulator_machine &&
        emulator_product_test_fixture.emulator_machine.live && !emulator_product_test_fixture.shutdown_count);
    ++emulator_product_test_fixture.unconfigure_count;
}

static void emulator_product_test_check_public_teardown(const emulator_product_definition *definition,
    lib_bool joined)
{
    /* A failed join retains every borrower. A failed unbind happens later,
     * once Session is consumed. The public entry must never retry either. */
    emulator_product_test_composition_fixture_reset(joined ? EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_UNBIND : EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    if (!joined) emulator_product_test_fixture.shutdown_status = LIB_STATUS_IO_ERROR;
    lib_test_assert(emulator_product_run(definition) != 0 && emulator_product_test_fixture.shutdown_count == 1u);
    lib_test_assert(emulator_product_test_fixture.unconfigure_count == 1u);
    lib_test_assert(emulator_product_test_fixture.publisher && emulator_product_test_fixture.machine.live &&
        emulator_product_test_fixture.machine.bound == &emulator_product_test_fixture.emulator_machine && emulator_product_test_fixture.emulator_machine.live);
    lib_test_assert(emulator_product_test_fixture.session.live == !joined && emulator_product_test_fixture.session_destroy_count == joined &&
        emulator_product_test_fixture.unbind_attempt_count == joined && !emulator_product_test_fixture.emulator_machine_destroy_count &&
        !emulator_product_test_fixture.machine_destroy_count);

    /* Only the white-box fixture can reclaim this retained composition. */
    emulator_product_test_fixture.shutdown_status = LIB_STATUS_OK;
    emulator_product_test_fixture.failure = EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE;
    lib_test_assert(emulator_product_destroy(emulator_product_test_fixture.state_context) == LIB_STATUS_OK);
    lib_test_assert(emulator_product_test_composition_fixture_clean() && emulator_product_test_fixture.session_destroy_count == 1u);
}

static lib_i32 emulator_product_test_composition_run_formats_app_opening(void)
{
    emulator_product_definition definition = {
        .banner = "Fixture Emulator\nCopyright (C) 2026 Fixture.",
        .build_timestamp = "Jan  1 2026 12:34:56",
        .machine = emulator_product_test_composition_machine,
        .configure = emulator_product_test_composition_configure
    };


    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    emulator_product_test_opening[0] = '\0';
    definition.machine.map_state = LIB_NULL;
    lib_test_assert(emulator_product_run(&definition) != 0 && !emulator_product_test_opening[0] && emulator_product_test_fixture.machine.live);
    definition.machine.map_state = emulator_product_test_map_state;
    definition.context = &emulator_product_test_fixture;
    definition.unconfigure = emulator_product_test_composition_unconfigure;
    const emulator_product_test_composition_failure failures[] = {EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND,
        EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_CONFIGURE, EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_CREATE,
        EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_RUN, EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE};
    for (lib_size i = 0; i < sizeof(failures) / sizeof(failures[0]); ++i) {
        emulator_product_test_composition_fixture_reset(failures[i]);
        lib_test_assert(emulator_product_run(&definition) == (failures[i] != EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE));
        lib_test_assert(emulator_product_test_fixture.unconfigure_count == (failures[i] != EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND));
        lib_test_assert(emulator_product_test_composition_fixture_clean());
    }
    emulator_product_test_check_public_teardown(&definition, LIB_FALSE);
    emulator_product_test_check_public_teardown(&definition, LIB_TRUE);
    definition.unconfigure = LIB_NULL;
    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    if (emulator_product_run(&definition) != 0 || emulator_product_test_fixture.mapped != 2u || !emulator_product_test_composition_fixture_clean())
        return 0;
    return lib_text_compare(emulator_product_test_opening,
        "Fixture Emulator\nCopyright (C) 2026 Fixture.\n\nBuilt on Jan  1 2026 12:34:56\n\n") == 0;
}

lib_i32 main(void)
{
    lib_test_assert(emulator_product_test_composition_machine_failure_recovers(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_EMULATOR_MACHINE_CREATE));
    lib_test_assert(emulator_product_test_composition_machine_failure_recovers(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND));
    emulator_product *app = LIB_NULL;
    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_PUBLISHER);
    lib_test_assert(emulator_product_create(&emulator_product_test_composition_machine, &app) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(app == LIB_NULL && emulator_product_test_fixture.publisher == LIB_NULL && emulator_product_test_fixture.machine.live);
    lib_test_assert(emulator_product_test_composition_destroy_before_compose());
    lib_test_assert(emulator_product_test_composition_destroy_unbinds_before_wrapper());
    lib_test_assert(emulator_product_test_composition_destroy_unbind_failure_recovers());
    lib_test_assert(emulator_product_test_composition_session_failure_recovers());
    lib_test_assert(emulator_product_test_composition_destroy_failure_recovers());
    lib_test_assert(emulator_product_test_composition_initial_state_checked());
    lib_test_assert(emulator_product_test_composition_machine_cleanup_failure_recovers());
    lib_test_assert(emulator_product_test_composition_session_destroy_failure_consumes());
    lib_test_assert(emulator_product_test_composition_run_formats_app_opening());
    lib_c_printf("APP-COMPOSITION-ATOMICITY:OK\n");
    return 0;
}
