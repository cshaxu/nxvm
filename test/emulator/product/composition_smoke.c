#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "kvm/base/publisher_interface.h"
#include "emulator/product/composition_interface.h"
#include "../machine/input_probe_interface.h"
#include "../session/composition_probe_interface.h"
#include "../../kvm/base/publisher_probe_interface.h"
#include "../../lib/types/allocation_interface.h"
#include "emulator/product/composition.c"

struct emulator_product_test_fixture_machine { emulator_machine *bound; lib_bool live; };

typedef enum emulator_product_test_composition_failure {
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_UNBIND,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_CONFIGURE,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_CREATE,
    EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_RUN
} emulator_product_test_composition_failure;

typedef struct emulator_product_test_composition_fixture {
    emulator_product_test_composition_failure failure;
    struct emulator_product_test_fixture_machine machine;
    emulator_product *owner;
    lib_u32 initial_disposals;
    lib_bool fail_cleanup;
    lib_u32 machine_destroy_count;
    lib_u32 unbind_attempt_count;
    lib_u32 unconfigure_count;
} emulator_product_test_composition_fixture;

static emulator_product_test_composition_fixture emulator_product_test_fixture;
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
    emulator_product_test_fixture.initial_disposals = emulator_session_test_disposals();
    emulator_session_test_fail_cleanup(LIB_STATUS_OK);
    emulator_product_test_fixture.machine.live = LIB_TRUE;
}


static lib_bool emulator_product_test_composition_fixture_clean(void)
{
    return !lib_types_test_live() && !emulator_machine_test_live() &&
        !emulator_product_test_fixture.machine.live && !emulator_product_test_fixture.machine.bound;
}

static lib_status emulator_product_test_destroy(void *opaque)
{
    struct emulator_product_test_fixture_machine *machine = opaque;
    if (machine == LIB_NULL) return LIB_STATUS_OK;
    lib_test_assert(!emulator_machine_test_live());
    ++emulator_product_test_fixture.machine_destroy_count;
    machine->bound = LIB_NULL;
    machine->live = LIB_FALSE;
    return LIB_STATUS_OK;
}

static lib_status emulator_product_test_bind(void *opaque, emulator_machine *emulator)
{
    struct emulator_product_test_fixture_machine *machine = opaque;
    if (machine == LIB_NULL || !machine->live) return LIB_STATUS_INVALID_STATE;
    if (emulator && emulator_product_test_fixture.fail_cleanup &&
        emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND) emulator_machine_test_fail_cleanup(emulator);
    if (emulator != LIB_NULL && emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND)
        return LIB_STATUS_INVALID_STATE;
    if (emulator == LIB_NULL) {
        ++emulator_product_test_fixture.unbind_attempt_count;
        if (emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_UNBIND)
            return LIB_STATUS_IO_ERROR;
        if (machine->bound) lib_test_assert(emulator_machine_test_live() == 1u);
    }
    machine->bound = emulator;
    return LIB_STATUS_OK;
}

static emulator_product_machine emulator_product_test_composition_machine = {
    .machine = &emulator_product_test_fixture.machine, .bind = emulator_product_test_bind, .destroy = emulator_product_test_destroy
};

static void emulator_product_test_open(void *context, emulator_session_command_result *result)
{
    (void)context;
    if (emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_RUN)
        result->request = EMULATOR_SESSION_REQUEST_PAUSE;
    else result->exit_requested = LIB_TRUE;
}

static void emulator_product_test_submit(void *context, emulator_session_machine_state state,
    const char *line, emulator_session_command_result *result)
{
    (void)context; (void)state; (void)line; (void)result;
    lib_test_assert(LIB_FALSE);
}

static void emulator_product_test_note(void *context, emulator_session_machine_state prior,
    emulator_session_machine_state current, emulator_session_command_result *result)
{
    (void)context; (void)prior; (void)current; (void)result;
    lib_test_assert(LIB_FALSE);
}

