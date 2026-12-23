#include "lib/types/memory_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"
#include "lib/types/file_interface.h"
#include "kvm/base/publisher_interface.h"
#include "emulator/product/composition_interface.h"

struct fixture_machine { emulator_machine *bound; lib_bool live; };
struct emulator_machine { lib_bool live; };
struct emulator_session { emulator_presentation *ui; lib_bool live; };
struct emulator_presentation { lib_bool live; };

typedef enum composition_failure {
    COMPOSITION_FAILURE_NONE,
    COMPOSITION_FAILURE_PUBLISHER,
    COMPOSITION_FAILURE_EMULATOR_MACHINE_CREATE,
    COMPOSITION_FAILURE_MACHINE_BIND,
    COMPOSITION_FAILURE_MACHINE_UNBIND,
    COMPOSITION_FAILURE_SESSION_CREATE,
    COMPOSITION_FAILURE_UI_CREATE,
    COMPOSITION_FAILURE_UI_BIND
} composition_failure;

typedef struct composition_fixture {
    composition_failure failure;
    struct fixture_machine machine;
    struct emulator_machine emulator_machine;
    kvm_publisher *publisher;
    struct emulator_session session;
    struct emulator_presentation ui;
    lib_u32 machine_destroy_count;
    lib_u32 emulator_machine_destroy_count;
    lib_u32 session_destroy_count;
    lib_u32 ui_destroy_count;
    lib_u32 teardown_sequence;
    lib_u32 unbind_attempt_count;
    lib_u32 unbind_sequence;
    lib_u32 emulator_machine_destroy_sequence;
    lib_status shutdown_status;
    lib_status ui_destroy_status;
    lib_status machine_destroy_status;
    lib_bool initial_state_enqueued;
    lib_bool initial_state_enqueue_succeeds;
} composition_fixture;

static composition_fixture fixture;
lib_status emulator_presentation_produce_console_status(void *context, kvm_console_text_frame *frame)
{ (void)context; (void)frame; return LIB_STATUS_OK; }

lib_status kvm_publisher_initialize(kvm_publisher *publisher)
{
    lib_test_assert(publisher != LIB_NULL && fixture.publisher == LIB_NULL);
    if (fixture.failure == COMPOSITION_FAILURE_PUBLISHER) return LIB_STATUS_NO_MEMORY;
    fixture.publisher = publisher;
    return LIB_STATUS_OK;
}

void kvm_publisher_dispose(kvm_publisher *publisher)
{
    lib_test_assert(publisher == fixture.publisher &&
        !fixture.ui.live && !fixture.emulator_machine.live);
    fixture.publisher = LIB_NULL;
}

kvm_frame_output kvm_publisher_output(kvm_publisher *publisher)
{
    lib_test_assert(publisher == fixture.publisher);
    return (kvm_frame_output){ .context = publisher };
}

void kvm_publisher_set_console_status_source(kvm_publisher *publisher,
    lib_status (*produce)(void *, kvm_console_text_frame *), void *context, lib_bool fixed)
{
    lib_test_assert(publisher == fixture.publisher);
    lib_test_assert(fixed && produce == emulator_presentation_produce_console_status && context == &fixture.ui);
}
static char opening[256];

int emulator_product_composition_smoke_printf(const char *format, ...)
{
    lib_c_va_list arguments;
    int result;

    lib_c_va_start(arguments, format);
    result = lib_c_vsnprintf(opening, sizeof(opening), format, arguments);
    lib_c_va_end(arguments);
    return result;
}

static void composition_fixture_reset(composition_failure failure)
{
    lib_memory_set(&fixture, 0, sizeof(fixture));
    fixture.failure = failure;
    fixture.shutdown_status = LIB_STATUS_OK;
    fixture.ui_destroy_status = LIB_STATUS_OK;
    fixture.machine_destroy_status = LIB_STATUS_OK;
    fixture.initial_state_enqueue_succeeds = LIB_TRUE;
    fixture.machine.live = LIB_TRUE;
}

static lib_i32 composition_fixture_clean(void)
{
    return fixture.publisher == LIB_NULL && !fixture.machine.live && !fixture.emulator_machine.live &&
        !fixture.session.live && !fixture.ui.live &&
        fixture.machine.bound == LIB_NULL && fixture.session.ui == LIB_NULL;
}