static emulator_session_options emulator_product_test_options(void)
{
    return (emulator_session_options){
        .command = { .open = emulator_product_test_open, .reject_line = emulator_product_test_open,
            .submit_line = emulator_product_test_submit, .note_runtime = emulator_product_test_note },
        .presentation = { .running_window_title = "Running", .paused_window_title = "Paused" }
    };
}

static void emulator_product_test_stages(void)
{
    emulator_product *app = LIB_NULL;
    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    kvm_base_test_fail_publisher();
    lib_test_assert(emulator_product_create(&emulator_product_test_composition_machine, &app) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(!app && !lib_types_test_live() && emulator_product_test_fixture.machine.live);
    lib_test_assert(emulator_product_create(&emulator_product_test_composition_machine, &app) == LIB_STATUS_OK);
    lib_test_assert(emulator_product_destroy(app) == LIB_STATUS_OK && emulator_product_test_composition_fixture_clean());
    lib_test_assert(emulator_product_test_fixture.machine_destroy_count == 1u);

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND);
    lib_test_assert(emulator_product_create(&emulator_product_test_composition_machine, &app) == LIB_STATUS_OK);
    emulator_machine_test_fail_start(LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_product_compose_machine(app) == LIB_STATUS_IO_ERROR);
    emulator_machine_test_fail_start(LIB_STATUS_OK);
    lib_test_assert(!app->emulator_machine && !emulator_machine_test_live());
    lib_test_assert(emulator_product_compose_machine(app) == LIB_STATUS_INVALID_STATE);
    lib_test_assert(!app->emulator_machine && !emulator_machine_test_live() && !emulator_product_test_fixture.unbind_attempt_count);
    emulator_product_test_fixture.failure = EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE;
    lib_test_assert(emulator_product_compose_machine(app) == LIB_STATUS_OK);
    emulator_session_options options = {0};
    emulator_machine_test_stage(app->emulator_machine, EMULATOR_MACHINE_RUNNING, 0u);
    lib_test_assert(emulator_product_compose_session(app, &options) == LIB_STATUS_INVALID_STATE);
    emulator_machine_test_stage(app->emulator_machine, EMULATOR_MACHINE_STOPPED, 0u);
    lib_test_assert(emulator_product_compose_session(app, &options) == LIB_STATUS_INVALID_ARGUMENT && !app->session);
    options = emulator_product_test_options();
    lib_test_assert(emulator_product_compose_session(app, &options) == LIB_STATUS_OK);
    lib_test_assert(options.machine == emulator_product_test_fixture.machine.bound && options.presentation.publisher == &app->publisher);
    lib_test_assert(options.initial_state == EMULATOR_SESSION_MACHINE_STOPPED);
    static const emulator_session_machine_state expected[] = {
        EMULATOR_SESSION_MACHINE_STOPPED, EMULATOR_SESSION_MACHINE_INIT,
        EMULATOR_SESSION_MACHINE_RUNNING, EMULATOR_SESSION_MACHINE_PAUSED,
        EMULATOR_SESSION_MACHINE_ERROR, EMULATOR_SESSION_MACHINE_RESET_COMPLETED
    };
    lib_u32 generation;
    emulator_session_machine_state state;
    lib_test_assert(emulator_session_test_take_completion(app->session, &generation, &state));
    lib_test_assert(!generation && state == EMULATOR_SESSION_MACHINE_STOPPED);
    lib_test_assert(emulator_machine_test_sinks(options.machine) == app);
    lib_test_assert(emulator_session_test_take_completion(app->session, &generation, LIB_NULL) && generation == 17u);
    for (lib_size i = 0; i < sizeof(expected) / sizeof(expected[0]); ++i) {
        lib_test_assert(emulator_session_test_take_completion(app->session, &generation, &state));
        lib_test_assert(state == expected[i] && generation == 17u + i);
    }
    emulator_session_test_fail_cleanup(LIB_STATUS_IO_ERROR);
    lib_test_assert(emulator_product_destroy(app) == LIB_STATUS_IO_ERROR && emulator_product_test_composition_fixture_clean());
    lib_test_assert(emulator_session_test_disposals() == emulator_product_test_fixture.initial_disposals + 1u);

    emulator_product_test_composition_fixture_reset(EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_BIND);
    emulator_product_test_fixture.fail_cleanup = LIB_TRUE;
    lib_test_assert(emulator_product_create(&emulator_product_test_composition_machine, &app) == LIB_STATUS_OK);
    lib_test_assert(emulator_product_compose_machine(app) == LIB_STATUS_IO_ERROR);
    lib_test_assert(app->emulator_machine && emulator_machine_test_live() && !emulator_product_test_fixture.machine_destroy_count);
    emulator_machine_test_fail_cleanup(LIB_NULL);
    lib_test_assert(emulator_product_destroy(app) == LIB_STATUS_OK && emulator_product_test_composition_fixture_clean());
}