static lib_status destroy(void *opaque)
{
    struct fixture_machine *machine = opaque;
    if (machine == LIB_NULL) return LIB_STATUS_OK;
    ++fixture.machine_destroy_count;
    machine->bound = LIB_NULL;
    machine->live = LIB_FALSE;
    return LIB_STATUS_OK;
}

static lib_status bind(void *opaque, emulator_machine *emulator)
{
    struct fixture_machine *machine = opaque;
    if (machine == LIB_NULL || !machine->live) return LIB_STATUS_INVALID_STATE;
    if (emulator != LIB_NULL && fixture.failure == COMPOSITION_FAILURE_MACHINE_BIND)
        return LIB_STATUS_INVALID_STATE;
    if (emulator == LIB_NULL) {
        ++fixture.unbind_attempt_count;
        if (fixture.failure == COMPOSITION_FAILURE_MACHINE_UNBIND)
            return LIB_STATUS_IO_ERROR;
        fixture.unbind_sequence = ++fixture.teardown_sequence;
    }
    machine->bound = emulator;
    return LIB_STATUS_OK;
}

static const emulator_product_machine composition_machine = {
    .machine = &fixture.machine, .bind = bind, .destroy = destroy
};

lib_status emulator_machine_create(const emulator_machine_driver *driver,
    kvm_frame_output output, emulator_machine **out_machine)
{
    lib_test_assert(output.context != LIB_NULL && output.context == fixture.publisher);
    if (out_machine == LIB_NULL || driver == LIB_NULL || fixture.emulator_machine.live ||
        fixture.failure == COMPOSITION_FAILURE_EMULATOR_MACHINE_CREATE)
        return LIB_STATUS_INVALID_ARGUMENT;
    fixture.emulator_machine.live = LIB_TRUE;
    *out_machine = &fixture.emulator_machine;
    return LIB_STATUS_OK;
}

lib_status emulator_machine_shutdown(emulator_machine *machine)
{
    (void)machine;
    return fixture.shutdown_status;
}

lib_status emulator_machine_destroy(emulator_machine *machine)
{
    if (machine == LIB_NULL) return LIB_STATUS_OK;
    if (fixture.ui.live || fixture.session.live) return LIB_STATUS_INTERNAL_ERROR;
    fixture.emulator_machine_destroy_sequence = ++fixture.teardown_sequence;
    ++fixture.emulator_machine_destroy_count;
    if (fixture.machine_destroy_status != LIB_STATUS_OK)
        return fixture.machine_destroy_status;
    machine->live = LIB_FALSE;
    return LIB_STATUS_OK;
}

void emulator_machine_set_state_sink(emulator_machine *machine,
    emulator_machine_state_sink sink, void *context)
{ (void)machine; (void)sink; (void)context; }

void emulator_machine_set_frame_sink(emulator_machine *machine,
    emulator_machine_frame_sink sink, void *context)
{ (void)machine; (void)sink; (void)context; }

emulator_machine_state emulator_machine_state_get(const emulator_machine *machine)
{ (void)machine; return EMULATOR_MACHINE_STOPPED; }

lib_u32 emulator_machine_run_generation(const emulator_machine *machine)
{ (void)machine; return 0u; }

lib_status emulator_session_create(const emulator_session_options *options,
    emulator_session **out_session)
{
    if (out_session == LIB_NULL || options == LIB_NULL || fixture.session.live ||
        fixture.failure == COMPOSITION_FAILURE_SESSION_CREATE)
        return LIB_STATUS_INVALID_ARGUMENT;
    fixture.session.live = LIB_TRUE;
    *out_session = &fixture.session;
    return LIB_STATUS_OK;
}

lib_status emulator_session_bind_presentation(emulator_session *session, emulator_presentation *ui)
{
    if (session == LIB_NULL || ui == LIB_NULL || !session->live || !ui->live ||
        fixture.failure == COMPOSITION_FAILURE_UI_BIND)
        return LIB_STATUS_INVALID_ARGUMENT;
    session->ui = ui;
    return LIB_STATUS_OK;
}

lib_status emulator_session_destroy(emulator_session *session)
{
    if (session == LIB_NULL) return LIB_STATUS_OK;
    if (fixture.ui.live) return LIB_STATUS_INTERNAL_ERROR;
    ++fixture.session_destroy_count;
    session->ui = LIB_NULL;
    session->live = LIB_FALSE;
    return LIB_STATUS_OK;
}

lib_bool emulator_session_enqueue_runtime_completed(emulator_session *session,
    emulator_session_machine_state state, lib_u32 generation)
{
    (void)session; (void)state; (void)generation;
    fixture.initial_state_enqueued = LIB_TRUE;
    return fixture.initial_state_enqueue_succeeds;
}

lib_bool emulator_session_enqueue_frame_completed(emulator_session *session,
    lib_u32 generation)
{ (void)session; (void)generation; return LIB_TRUE; }

lib_bool emulator_session_run(emulator_session *session)
{ (void)session; return LIB_TRUE; }

lib_bool emulator_session_enqueue_presentation_event(void *context, const emulator_presentation_event *event)
{ (void)context; (void)event; return LIB_TRUE; }

lib_status emulator_presentation_create(const emulator_presentation_options *options, emulator_presentation **out_ui)
{
    if (out_ui == LIB_NULL || options == LIB_NULL || fixture.ui.live ||
        fixture.failure == COMPOSITION_FAILURE_UI_CREATE)
        return LIB_STATUS_INVALID_ARGUMENT;
    lib_test_assert(options->publisher == fixture.publisher);
    fixture.ui.live = LIB_TRUE;
    *out_ui = &fixture.ui;
    return LIB_STATUS_OK;
}

lib_status emulator_presentation_destroy(emulator_presentation *ui)
{
    if (ui == LIB_NULL) return LIB_STATUS_OK;
    ++fixture.ui_destroy_count;
    ui->live = LIB_FALSE;
    return fixture.ui_destroy_status;
}

/* Staged assembly is implementation-private. Include this component's source
 * in its owner-local fixture to retain teardown-order coverage without making
 * the individual stages public API. */
#include "emulator/product/composition.c"

static lib_i32 composition_machine_failure_recovers(composition_failure failure)
{
    emulator_product *app = LIB_NULL;

    composition_fixture_reset(failure);
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) == LIB_STATUS_OK ||
        fixture.emulator_machine.live || !fixture.machine.live ||
        (failure == COMPOSITION_FAILURE_MACHINE_BIND && fixture.unbind_attempt_count != 0u))
        return 0;
    fixture.failure = COMPOSITION_FAILURE_NONE;
    if (emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        !fixture.emulator_machine.live) return 0;
    return emulator_product_destroy(app) == LIB_STATUS_OK && composition_fixture_clean();
}

static lib_i32 composition_destroy_before_compose(void)
{
    emulator_product *app = LIB_NULL;

    composition_fixture_reset(COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_destroy(app) != LIB_STATUS_OK || !composition_fixture_clean())
        return 0;
    return fixture.machine_destroy_count == 1u &&
        fixture.emulator_machine_destroy_count == 0u &&
        fixture.session_destroy_count == 0u && fixture.ui_destroy_count == 0u;
}

static lib_i32 composition_destroy_unbinds_before_wrapper(void)
{
    emulator_product *app = LIB_NULL;

    composition_fixture_reset(COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        emulator_product_destroy(app) != LIB_STATUS_OK || !composition_fixture_clean())
        return 0;
    return fixture.unbind_sequence != 0u &&
        fixture.emulator_machine_destroy_sequence != 0u &&
        fixture.unbind_sequence < fixture.emulator_machine_destroy_sequence;
}

static lib_i32 composition_destroy_unbind_failure_recovers(void)
{
    emulator_product *app = LIB_NULL;

    composition_fixture_reset(COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK) return 0;
    fixture.failure = COMPOSITION_FAILURE_MACHINE_UNBIND;
    if (emulator_product_destroy(app) != LIB_STATUS_IO_ERROR || !fixture.machine.live ||
        !fixture.emulator_machine.live ||
        fixture.machine.bound != &fixture.emulator_machine ||
        fixture.machine_destroy_count != 0u ||
        fixture.emulator_machine_destroy_count != 0u) return 0;
    fixture.failure = COMPOSITION_FAILURE_NONE;
    return emulator_product_destroy(app) == LIB_STATUS_OK && composition_fixture_clean() &&
        fixture.machine_destroy_count == 1u &&
        fixture.emulator_machine_destroy_count == 1u;
}