static lib_status emulator_product_test_composition_configure(void *context,
    emulator_machine *machine, emulator_session_options *out_options)
{
    (void)context;
    if (machine == LIB_NULL || out_options == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    if (emulator_product_test_fixture.failure != EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_CREATE) *out_options = emulator_product_test_options();
    return emulator_product_test_fixture.failure == EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_CONFIGURE ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
}

static void emulator_product_test_composition_unconfigure(void *context)
{
    emulator_machine *machine = emulator_product_test_fixture.machine.bound;
    lib_test_assert(context == &emulator_product_test_fixture && machine && emulator_machine_test_live());
    if (emulator_product_test_fixture.failure != EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_CONFIGURE && emulator_product_test_fixture.failure != EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_SESSION_CREATE)
        emulator_product_test_fixture.owner = emulator_machine_test_sinks(machine);
    if (emulator_product_test_fixture.fail_cleanup) emulator_machine_test_fail_cleanup(machine);
    ++emulator_product_test_fixture.unconfigure_count;
}

static void emulator_product_test_check_public_teardown(const emulator_product_definition *definition,
    lib_bool joined)
{
    /* A failed join retains every borrower. A failed unbind happens later,
     * once Session is consumed. The public entry must never retry either. */
    emulator_product_test_composition_fixture_reset(joined ? EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_MACHINE_UNBIND : EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE);
    emulator_product_test_fixture.fail_cleanup = !joined;
    lib_test_assert(emulator_product_run(definition) != 0 && emulator_product_test_fixture.unconfigure_count == 1u);
    emulator_product *app = emulator_product_test_fixture.owner;
    lib_test_assert(app && app->emulator_machine == emulator_product_test_fixture.machine.bound && emulator_machine_test_live());
    lib_test_assert((app->session == LIB_NULL) == joined && emulator_product_test_fixture.unbind_attempt_count == joined);
    lib_test_assert(emulator_session_test_disposals() == emulator_product_test_fixture.initial_disposals + joined);
    lib_test_assert(!emulator_product_test_fixture.machine_destroy_count);
    emulator_machine_test_fail_cleanup(LIB_NULL);
    emulator_product_test_fixture.failure = EMULATOR_PRODUCT_TEST_COMPOSITION_FAILURE_NONE;
    lib_test_assert(emulator_product_destroy(app) == LIB_STATUS_OK && emulator_product_test_composition_fixture_clean());
    lib_test_assert(emulator_session_test_disposals() == emulator_product_test_fixture.initial_disposals + 1u);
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
    definition.machine.bind = LIB_NULL;
    lib_test_assert(emulator_product_run(&definition) != 0 && !emulator_product_test_opening[0] && emulator_product_test_fixture.machine.live);
    definition.machine.bind = emulator_product_test_bind;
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
    if (emulator_product_run(&definition) != 0 || !emulator_product_test_composition_fixture_clean()) return 0;
    return lib_text_compare(emulator_product_test_opening,
        "Fixture Emulator\nCopyright (C) 2026 Fixture.\n\nBuilt on Jan  1 2026 12:34:56\n\n") == 0;
}

lib_i32 main(void)
{
    emulator_product_test_composition_machine.driver = emulator_machine_test_driver((emulator_machine_driver){0});
    emulator_product_test_stages();
    lib_test_assert(emulator_product_test_composition_run_formats_app_opening());
    lib_c_printf("APP-COMPOSITION-ATOMICITY:OK\n");
    return 0;
}