static lib_i32 composition_control_failure_recovers(void)
{
    emulator_product *app = LIB_NULL;
    emulator_session_options options = {0};

    composition_fixture_reset(COMPOSITION_FAILURE_SESSION_CREATE);
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        emulator_product_compose_control(app, &options) != LIB_STATUS_INVALID_ARGUMENT ||
        !fixture.machine.live ||
        !fixture.emulator_machine.live || fixture.session.live) return 0;
    fixture.failure = COMPOSITION_FAILURE_NONE;
    if (emulator_product_compose_control(app, &options) != LIB_STATUS_OK ||
        !fixture.session.live) return 0;
    return emulator_product_destroy(app) == LIB_STATUS_OK && composition_fixture_clean();
}

static lib_i32 composition_ui_failure_recovers(composition_failure failure)
{
    emulator_product *app = LIB_NULL;
    emulator_session_options session_options = {0};
    emulator_presentation_options ui_options = {0};

    composition_fixture_reset(failure);
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        emulator_product_compose_control(app, &session_options) != LIB_STATUS_OK ||
        emulator_product_compose_ui(app, &ui_options) != LIB_STATUS_INVALID_ARGUMENT ||
        fixture.ui.live) return 0;
    fixture.failure = COMPOSITION_FAILURE_NONE;
    if (emulator_product_compose_ui(app, &ui_options) != LIB_STATUS_OK ||
        !fixture.ui.live) return 0;
    return emulator_product_destroy(app) == LIB_STATUS_OK && composition_fixture_clean();
}

static lib_i32 composition_destroy_failure_recovers(void)
{
    emulator_product *app = LIB_NULL;
    emulator_session_options session_options = {0};
    emulator_presentation_options ui_options = {0};

    composition_fixture_reset(COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        emulator_product_compose_control(app, &session_options) != LIB_STATUS_OK ||
        emulator_product_compose_ui(app, &ui_options) != LIB_STATUS_OK) return 0;
    fixture.shutdown_status = LIB_STATUS_IO_ERROR;
    if (emulator_product_destroy(app) != LIB_STATUS_IO_ERROR || !fixture.machine.live ||
        !fixture.emulator_machine.live || !fixture.session.live || !fixture.ui.live ||
        fixture.machine_destroy_count != 0u || fixture.emulator_machine_destroy_count != 0u ||
        fixture.session_destroy_count != 0u || fixture.ui_destroy_count != 0u) return 0;
    fixture.shutdown_status = LIB_STATUS_OK;
    return emulator_product_destroy(app) == LIB_STATUS_OK && composition_fixture_clean();
}

static lib_i32 composition_initial_state_reports_enqueue_result(void)
{
    emulator_product *app = LIB_NULL;
    emulator_session_options options = {0};

    composition_fixture_reset(COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        emulator_product_compose_control(app, &options) != LIB_STATUS_OK ||
        emulator_product_publish_initial_state(app) != LIB_STATUS_OK ||
        !fixture.initial_state_enqueued) return 0;
    fixture.initial_state_enqueued = LIB_FALSE;
    fixture.initial_state_enqueue_succeeds = LIB_FALSE;
    if (emulator_product_publish_initial_state(app) != LIB_STATUS_INTERNAL_ERROR ||
        !fixture.initial_state_enqueued) return 0;
    return emulator_product_destroy(app) == LIB_STATUS_OK && composition_fixture_clean();
}

static lib_i32 composition_machine_cleanup_failure_recovers(void)
{
    emulator_product *app = LIB_NULL;

    composition_fixture_reset(COMPOSITION_FAILURE_MACHINE_BIND);
    fixture.machine_destroy_status = LIB_STATUS_IO_ERROR;
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_IO_ERROR ||
        !fixture.emulator_machine.live || !fixture.machine.live ||
        fixture.machine_destroy_count != 0u) return 0;
    fixture.machine_destroy_status = LIB_STATUS_OK;
    return emulator_product_destroy(app) == LIB_STATUS_OK && composition_fixture_clean() &&
        fixture.emulator_machine_destroy_count == 2u && fixture.machine_destroy_count == 1u;
}

static lib_i32 composition_ui_destroy_failure_consumes(lib_bool binding_failed)
{
    emulator_product *app = LIB_NULL;
    emulator_session_options session_options = {0};
    emulator_presentation_options ui_options = {0};

    composition_fixture_reset(binding_failed ? COMPOSITION_FAILURE_UI_BIND :
        COMPOSITION_FAILURE_NONE);
    if (emulator_product_create(&composition_machine, &app) != LIB_STATUS_OK ||
        emulator_product_compose_machine(app) != LIB_STATUS_OK ||
        emulator_product_compose_control(app, &session_options) != LIB_STATUS_OK) return 0;
    fixture.ui_destroy_status = binding_failed ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK;
    if (emulator_product_compose_ui(app, &ui_options) !=
            (binding_failed ? LIB_STATUS_IO_ERROR : LIB_STATUS_OK) ||
        fixture.ui.live == binding_failed) return 0;
    fixture.ui_destroy_status = LIB_STATUS_IO_ERROR;
    return emulator_product_destroy(app) == (binding_failed ? LIB_STATUS_OK : LIB_STATUS_IO_ERROR) &&
        composition_fixture_clean() && fixture.ui_destroy_count == 1u &&
        fixture.session_destroy_count == 1u &&
        fixture.emulator_machine_destroy_count == 1u && fixture.machine_destroy_count == 1u;
}

static lib_status composition_configure_control(void *context,
    emulator_machine *machine, emulator_session_options *out_options)
{
    (void)context;
    if (machine == LIB_NULL || out_options == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_options = (emulator_session_options){0};
    return LIB_STATUS_OK;
}

static lib_status composition_configure_ui(void *context,
    emulator_presentation_options *out_options)
{
    (void)context;
    if (out_options == LIB_NULL) return LIB_STATUS_INVALID_ARGUMENT;
    *out_options = (emulator_presentation_options){0};
    return LIB_STATUS_OK;
}

static lib_i32 composition_run_formats_app_opening(void)
{
    const emulator_product_definition definition = {
        .banner = "Fixture Emulator\nCopyright (C) 2026 Fixture.",
        .build_timestamp = "Jan  1 2026 12:34:56",
        .machine = composition_machine,
        .configure_control = composition_configure_control,
        .configure_ui = composition_configure_ui
    };


    composition_fixture_reset(COMPOSITION_FAILURE_NONE);
    opening[0] = '\0';
    if (emulator_product_run(&definition) != 0 || !composition_fixture_clean())
        return 0;
    return lib_text_compare(opening,
        "Fixture Emulator\nCopyright (C) 2026 Fixture.\n\nBuilt on Jan  1 2026 12:34:56\n\n") == 0;
}

lib_i32 main(void)
{
    lib_test_assert(composition_machine_failure_recovers(COMPOSITION_FAILURE_EMULATOR_MACHINE_CREATE));
    lib_test_assert(composition_machine_failure_recovers(COMPOSITION_FAILURE_MACHINE_BIND));
    emulator_product *app = LIB_NULL;
    composition_fixture_reset(COMPOSITION_FAILURE_PUBLISHER);
    lib_test_assert(emulator_product_create(&composition_machine, &app) == LIB_STATUS_NO_MEMORY);
    lib_test_assert(app == LIB_NULL && fixture.publisher == LIB_NULL && fixture.machine.live);
    lib_test_assert(composition_destroy_before_compose());
    lib_test_assert(composition_destroy_unbinds_before_wrapper());
    lib_test_assert(composition_destroy_unbind_failure_recovers());
    lib_test_assert(composition_control_failure_recovers());
    lib_test_assert(composition_ui_failure_recovers(COMPOSITION_FAILURE_UI_CREATE));
    lib_test_assert(composition_ui_failure_recovers(COMPOSITION_FAILURE_UI_BIND));
    lib_test_assert(composition_destroy_failure_recovers());
    lib_test_assert(composition_initial_state_reports_enqueue_result());
    lib_test_assert(composition_machine_cleanup_failure_recovers());
    lib_test_assert(composition_ui_destroy_failure_consumes(LIB_FALSE));
    lib_test_assert(composition_ui_destroy_failure_consumes(LIB_TRUE));
    lib_test_assert(composition_run_formats_app_opening());
    lib_c_printf("APP-COMPOSITION-ATOMICITY:OK\n");
    return 0;
}
