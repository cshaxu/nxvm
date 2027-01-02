#include "board/profile_interface.h"
#include "x86-core-base/machine/memory_interface.h"
#include "machine/driver_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/types/memory_interface.h"
#include "lib/types/test_interface.h"

static void app_runos_test_machine_gpu_submit(app_runos_machine_engine *engine)
{
    app_runos_board_control *control = &engine->display.control;
    control->pending = 0;
    control->queued = LIB_TRUE;
    control->render.bytes = 16;
    control->sampled = LIB_TRUE;
    app_runos_machine_gpu_service(engine);
}

static void app_runos_test_machine_gpu_finish(app_runos_machine_engine *engine, lib_u32 completed)
{
    const app_runos_board_control *control = &engine->display.control;
    while (control->queued) {
        lib_base_sync_yield();
        app_runos_machine_gpu_service(engine);
    }
    lib_test_assert(control->pending == APP_RUNOS_BOARD_COMPLETE && control->completed == completed);
    lib_test_assert(!control->sampled);
    lib_test_assert(engine->gpu.submitted == (control->posted && control->prepared.bytes != 0));
}

static void app_runos_test_machine_gpu_reject(app_runos_machine_engine *engine)
{
    const app_runos_board_control *control = &engine->display.control;
    const lib_u32 completed = control->completed;
    struct ID3D11Device *device = engine->gpu.device;
    struct ID3D11PixelShader *program = engine->gpu.strip_pixel;
    app_runos_test_machine_gpu_submit(engine);
    lib_test_assert(!control->queued && control->pending == APP_RUNOS_BOARD_FAULT && control->completed == completed);
    if (device) lib_test_assert(engine->gpu.device == device);
    if (program) lib_test_assert(engine->gpu.strip_pixel == program);
}

static void app_runos_test_machine_gpu_strip(app_runos_board_strip *strip)
{
    const float inputs[4][2][4] = {
        {{-1, 1, 0, 1}}, {{1, 1, 0, 1}}, {{-1,-1, 0, 1}}, {{1,-1, 0, 1}}
    };
    const float constants[][4] = {{-4, 0, 0, 0}, {1, 1, 1, 1}, {-1, 1, -1, 1}};
    *strip = (app_runos_board_strip){
        .count = 4,
        .state = {
            .source = 2, .destination = 1, .operation = 1, .write_mask = 15,
            .cull = 1, .clip = 1, .address_u = 3, .address_v = 3, .min_filter = 1, .mag_filter = 1,
            .scissor = {-1, 1, 3, 3}, .x = 1, .width = 3, .height = 4, .far_z = 1
        },
        .vertex = {.count = 1, .code = {{1, 48, 15, 0, {{12, 0xe4}}}}},
        .pixel = {.count = 11, .code = {
            {35, 0, 15, 0, {{16, 0xe4}}},  /* abs(c0) */
            {36, 1, 15, 0, {{0, 0xe4}}},   /* normalize -> (1,0,0,0) */
            {6, 2, 15, 0, {{0}}},          /* reciprocal -> 0.25 */
            {7, 3, 15, 0, {{2}}},          /* reciprocal square root -> 2 */
            {15, 4, 15, 0, {{3}}},         /* log2 -> 1 */
            {14, 5, 15, 0, {{4}}},         /* exp2 -> 2 */
            {19, 6, 15, 0, {{2}}},         /* fractional part -> 0.25 */
            {12, 7, 15, 0, {{6, 0xe4, 0, 0}, {1, 0xe4}}},
            {13, 8, 15, 0, {{5, 0xe4, 0, 0}, {17, 0xe4}}},
            {18, 9, 15, 0, {{6, 0xe4, 0, 0}, {7, 0xe4, 0, 0}, {8, 0xe4}}},
            {88, 48, 15, 0, {{18, 0xe4, 0, 0}, {8, 0xe4, 0, 0}, {9, 0xe4}}}
        }}
    };
    lib_memory_copy(strip->inputs, inputs, sizeof(inputs));
    lib_memory_copy(strip->constants[1], constants, sizeof(constants));
}

static void app_runos_test_machine_gpu_arithmetic(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_strip *strip = &engine->display.control.strip;
    const float vs[][4] = {{-1, 0.5f, 0, 1}, {0, 0.5f, 0, 1}};
    const float ps[][4] = {{0, 1, 0, 0}, {0, 0, 1, 0}, {-0.5f, 2, 0, 0}};
    lib_memory_copy(strip->constants[0], vs, sizeof(vs));
    lib_memory_copy(strip->constants[1], ps, sizeof(ps));
    strip->count = 1;
    strip->vertex = (app_runos_board_program){.count = 3, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}},
        {34, 0, 15, 0, {{16, 0xe4}, {1}, {2}}}, /* sign -> (-1,1,0,1) */
        {17, 49, 15, 0, {{0, 0xe4}, {17, 0xe4}}} /* dst -> (1,0.5,0,1) */
    }};
    strip->pixel = (app_runos_board_program){.count = 5, .code = {
        {33, 0, 7, 0, {{16, 0xe4}, {17, 0xe4}}}, /* cross -> (1,0,0) */
        {37, 1, 3, 0, {{16}, {17}, {18}}}, /* cos/sin(0) */
        {32, 48, 1, 0, {{18}, {18, 0x55}}}, /* pow(abs(-0.5),2) */
        {90, 48, 2, 0, {{1, 0xe4}, {0, 0xe4}, {18, 0}}},
        {1, 48, 12, 0, {{12, 0xd0}}}
    }};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 13);
    lib_test_assert(pixels[6] == 0xff408080u);
}

static void app_runos_test_machine_gpu_extended(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const app_runos_board_instruction mov = {1, 0, 15, 0, {{16, 0xe4, 0, 0}}};
    const float color[] = {1, 0, 1, 1};
    control->packets = 1 + APP_RUNOS_BOARD_EXTENDED_BYTES / sizeof(app_runos_board_packet);
    strip->vertex.count = 256;
    strip->pixel.count = 96;
    for (unsigned i = 0; i < 64; ++i) strip->vertex.code[i] = strip->pixel.code[i] = mov;
    for (unsigned i = 0; i < 192; ++i) strip->vertex_tail[i] = mov;
    for (unsigned i = 0; i < 32; ++i) strip->pixel_tail[i] = mov;
    strip->vertex_tail[190] = (app_runos_board_instruction){1, 48, 15, 0, {{12, 0xe4, 0, 0}}};
    /* Last VS constant is source slot 16 + 255 = 0x10f. */
    strip->vertex_tail[191] = (app_runos_board_instruction){1, 49, 15, 0, {{15, 0xe4, 0, 1}}};
    strip->pixel_tail[31] = (app_runos_board_instruction){1, 48, 15, 0, {{12, 0xe4, 0, 0}}};
    lib_memory_copy(strip->vertex_constants[223], color, sizeof(color));
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 14);
    lib_test_assert(pixels[6] == 0xffff00ffu);
    strip->vertex.count = 257;
    app_runos_test_machine_gpu_reject(engine);
    strip->vertex.count = 256;
    strip->pixel.count = 97;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.count = 96;
    strip->vertex_tail[191].source[0].slot = 16;
    app_runos_test_machine_gpu_reject(engine);
    /* A following compact draw cannot use the old tail. */
    control->packets = 1 + APP_RUNOS_BOARD_COMPACT_BYTES / sizeof(app_runos_board_packet);
    strip->vertex.count = strip->pixel.count = 1;
    strip->vertex.code[0] = (app_runos_board_instruction){1, 48, 15, 0, {{12, 0xe4, 0, 0}}};
    strip->pixel.code[0] = (app_runos_board_instruction){1, 48, 15, 0, {{16, 0xe4, 0, 0}}};
    strip->vertex.code[0].source[0].slot_hi = 1;
    app_runos_test_machine_gpu_reject(engine);
    strip->vertex.code[0].source[0].slot_hi = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 15);
    lib_test_assert(pixels[6] == 0x0000ff00u);
    strip->vertex.count = 65;
    app_runos_test_machine_gpu_reject(engine);
    strip->vertex.count = 1;
    strip->pixel.count = 65;
    app_runos_test_machine_gpu_reject(engine);
}

static void app_runos_test_machine_gpu_relative(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const float address[] = {-1.75f, 0, 0, 2.75f};
    const float colors[][4] = {{0, 0.5f, 0, 0}, {1, 0, 1, 1}};
    lib_memory_copy(strip->constants[0][0], address, sizeof(address));
    lib_memory_copy(strip->vertex_constants[252 - 32], colors, sizeof(colors));
    control->packets = 1 + sizeof(*strip) / sizeof(app_runos_board_packet);
    strip->vertex = (app_runos_board_program){.count = 4, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}},
        {46, 50, 9, 0, {{16, 0xe4}}},     /* mova a0.xw, c0 -> (-2, 3) */
        {1, 49, 9, 0, {{15, 0xe4, 0, 3}}}, /* c[255 + a0.x] -> c253 */
        {1, 49, 6, 0, {{9, 0xe4, 0, 9}}}   /* c[249 + a0.w] -> c252 */
    }};
    strip->pixel = (app_runos_board_program){.count = 1, .code = {{1, 48, 15, 0, {{12, 0xe4}}}}};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 16);
    lib_test_assert(pixels[6] == 0xffff8000u);

    /* c[-2] and c[258] read zero. Populate both wrap targets to catch masking. */
    lib_memory_copy(strip->vertex_constants[254 - 32], colors[1], sizeof(colors[1]));
    lib_memory_copy(strip->constants[0][2], colors[0], sizeof(colors[0]));
    strip->vertex.code[2].source[0].slot = 16;
    strip->vertex.code[2].source[0].slot_hi = 2;
    strip->vertex.code[3].source[0].slot = 15;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 17);
    lib_test_assert(pixels[6] == 0);

    strip->vertex.code[1].saturate = 1;
    app_runos_test_machine_gpu_reject(engine);
    strip->vertex.code[1].saturate = 0;
    strip->vertex.code[2].source[0].slot_hi = 10; /* aL outside LOOP. */
    app_runos_test_machine_gpu_reject(engine);
    strip->vertex.code[2].source[0].slot_hi = 4; /* a0.y was never written. */
    app_runos_test_machine_gpu_reject(engine);
    strip->vertex.code[2].source[0].slot_hi = 2;
    strip->pixel.code[0].source[0].slot = 16;
    strip->pixel.code[0].source[0].slot_hi = 2;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[0].source[0].slot_hi = 0;
    strip->vertex.count = 3;
    control->packets = 1 + APP_RUNOS_BOARD_COMPACT_BYTES / sizeof(app_runos_board_packet);
    app_runos_test_machine_gpu_reject(engine);
}

static void app_runos_test_machine_gpu_texture(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const float coords[] = {0.75f, 0, 0, 2};
    const float color[][4] = {{0, 1, 1, 1}, {0, 0, 0, 0}};
    lib_memory_copy(strip->constants[0], coords, sizeof(coords));
    lib_memory_copy(strip->constants[1], color, sizeof(color));
    strip->count = 1;
    strip->vertex = (app_runos_board_program){.count = 2, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}},
        {1, 49, 15, 0, {{16, 0xe4}}}
    }};
    strip->pixel = (app_runos_board_program){.count = 3, .code = {
        {1, 0, 15, 0, {{17, 0xe4}}},
        {65, 12, 15, 0, {{0}}},
        {1, 48, 15, 0, {{16, 0xe4}}}
    }};
    /* TEXKILL tests only xyz. Negative w and zero yz must survive without a sampler. */
    strip->constants[0][0][3] = 0xbf800000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 18);
    lib_test_assert(pixels[6] == 0xff00ffffu);
    strip->constants[0][0][3] = 0x40000000u;
    for (unsigned i = 0; i < 3; ++i) {
        lib_u32 *component = i ? &strip->constants[1][1][i] : &strip->constants[0][0][i];
        const lib_u32 saved = *component;
        *component = 0xbf800000u;
        strip->pixel.code[1].destination = i ? 0 : 12; /* t0.x and r0.yz */
        pixels[6] = 0xffabcdefu;
        app_runos_test_machine_gpu_submit(engine);
        app_runos_test_machine_gpu_finish(engine, 19 + i);
        lib_test_assert(pixels[6] == 0xffabcdefu);
        *component = saved;
    }
    strip->pixel.code[1].mask = 7;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[1].mask = 15;
    strip->pixel.code[1].saturate = 1;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[1].saturate = 0;
    strip->pixel.code[1].destination = 20;
    app_runos_test_machine_gpu_reject(engine);

    /* Projected u = 0.375 selects texel zero. A bias of two on a single
     * mip leaves u = 0.75 and selects the second texel. */
    control->render.operand = 80;
    control->render.source_pitch = 8;
    control->render.source_width = 2;
    control->render.source_height = 1;
    pixels[20] = 0xff123456u;
    pixels[21] = 0xff876543u;
    strip->pixel = (app_runos_board_program){.count = 2, .code = {
        {66, 0, 15, 0, {{12, 0xe4, 0, 0}, {1, 0, 0, 0}}},
        {1, 48, 15, 0, {{0, 0xe4}}}
    }};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 22);
    lib_test_assert(pixels[6] == pixels[20]);
    strip->pixel.code[0].source[1].slot = 2;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 23);
    lib_test_assert(pixels[6] == pixels[21]);
    strip->pixel.code[0].saturate = 1;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[0].saturate = 0;
    strip->pixel.code[0].source[1].slot = 3;
    app_runos_test_machine_gpu_reject(engine);
}

static void app_runos_test_machine_gpu_interpolators(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const float diffuse[] = {-1, 2, 0, 0}, specular[] = {0.5f, 0, 0.5f, 1};
    const float uv[] = {0.75f, 0.5f, 0.25f, 1};
    strip->count = 1;
    control->packets = 1 + APP_RUNOS_BOARD_WIDE_BYTES / sizeof(app_runos_board_packet);
    lib_memory_copy(strip->extra_inputs[0][0], diffuse, sizeof(diffuse));
    lib_memory_copy(strip->extra_inputs[0][12], specular, sizeof(specular));
    lib_memory_copy(strip->extra_inputs[0][13], uv, sizeof(uv));
    strip->vertex = (app_runos_board_program){.count = 4, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}},
        {1, 58, 15, 0, {{16, 0xe4, 0, 1}}}, /* oD0 = v2 */
        {1, 59, 15, 0, {{28, 0xe4, 0, 1}}}, /* oD1 = v14 */
        {1, 57, 15, 0, {{29, 0xe4, 0, 1}}}  /* oT7 = v15 */
    }};
    /* Vertex color clamps and the v1.w reset precede pixel arithmetic. */
    strip->pixel = (app_runos_board_program){.count = 3, .code = {
        {2, 0, 15, 0, {{23, 0xe4, 0, 1}, {24, 0xe4, 0, 1}}},
        {1, 48, 9, 0, {{0, 0xe4}}},
        {3, 48, 6, 0, {{0, 0xe4}, {22, 0xe4, 0, 1}}}
    }};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 24);
    lib_test_assert(pixels[6] == 0x00808040u);
    strip->pixel.code[0].source[1].slot = 25; /* v2 is not a PS colour. */
    app_runos_test_machine_gpu_reject(engine);

    /* Project a high texture coordinate using the same single sampler. */
    strip->pixel = (app_runos_board_program){.count = 3, .code = {
        {65, 19, 15, 0, {{0}}},
        {66, 0, 15, 0, {{22, 0xe4, 0, 1}, {1, 0, 0, 0}}},
        {1, 48, 15, 0, {{0, 0xe4}}}
    }};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 25);
    lib_test_assert(pixels[6] == pixels[21]);
    strip->extra_inputs[0][13][2] = 0xbf800000u;
    pixels[6] = 0xff1234abu;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 26);
    lib_test_assert(pixels[6] == 0xff1234abu);
    strip->vertex.code[3].source[0].slot = 30; /* v16 */
    app_runos_test_machine_gpu_reject(engine);
    strip->vertex.code[3].source[0].slot = 29;
    control->packets = 1 + APP_RUNOS_BOARD_EXTENDED_BYTES / sizeof(app_runos_board_packet);
    app_runos_test_machine_gpu_reject(engine);
}

static void app_runos_test_machine_gpu_loops(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const float colors[][4] = {{0.125f, 0, 0, 0.125f}, {0, 0.25f, 0, 0.125f}, {0, 0, 0.25f, 0}};
    lib_memory_copy(strip->vertex_constants[253 - 32], colors, sizeof(colors));
    control->packets = 1 + APP_RUNOS_BOARD_EXTENDED_BYTES / sizeof(app_runos_board_packet);
    strip->count = 1;
    strip->vertex = (app_runos_board_program){.count = 14, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}},
        {1, 0, 15, 0, {{13, 0xe4}}}, /* v1 = 0 */
        {27, 7, 2, 254, {{255, 1}}}, /* LOOP aL = 254, 253 */
        {27, 1, 2},                 /* REP twice with the enclosing aL */
        {2, 0, 15, 0, {{0, 0xe4}, {16, 0xe4, 0, 10}}},
        {29},
        {27, 1, 1, 1, {{0, 1}}},
        {2, 0, 4, 0, {{0, 0xe4}, {14, 0xe4, 0, 11}}}, /* c[254 + 1] */
        {29},
        {2, 0, 8, 0, {{0, 0xe4}, {16, 0xe4, 0, 10}}}, /* restored aL */
        {29},
        {27, 0, 0}, {29},
        {1, 49, 15, 0, {{0, 0xe4}}}
    }};
    strip->pixel = (app_runos_board_program){.count = 1, .code = {{1, 48, 15, 0, {{12, 0xe4}}}}};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 27);
    lib_test_assert(pixels[6] == 0xbf408080u);
    strip->vertex.code[2].mask = 0; /* Skip both nested loops and the alpha add. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 28);
    lib_test_assert(pixels[6] == 0);
    strip->vertex.code[2].destination = 6; /* Even a skipped body must balance. */
    app_runos_test_machine_gpu_reject(engine);
    strip->vertex.code[2].destination = 7;
    strip->vertex.code[2].source[0].swizzle = 0; /* REP cannot supply aL. */
    app_runos_test_machine_gpu_reject(engine);

    strip->vertex = (app_runos_board_program){.count = 4, .code = {
        {27, 1, 0}, {46, 50, 1, 0, {{16, 0xe4}}}, {29},
        {1, 48, 15, 0, {{16, 0xe4, 0, 2}}}
    }};
    app_runos_test_machine_gpu_reject(engine); /* MOVA never ran. */
    strip->vertex = (app_runos_board_program){.count = 5, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}}, {27, 2, 255}, {27, 0, 255}, {29}, {29}
    }};
    app_runos_test_machine_gpu_reject(engine); /* Headers + ENDs exceed 65535. */
    strip->vertex.code[1].mask = 1;
    strip->vertex.count = 4;
    app_runos_test_machine_gpu_reject(engine); /* Missing outer END. */
    strip->vertex = (app_runos_board_program){.count = 11, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}}, {27, 8, 1}, {27, 6, 1}, {27, 4, 1}, {27, 2, 1},
        {27, 0, 1}, {29}, {29}, {29}, {29}, {29}
    }};
    app_runos_test_machine_gpu_reject(engine); /* Five nested frames. */
    strip->vertex.count = 1;
    strip->pixel = (app_runos_board_program){.count = 3, .code = {
        {27, 1, 1}, {1, 48, 15, 0, {{16, 0xe4}}}, {29}
    }};
    app_runos_test_machine_gpu_reject(engine); /* No loops in ps_2_0. */
}

/* Sample slots 0 and 15 at the same coordinates and multiply all four channels. */
static const app_runos_board_program app_runos_test_machine_gpu_modulate = {.count = 3, .code = {
    {66, 0, 15, 0, {{12, 0xe4}}},
    {66, 1, 15, 0, {{12, 0xe4}, {0, 15}}},
    {5, 48, 15, 0, {{0, 0xe4}, {1, 0xe4}}}
}};

static void app_runos_test_machine_gpu_samplers(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    control->packets = 1 + sizeof(*strip) / sizeof(app_runos_board_packet);
    control->render.operand = 80;
    control->render.source_pitch = 4;
    control->render.source_width = control->render.source_height = 1;
    pixels[20] = 0x8040ff80u;
    pixels[21] = 0x00ff6000u;
    strip->textures[14] = (app_runos_board_texture){84, 4, 1, 1, 3, 3, 1, 1, 1};
    strip->vertex = (app_runos_board_program){.count = 2, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}}, {1, 49, 15, 0, {{13, 0xe4}}}
    }};
    strip->pixel = app_runos_test_machine_gpu_modulate;
    /* Only the high slot is XRGB. Modulation must preserve s0 alpha. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 29);
    lib_test_assert(pixels[6] == 0x80406000u);
    for (unsigned i = 1; i < 15; ++i) lib_test_assert(!engine->gpu.input[i].view);

    strip->pixel.count = 1;
    strip->pixel.code[0].destination = 48;
    strip->pixel.code[0].source[1].swizzle = 15;
    control->render.source_width = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 30);
    lib_test_assert(pixels[6] == 0xffff6000u);
    strip->pixel.code[0].source[1].swizzle = 0;
    control->render.source_width = 1;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 31);
    lib_test_assert(pixels[6] == pixels[20] && !engine->gpu.input[15].view);

    strip->pixel.code[0].source[1].swizzle = 16;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[0].source[1].swizzle = 14; /* No such binding. */
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[0].source[1].swizzle = 15;
    control->packets = 1 + APP_RUNOS_BOARD_WIDE_BYTES / sizeof(app_runos_board_packet);
    app_runos_test_machine_gpu_reject(engine); /* No access to a previous draw's descriptors. */
}

static void app_runos_test_machine_gpu_calls(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const float colors[][4] = {{0.125f, 0, 0, 0.25f}, {0, 0.25f, 0.5f, 0.125f}};
    const app_runos_board_instruction mov = {1, 0, 15, 0, {{0, 0xe4, 0, 0}}};
    const app_runos_board_instruction ret = {.opcode = 28};
    lib_memory_copy(strip->vertex_constants[253 - 32], colors, sizeof(colors));
    control->packets = 1 + APP_RUNOS_BOARD_EXTENDED_BYTES / sizeof(app_runos_board_packet);
    /* Two call sites share a body too large to inline twice. The inner REP
     * uses the caller's aL. The uncalled last routine must not clear oT0. */
    strip->vertex = (app_runos_board_program){.count = 143, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}},
        {1, 0, 15, 0, {{13, 0xe4}}},
        {27, 2, 2, 253, {{1, 1}}}, {25, 8}, {25, 8}, {29},
        {1, 49, 15, 0, {{0, 0xe4}}}, {28},
        {27, 1, 1}, {2, 0, 15, 0, {{0, 0xe4}, {16, 0xe4, 0, 10}}}, {29}
    }};
    for (unsigned i = 11; i < APP_RUNOS_BOARD_INSTRUCTIONS; ++i) strip->vertex.code[i] = mov;
    for (unsigned i = 0; i < 76; ++i) strip->vertex_tail[i] = mov;
    strip->vertex_tail[76] = ret;
    strip->vertex_tail[77] = (app_runos_board_instruction){1, 49, 15, 0, {{13, 0xe4, 0, 0}}};
    strip->vertex_tail[78] = ret;
    strip->pixel = (app_runos_board_program){.count = 1, .code = {{1, 48, 15, 0, {{12, 0xe4}}}}};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 32);
    lib_test_assert(pixels[6] == 0xbf4080ffu);

    strip->vertex.code[2].mask = 255;
    app_runos_test_machine_gpu_reject(engine); /* Include repeated calls in the budget. */
    strip->vertex.code[2].mask = 2;
    strip->vertex.code[3].destination = 9;
    app_runos_test_machine_gpu_reject(engine); /* Interior target. */
    strip->vertex.code[3].destination = 143;
    app_runos_test_machine_gpu_reject(engine); /* End of packet. */
    strip->vertex.code[3].destination = 8;
    strip->vertex.code[11] = (app_runos_board_instruction){.opcode = 25, .destination = 141};
    app_runos_test_machine_gpu_reject(engine); /* Nested CALL. */
    strip->vertex.code[11] = mov;
    strip->vertex.code[10] = ret;
    app_runos_test_machine_gpu_reject(engine); /* RET inside REP. */
    strip->vertex = (app_runos_board_program){.count = 20, .code = {{1, 48, 15, 0, {{12, 0xe4}}}}};
    for (unsigned i = 1; i <= 17; ++i) strip->vertex.code[i] = (app_runos_board_instruction){.opcode = 25, .destination = 19};
    strip->vertex.code[18] = strip->vertex.code[19] = ret;
    app_runos_test_machine_gpu_reject(engine); /* Seventeenth CALL. */
}

static void app_runos_test_machine_gpu_scalars(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const float color[] = {0.25f, 0.5f, 0.75f, 1};
    control->packets = 1 + APP_RUNOS_BOARD_COMPACT_BYTES / sizeof(app_runos_board_packet);
    strip->count = 1;
    lib_memory_copy(strip->constants[0][0], color, sizeof(color));
    strip->vertex = (app_runos_board_program){.count = 4, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}},
        {1, 49, 15, 0, {{16, 0xe4}}},
        {1, 60, 1, 0, {{16, 0}}},    /* oFog */
        {1, 61, 1, 0, {{16, 0xff}}}  /* oPts */
    }};
    strip->pixel = (app_runos_board_program){.count = 2, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}},
        {1, 62, 1, 0, {{12, 0x55}}}  /* oDepth */
    }};
    /* No depth buffer or fog blend. Only the single point changes color. */
    pixels[7] = 0xff123456u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 33);
    lib_test_assert(pixels[6] == 0xff4080bfu && pixels[7] == 0xff123456u);
    strip->pixel.count = 3;
    strip->pixel.code[2] = strip->pixel.code[1];
    app_runos_test_machine_gpu_reject(engine); /* Multiple depth writes. */
    strip->pixel.count = 2;
    strip->pixel.code[1].source[0].swizzle = 0xe4;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[1].source[0].swizzle = 0x55;
    strip->pixel.code[1].opcode = 2;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[1].opcode = 1;
    strip->pixel.code[1].mask = 2;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[1].mask = 1;
    strip->pixel.code[1].destination = 60;
    app_runos_test_machine_gpu_reject(engine);
    strip->pixel.code[1].destination = 62;
    strip->vertex.code[3].destination = 62;
    app_runos_test_machine_gpu_reject(engine);
    strip->vertex.code[3].destination = 61;
    strip->vertex.code[2].mask = 15;
    app_runos_test_machine_gpu_reject(engine);
}

static void app_runos_test_machine_gpu_fog(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_strip *strip = &engine->display.control.strip;
    const float color[] = {1, 0, 0, 0.25f};
    app_runos_test_machine_gpu_strip(strip);
    strip->state.x = 0;
    strip->state.width = 4;
    strip->state.fog = 0xff0040ffu;
    lib_memory_copy(strip->constants[0][0], color, sizeof(color));
    strip->inputs[1][1][0] = strip->inputs[3][1][0] = 0x3f800000u;
    strip->vertex = (app_runos_board_program){.count = 3, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}},
        {1, 59, 15, 0, {{16, 0xe4}}}, /* oD1 = red, alpha .25 */
        {1, 60, 1, 0, {{13, 0}}}      /* oFog = 0 at left, 1 at right */
    }};
    lib_memory_copy(strip->constants[1][0], color, sizeof(color));
    strip->pixel = (app_runos_board_program){.count = 2, .code = {
        {1, 48, 7, 0, {{24, 0xe4, 0, 1}}}, /* oC0.rgb = v1.rgb */
        {2, 48, 8, 0, {{24, 0xff, 0, 1}, {16, 0xff}}} /* alpha = v1.w + .25 */
    }};
    /* Pixel centers x=1,2 give fog factors .25 and .5. The PS reads
     * zero in v1.w, and fog preserves the resulting .25 output alpha. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 34);
    lib_test_assert(pixels[6] == 0x404030bfu && pixels[7] == 0x40802080u);
    strip->state.fog = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 35);
    lib_test_assert(pixels[6] == 0x40ff0000u && pixels[7] == pixels[6]);
}

static void app_runos_test_machine_gpu_depth(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_strip *strip = &engine->display.control.strip;
    app_runos_test_machine_gpu_strip(strip);
    strip->state.depth_offset = 88;
    strip->state.depth_pitch = 12;
    strip->state.depth_func = 5; /* GREATER */
    strip->state.depth_write = 1;
    strip->pixel = (app_runos_board_program){.count = 2, .code = {
        {1, 48, 15, 0, {{17, 0xe4}}},
        {1, 62, 1, 0, {{17, 0}}} /* oDepth = 1 despite zero vertex Z */
    }};
    /* D16 rows at words 22, 25, 28, 31. Only x=1 on the first
     * clipped row and x=2 on the second have less than full depth. */
    pixels[6] = pixels[7] = pixels[11] = pixels[12] = 0;
    pixels[25] = 0x00001111u;
    pixels[26] = 0x2222ffffu;
    pixels[28] = 0xffff3333u;
    pixels[29] = 0x44440000u;
    app_runos_test_machine_gpu_submit(engine);
    pixels[25] = 0x00005555u; /* Adjacent packed pixel outside the scissor. */
    pixels[27] = 0x12345678u;
    app_runos_test_machine_gpu_finish(engine, 36);
    lib_test_assert(pixels[6] == 0xffffffffu && !pixels[7] && !pixels[11] && pixels[12] == 0xffffffffu);
    lib_test_assert(pixels[25] == 0xffff5555u && pixels[26] == 0x2222ffffu &&
        pixels[27] == 0x12345678u && pixels[28] == 0xffff3333u && pixels[29] == 0x4444ffffu);

    /* Reload guest changes, test interpolated Z and inhibit writes. */
    pixels[26] = 0x22220000u;
    strip->state.depth_func = 2; /* LESS */
    strip->state.depth_write = 0;
    strip->pixel.count = 1;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 37);
    lib_test_assert(!pixels[7] && pixels[11] == 0xffffffffu);
    lib_test_assert(pixels[25] == 0xffff5555u && pixels[26] == 0x22220000u &&
        pixels[28] == 0xffff3333u && pixels[29] == 0x4444ffffu);
    strip->state.depth_func = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 38);
    lib_test_assert(pixels[7] == 0xffffffffu && pixels[26] == 0x22220000u);
}

static void app_runos_test_machine_gpu_clipped_stretch(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    control->strip.count = 0;
    control->render = (app_runos_board_render){
        .offset = 4, .pitch = 24, .rows = 1, .operand = 64,
        .source_pitch = 12, .source_width = 3, .source_height = 2,
        .clip = {.x = 1, .y = 2, .width = 5, .height = 3}
    };
    for (lib_u32 i = 16; i < 22; ++i) pixels[i] = 0xff000000u | i;
    app_runos_test_machine_gpu_submit(engine);
    pixels[0] = 1;
    pixels[5] = 2;
    app_runos_test_machine_gpu_finish(engine, 39);
    /* Last row of the whole 5x3 image samples columns 0,0,1,2,2.
     * Scaling the visible four pixels separately would sample 0,1,1,2. */
    lib_test_assert(pixels[0] == 1 && pixels[5] == 2);
    lib_test_assert(pixels[1] == pixels[19] && pixels[2] == pixels[20] &&
        pixels[3] == pixels[21] && pixels[4] == pixels[21]);
}

static void app_runos_test_machine_gpu_linear(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    control->render = (app_runos_board_render){
        .pitch = 16, .rows = 4, .operand = 64,
        .source_pitch = 8, .source_width = 2, .source_height = 2,
        .opaque = LIB_TRUE, .linear = LIB_TRUE
    };
    pixels[16] = 0;
    pixels[17] = 0x00c00000u;
    pixels[18] = 0x0000a000u;
    pixels[19] = 0x00c0a000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 40);
    /* Pixel centers at the edges clamp. Interior weights are 1/4 and 3/4. */
    lib_test_assert(pixels[0] == 0xff000000u && pixels[3] == 0xffc00000u &&
        pixels[12] == 0xff00a000u && pixels[15] == 0xffc0a000u);
    lib_test_assert(pixels[5] == 0xff302800u && pixels[10] == 0xff907800u);
    control->render.opaque = LIB_FALSE;
    pixels[17] = 0xc0c00000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 41);
    lib_test_assert(pixels[5] == 0x24302800u && pixels[10] == 0x24907800u);
    control->render.linear = LIB_FALSE;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 42);
    lib_test_assert(!pixels[5] && pixels[6] == pixels[17] && pixels[10] == pixels[19]);
    struct ID3D11Texture2D *full = engine->gpu.target.surface;
    /* Minify 8x2 to 4x1. The first 2x2 footprint averages 0,16,128,144. */
    control->render.linear = LIB_TRUE;
    control->render.rows = 1;
    control->render.source_width = 8;
    control->render.source_pitch = 32;
    for (lib_u32 i = 0; i < 16; ++i) pixels[16 + i] = 0xff000000u | (i << 4);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 43);
    lib_test_assert(engine->gpu.target.surface == full && engine->gpu.target.height == 4);
    lib_test_assert(pixels[0] == 0xff000048u && pixels[3] == 0xff0000a8u);
}

static void app_runos_test_machine_gpu_bias(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    control->render = (app_runos_board_render){.pitch = 20, .rows = 4};
    control->packets = 1 + APP_RUNOS_BOARD_EXTENDED_BYTES / sizeof(app_runos_board_packet);
    app_runos_test_machine_gpu_strip(strip);
    strip->state.depth_offset = 88;
    strip->state.depth_pitch = 12;
    strip->state.depth_func = 8; /* ALWAYS */
    strip->state.depth_write = 1;
    strip->pixel = (app_runos_board_program){.count = 1, .code = {
        {1, 48, 15, 0, {{17, 0xe4}}},
        {1, 62, 1, 0, {{17, 0}}} /* optional oDepth = 1 */
    }};
    /* Z decreases from 1 to 0 down four rows. At y=1, Z=.75 and
     * max(|dz/dx|, |dz/dy|)=.25. D16 x=1 is the high halfword. */
    strip->inputs[0][0][2] = strip->inputs[1][0][2] = 0x3f800000u;
    strip->depth_bias = 0.0625f;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 44);
    lib_test_assert((pixels[25] >> 16) == 0xcfffu);
    strip->depth_bias = -0.5f;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 45);
    lib_test_assert((pixels[25] >> 16) == 0x4000u);
    strip->pixel.count = 2;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 46);
    lib_test_assert((pixels[25] >> 16) == 0xffffu);
    strip->pixel.count = 1;
    strip->depth_bias = 0;
    strip->slope_bias = 1;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 47);
    lib_test_assert((pixels[28] >> 16) == 0xbfffu); /* y=2 adds .25 to .5 */
    /* Only the prefix is valid. Leave both bias values in the discarded tail. */
    control->packets = 1 + APP_RUNOS_BOARD_COMPACT_BYTES / sizeof(app_runos_board_packet);
    strip->depth_bias = 0.125f;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 48);
    lib_test_assert((pixels[25] >> 16) == 0xbfffu);
}

static void app_runos_test_machine_gpu_stencil(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    control->render = (app_runos_board_render){.pitch = 20, .rows = 4};
    control->packets = 1 + APP_RUNOS_BOARD_EXTENDED_BYTES / sizeof(app_runos_board_packet);
    app_runos_test_machine_gpu_strip(strip);
    strip->state.depth_offset = 88;
    strip->state.depth_pitch = 20;
    strip->state.depth_func = 8; /* ALWAYS, stencil writes only */
    strip->pixel = (app_runos_board_program){.count = 1, .code = {{1, 48, 15, 0, {{17, 0xe4}}}}};
    strip->stencil = (app_runos_board_stencil){
        .d24s8 = 1, .enabled = 1, .reference = 0xa5, .read_mask = 0xf0, .write_mask = 0x0f,
        .two_sided = 1,
        .front = {2, 5, 3, 3}, /* ZERO, DECRSAT, REPLACE, EQUAL */
        .back = {1, 1, 6, 8}   /* KEEP, KEEP, INVERT, ALWAYS */
    };
    pixels[6] = pixels[7] = 0;
    pixels[28] = 0xa1123456u;
    pixels[29] = 0xb3654321u;
    app_runos_test_machine_gpu_submit(engine);
    pixels[27] = 0x88888888u;
    app_runos_test_machine_gpu_finish(engine, 49);
    lib_test_assert(pixels[6] == 0xffffffffu && !pixels[7] && pixels[27] == 0x88888888u);
    lib_test_assert(pixels[28] == 0xa5123456u && pixels[29] == 0xb0654321u);

    strip->state.depth_func = 1; /* NEVER takes the Z-fail operation after stencil passes. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 50);
    lib_test_assert(pixels[28] == 0xa4123456u && pixels[29] == 0xb0654321u);

    /* Reflect X to reverse winding and use the counterclockwise operations. */
    for (unsigned i = 0; i < 4; ++i) strip->inputs[i][0][0] ^= 0x80000000u;
    strip->state.depth_func = 8;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 51);
    lib_test_assert(pixels[28] == 0xab123456u && pixels[29] == 0xbf654321u);
    strip->stencil.two_sided = 0;
    strip->state.depth_write = 1;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 52);
    lib_test_assert(pixels[28] == 0xa5000000u && pixels[29] == 0xb0654321u);

    /* Read-only stencil tests color without scheduling a surface writeback. */
    strip->state.depth_write = 0;
    strip->stencil.write_mask = 0;
    pixels[6] = pixels[7] = 0;
    app_runos_test_machine_gpu_submit(engine);
    pixels[28] = 0xc0222222u;
    app_runos_test_machine_gpu_finish(engine, 53);
    lib_test_assert(pixels[6] == 0xffffffffu && !pixels[7] && pixels[28] == 0xc0222222u);

    /* Same target extent and pitch. The compact D16 draw ignores the old stencil. */
    control->packets = 1 + APP_RUNOS_BOARD_COMPACT_BYTES / sizeof(app_runos_board_packet);
    strip->state.depth_write = 1;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 54);
    lib_test_assert(pixels[27] == 0x00008888u && pixels[28] == 0xc0220000u);
}

static void app_runos_test_machine_gpu_sample(app_runos_board_control *control,
    lib_u32 side, lib_u32 pitch, float coord)
{
    app_runos_board_strip *strip = &control->strip;
    const float uv[] = {coord, coord, 0, 1};
    control->packets = 1 + sizeof(*strip) / sizeof(app_runos_board_packet);
    control->render = (app_runos_board_render){
        .pitch = 20, .rows = 4, .operand = 80, .source_pitch = pitch, .source_width = side, .source_height = side
    };
    app_runos_test_machine_gpu_strip(strip);
    lib_memory_copy(strip->constants[0][0], uv, sizeof(uv));
    strip->vertex = (app_runos_board_program){.count = 2, .code = {
        {1, 48, 15, 0, {{12, 0xe4}}}, {1, 49, 15, 0, {{16, 0xe4}}}
    }};
    strip->pixel = app_runos_test_machine_gpu_modulate;
    strip->pixel.count = 1;
    strip->pixel.code[0].destination = 48;
}

static void app_runos_test_machine_gpu_luma(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    app_runos_test_machine_gpu_sample(control, 2, 8, 0.75f);
    /* Same 2x2 extent and row pitch. Texel (1,1) is byte 9 for L8 and
     * word 3 for XRGB. Only luminance is replicated across channels. */
    pixels[22] = 0x80406c20u;
    pixels[23] = 0x00ff0000u;
    pixels[26] = 0x00203c10u;
    pixels[27] = 0x0000ff00u;
    strip->state.source_xrgb = APP_RUNOS_BOARD_L8;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 55);
    lib_test_assert(pixels[6] == 0xff6c6c6cu);
    strip->pixel.count = 3;
    strip->pixel.code[0].destination = 0;
    strip->textures[14] = (app_runos_board_texture){96, 8, 2, 2, 3, 3, 1, 1, APP_RUNOS_BOARD_XRGB};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 56);
    lib_test_assert(pixels[6] == 0xff006c00u);
    strip->state.source_xrgb = APP_RUNOS_BOARD_XRGB;
    strip->textures[14].xrgb = APP_RUNOS_BOARD_L8;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 57);
    lib_test_assert(pixels[6] == 0xff3c0000u);
}

static void app_runos_test_machine_gpu_blocks(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    /* Texel (6,6) is index 10 of block (1,1). Leave one block of padding
     * per row. The selected block begins at word 28 for BC1, 36 otherwise. */
    app_runos_test_machine_gpu_sample(control, 8, 24, 0.8125f);
    strip->state.source_xrgb = APP_RUNOS_BOARD_BC1;
    pixels[28] = 0xf8000000u;
    pixels[29] = 1u << 20; /* Red endpoint. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 58);
    lib_test_assert(pixels[6] == 0xffff0000u);
    pixels[29] = 3u << 20; /* Transparent selector in three-color mode. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 59);
    lib_test_assert(!pixels[6]);

    control->render.source_pitch = 48;
    strip->state.source_xrgb = APP_RUNOS_BOARD_BC2;
    pixels[36] = 0;
    pixels[37] = 0xau << 8; /* Explicit four-bit alpha. */
    pixels[38] = 0x07e0u;
    pixels[39] = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 60);
    lib_test_assert(pixels[6] == 0xaa00ff00u);

    strip->state.source_xrgb = APP_RUNOS_BOARD_BC3;
    pixels[36] = 0x4070u;
    pixels[37] = 1u << 14; /* Alpha endpoint 1 at bit 16 + 10 * 3. */
    pixels[38] = 0x001fu;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 61);
    lib_test_assert(pixels[6] == 0x400000ffu);
}

static void app_runos_test_machine_gpu_mips(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    app_runos_test_machine_gpu_sample(control, 8, 24, 0.5f);
    /* Two padded rows of BC1 red, then green 4x4, blue 2x2, white 1x1.
     * Small levels still occupy a whole block. */
    const lib_u32 chain[] = {
        0xf800u, 0, 0xf800u, 0, 0, 0, 0xf800u, 0, 0xf800u, 0, 0, 0,
        0x07e0u, 0, 0x001fu, 0, 0xffffu, 0
    };
    lib_memory_copy(pixels + 20, chain, sizeof(chain));
    strip->state.source_xrgb = APP_RUNOS_BOARD_BC1 | (3u << 4);
    strip->state.address_u = 3u | (2u << 4);
    strip->state.min_filter = 1u | (1u << 4);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 62);
    lib_test_assert(pixels[6] == 0xff0000ffu);

    /* Hardware anisotropy with the minimum LOD set to the smallest level. */
    strip->state.min_filter = 3u | (2u << 4);
    strip->state.mag_filter = 3u | (1u << 4);
    strip->state.address_u = 3u | (3u << 4);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 63);
    lib_test_assert(pixels[6] == 0xffffffffu);

    /* Identical extent and format with two levels must drop the old tail. */
    strip->state.source_xrgb = APP_RUNOS_BOARD_BC1 | (1u << 4);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 64);
    lib_test_assert(pixels[6] == 0xff00ff00u);

    /* One texel per pixel with a half-level bias mixes red and green. */
    strip->state.x = 0;
    strip->state.width = 4;
    strip->state.address_u = 3;
    strip->state.min_filter = 2u | (2u << 4);
    strip->state.mag_filter = 2;
    strip->vertex.code[1].source[0].slot = 13;
    for (unsigned i = 0; i < 4; ++i) {
        strip->inputs[i][1][0] = (i & 1u) ? 0x3f000000u : 0;
        strip->inputs[i][1][1] = (i & 2u) ? 0x3f000000u : 0;
        strip->inputs[i][1][3] = 0x3f000000u;
    }
    strip->pixel = (app_runos_board_program){.count = 2, .code = {
        {66, 0, 15, 0, {{12, 0xe4}, {2}}},
        {1, 48, 15, 0, {{0, 0xe4}}}
    }};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 65);
    lib_test_assert(pixels[6] == 0xff808000u || pixels[6] == 0xff7f7f00u);
    strip->state.min_filter = 2; /* Mip filtering disabled despite shader bias. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 66);
    lib_test_assert(pixels[6] == 0xffff0000u);

    /* Reuse the same texture allocation after the guest replaces level 1. */
    pixels[32] = 0x001fu;
    strip->state.min_filter = 1u | (1u << 4);
    strip->state.address_u = 3u | (1u << 4);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 67);
    lib_test_assert(pixels[6] == 0xff0000ffu);
}

static void app_runos_test_machine_gpu_cube(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    static const float axes[APP_RUNOS_BOARD_CUBE_FACES][4] = {
        {1, 0, 0, 1}, {-1, 0, 0, 1}, {0, 1, 0, 1}, {0, -1, 0, 1}, {0, 0, 1, 1}, {0, 0, -1, 1}
    };
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    app_runos_test_machine_gpu_sample(control, 3, 12, 0);
    strip->state.source_xrgb = APP_RUNOS_BOARD_ARGB | APP_RUNOS_BOARD_CUBE | (1u << 4);
    /* Each face has a 3x3 base and 1x1 tail in subresource order. */
    for (unsigned face = 0; face < APP_RUNOS_BOARD_CUBE_FACES; ++face) {
        for (unsigned i = 0; i < 9; ++i) pixels[20 + face * 10 + i] = 0xff123400u | face;
        pixels[29 + face * 10] = 0xff678900u | face;
    }
    for (unsigned face = 0; face < APP_RUNOS_BOARD_CUBE_FACES; ++face) {
        lib_memory_copy(strip->constants[0][0], axes[face], sizeof(axes[face]));
        app_runos_test_machine_gpu_submit(engine);
        app_runos_test_machine_gpu_finish(engine, 68 + face);
        lib_test_assert(pixels[6] == (0xff123400u | face));
    }
    strip->state.min_filter = 1u | (1u << 4);
    strip->state.address_u = 3u | (1u << 4);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 74);
    lib_test_assert(pixels[6] == 0xff678905u);

    /* Same format, geometry and mip count, now bound as 2D in slot zero. */
    strip->state.source_xrgb = APP_RUNOS_BOARD_ARGB | (1u << 4);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 75);
    lib_test_assert(pixels[6] == 0xff678900u);

    /* Keep 2D in slot zero and sample the cube on the last sampler. */
    pixels[29] = 0xffffffffu;
    strip->textures[14] = (app_runos_board_texture){80, 12, 3, 3, 3, 3, 3u | (2u << 4), 3u | (1u << 4),
        APP_RUNOS_BOARD_ARGB | APP_RUNOS_BOARD_CUBE | (1u << 4)};
    strip->pixel = app_runos_test_machine_gpu_modulate;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 76);
    lib_test_assert(pixels[6] == 0xff123405u);
}

static void app_runos_test_machine_gpu_volume(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const float uvw[] = {0.25f, 0.25f, 1.125f, 1};
    app_runos_test_machine_gpu_sample(control, 2, 8, 0);
    lib_memory_copy(strip->constants[0][0], uvw, sizeof(uvw));
    strip->state.source_xrgb = APP_RUNOS_BOARD_ARGB | (2u << 4);
    strip->volume_depth = 4;
    /* 2x2x4, 1x1x2 and 1x1x1. Default W wrap maps 1.125 to slice 0. */
    pixels[20] = 0x80443322u;
    pixels[32] = 0xff210304u;
    pixels[36] = 0xff0000ffu;
    pixels[37] = 0xff00ff00u;
    pixels[38] = 0xffff0000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 77);
    lib_test_assert(pixels[6] == pixels[20]);
    strip->state.address_v = 3u | (3u << 4);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 78);
    lib_test_assert(pixels[6] == pixels[32]);
    for (unsigned level = 1; level <= 2; ++level) {
        strip->state.address_u = 3u | (level << 4);
        app_runos_test_machine_gpu_submit(engine);
        app_runos_test_machine_gpu_finish(engine, 78 + level);
        lib_test_assert(pixels[6] == pixels[36 + level]);
    }

    /* The same sampler slot returns to 2D with stale depth in the absent tail. */
    strip->state.address_u = 3;
    strip->state.source_xrgb = APP_RUNOS_BOARD_XRGB;
    pixels[32] = 0x00210304u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 81);
    lib_test_assert(pixels[6] == 0xff210304u);
    control->packets = 1 + APP_RUNOS_BOARD_COMPACT_BYTES / sizeof(app_runos_board_packet);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 82);
    lib_test_assert(pixels[6] == 0xff443322u);

    /* Padded L8 slices in the highest volume slot. Mirror maps W to slice 1. */
    control->packets = 1 + sizeof(*strip) / sizeof(app_runos_board_packet);
    strip->volume_depth = 0;
    pixels[20] = 0xffffffffu;
    pixels[40] = 0x11;
    pixels[42] = 0x79;
    strip->textures[14] = (app_runos_board_texture){160, 4, 2, 2, 3, 3u | (2u << 4), 1, 1,
        APP_RUNOS_BOARD_L8 | (2u << 8)};
    strip->pixel = app_runos_test_machine_gpu_modulate;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 83);
    lib_test_assert(pixels[6] == 0xff797979u);
}

static void app_runos_test_machine_gpu_signed(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    app_runos_test_machine_gpu_sample(control, 2, 4, 0.75f);
    /* Bias signed components into [0,1] before the UNORM target clamps them. */
    const float half[] = {0.5f, 0.5f, 0.5f, 0.5f};
    lib_memory_copy(strip->constants[1][0], half, sizeof(half));
    strip->pixel = (app_runos_board_program){.count = 2, .code = {
        {66, 0, 15, 0, {{12, 0xe4}}},
        {4, 48, 15, 0, {{0, 0xe4}, {16, 0xe4}, {16, 0xe4}}}
    }};
    strip->state.source_xrgb = APP_RUNOS_BOARD_V8U8;
    pixels[21] = 0x7f800000u; /* U=-128, V=127 in the second texel of row 1. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 84);
    lib_test_assert((pixels[6] & 0x00ffff00u) == 0x0000ff00u);

    control->render.source_pitch = 8;
    strip->state.source_xrgb = APP_RUNOS_BOARD_Q8W8V8U8;
    pixels[23] = 0x8140807fu; /* U=127, V=-128, W=64, Q=-127. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 85);
    lib_test_assert(pixels[6] == 0x00ff00c0u);
    strip->state.source_xrgb = APP_RUNOS_BOARD_V16U16;
    pixels[23] = 0x7fff8000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 86);
    lib_test_assert((pixels[6] & 0x00ffff00u) == 0x0000ff00u);
}

static void app_runos_test_machine_gpu_srgb(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    app_runos_test_machine_gpu_sample(control, 1, 4, 0);
    pixels[20] = 0x80808080u;
    /* Only the transfer function changes. Alpha stays linear. */
    for (unsigned i = 0; i < 3; ++i) {
        strip->state.address_v = 3u | (i == 1 ? APP_RUNOS_BOARD_SRGB_READ : 0);
        app_runos_test_machine_gpu_submit(engine);
        app_runos_test_machine_gpu_finish(engine, 87 + i);
        lib_test_assert(pixels[6] == (i == 1 ? 0x80373737u : pixels[20]));
    }
    /* Clamp W to the last XRGB slice with the sRGB bit set. */
    const float uvw[] = {0, 0, 1.25f, 1};
    lib_memory_copy(strip->constants[0][0], uvw, sizeof(uvw));
    strip->state.source_xrgb = APP_RUNOS_BOARD_XRGB;
    strip->state.address_v = 3u | (3u << 4) | APP_RUNOS_BOARD_SRGB_READ;
    strip->volume_depth = 2;
    pixels[21] = 0x008000ffu;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 90);
    lib_test_assert(pixels[6] == 0xff3700ffu);

    /* Red 16/31 decodes near 59/255. Alpha comes from the compressed block. */
    app_runos_test_machine_gpu_sample(control, 4, 8, 0);
    strip->state.address_v = 3u | APP_RUNOS_BOARD_SRGB_READ;
    for (unsigned i = 0; i < 3; ++i) {
        strip->state.source_xrgb = APP_RUNOS_BOARD_BC1 + i;
        control->render.source_pitch = i ? 16 : 8;
        pixels[20] = i ? 0xaau : 0x8000u;
        pixels[21] = 0;
        pixels[22] = 0x8000u;
        pixels[23] = 0;
        app_runos_test_machine_gpu_submit(engine);
        app_runos_test_machine_gpu_finish(engine, 91 + i);
        const lib_u32 red = (pixels[6] >> 16) & 255u;
        lib_test_assert(red >= 58 && red <= 60);
        lib_test_assert((pixels[6] & 0xff00ffffu) == (i ? 0xaa000000u : 0xff000000u));
    }
}

static void app_runos_test_machine_gpu_srgb_write(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    app_runos_test_machine_gpu_sample(control, 1, 4, 0);
    pixels[20] = 0x80808080u;
    pixels[6] = 0xff123456u;
    /* Encode red, keep alpha linear, preserve masked green and blue. */
    strip->state.write_mask = APP_RUNOS_BOARD_SRGB_WRITE | 9;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 94);
    lib_test_assert(pixels[6] == 0x80bc3456u);
    /* The same target and stale draw flags must not encode a stretch or clear. */
    strip->count = 0;
    strip->state.address_v |= APP_RUNOS_BOARD_SRGB_READ;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 95);
    lib_test_assert(pixels[6] == pixels[20]);
    control->render.source_width = 0;
    control->render.operand = 0xff123456u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 96);
    lib_test_assert(pixels[6] == 0xff123456u);
}

static void app_runos_test_machine_gpu_autogen(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    app_runos_test_machine_gpu_sample(control, 2, 8, 0.25f);
    strip->state.address_u = 3u | (1u << 4);
    strip->state.min_filter = 1u | (1u << 4);
    pixels[20] = pixels[21] = 0xff440000u;
    pixels[22] = pixels[23] = 0xff008800u;
    pixels[24] = 0xff0000ffu;
    /* A normal one-level view clamps to the base. The same base with
     * AUTOGEN must read the average, never the guest word after it. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 97);
    lib_test_assert(pixels[6] == pixels[20]);
    strip->state.address_v |= APP_RUNOS_BOARD_AUTOGEN;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 98);
    lib_test_assert(pixels[6] == 0xff224400u);
    pixels[22] = pixels[23] = 0xff000088u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 99);
    lib_test_assert(pixels[6] == 0xff220044u);

    /* The -Z base starts at guest word 40 but host subresource 10. */
    const float axis[] = {0, 0, -1, 1};
    lib_memory_copy(strip->constants[0][0], axis, sizeof(axis));
    strip->state.source_xrgb = APP_RUNOS_BOARD_CUBE | APP_RUNOS_BOARD_XRGB;
    pixels[40] = pixels[41] = 0x00000000u;
    pixels[42] = pixels[43] = 0x00884422u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 100);
    lib_test_assert(pixels[6] == 0xff442211u);
    strip->state.write_mask |= 16;
    app_runos_test_machine_gpu_reject(engine);
    strip->state.write_mask = 15;
    strip->state.source_xrgb = APP_RUNOS_BOARD_ARGB | (1u << 4);
    app_runos_test_machine_gpu_reject(engine); /* Cannot mix guest and generated levels. */
    strip->state.source_xrgb = APP_RUNOS_BOARD_L8;
    app_runos_test_machine_gpu_reject(engine);
    strip->state.source_xrgb = APP_RUNOS_BOARD_ARGB;
    strip->volume_depth = 2;
    app_runos_test_machine_gpu_reject(engine);
}

static void app_runos_test_machine_gpu_blend(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_draw_state *state = &control->strip.state;
    app_runos_test_machine_gpu_sample(control, 1, 4, 0);
    pixels[20] = 0x55123456u;
    pixels[6] = 0x99abcdefu;
    /* RGB copies the source. Reverse subtract evaluates alpha as
     * Ad - As * Ad, converting DESTCOLOR to DESTALPHA. */
    state->source = 2u | (9u << 4);
    state->destination = 1u | (2u << 4);
    state->operation = 1u | (3u << 4);
    state->blend = APP_RUNOS_BOARD_BLEND | APP_RUNOS_BOARD_SEPARATE_ALPHA;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 101);
    lib_test_assert(pixels[6] == 0x66123456u);

    /* Mask the only sample with blending disabled, then restore it. */
    pixels[6] = 0x99abcdefu;
    state->blend = APP_RUNOS_BOARD_SEPARATE_ALPHA | APP_RUNOS_BOARD_MASK_SAMPLE;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 102);
    lib_test_assert(pixels[6] == 0x99abcdefu);
    state->blend = APP_RUNOS_BOARD_SEPARATE_ALPHA;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 103);
    lib_test_assert(pixels[6] == pixels[20]);

    state->blend = APP_RUNOS_BOARD_BLEND;
    app_runos_test_machine_gpu_reject(engine); /* Unused high nibbles must be zero. */
    state->blend |= APP_RUNOS_BOARD_SEPARATE_ALPHA;
    state->source = 2;
    app_runos_test_machine_gpu_reject(engine); /* Missing alpha factor. */
    state->source = 2u | (2u << 4);
    state->operation = 1u | (6u << 4);
    app_runos_test_machine_gpu_reject(engine); /* Unknown alpha operation. */
    state->operation = 1u | (1u << 4);
    state->blend |= 8;
    app_runos_test_machine_gpu_reject(engine);

    /* Outside a mesh, constants need the extended packet. Values 11..13 are not factors. */
    state->blend = APP_RUNOS_BOARD_BLEND | APP_RUNOS_BOARD_SEPARATE_ALPHA;
    state->source = 14u | (15u << 4);
    state->destination = 1u | (1u << 4);
    control->packets = 1;
    app_runos_test_machine_gpu_reject(engine);
    control->packets = 1 + APP_RUNOS_BOARD_EXTENDED_BYTES / sizeof(app_runos_board_packet);
    state->source = 13u | (15u << 4);
    app_runos_test_machine_gpu_reject(engine);
    state->source = 14u | (15u << 4);
    control->strip.blend_factor = 0x40123456u;
    pixels[20] = 0xffffffffu;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, 104);
    lib_test_assert(pixels[6] == 0xbf123456u);
}

/* A padded upload must invalidate the previous packed picture even when
 * the packed bytes match again. Only the second row changes. */
static void app_runos_test_machine_gpu_refresh(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    const lib_u32 before = control->completed;
    control->strip.count = 0;
    control->render = (app_runos_board_render){.pitch = 20, .rows = 4, .operand = 80,
        .source_width = 1, .source_height = 2};
    pixels[20] = 0xff223344u;
    pixels[21] = 0xff445566u;
    pixels[22] = 0xff778899u;
    const lib_u32 pitches[] = {4, 4, 4, 8, 4, 4};
    for (unsigned i = 0; i < sizeof(pitches) / sizeof(pitches[0]); ++i) {
        control->render.source_pitch = pitches[i];
        if (i + 1 == sizeof(pitches) / sizeof(pitches[0])) pixels[21] ^= 1u;
        pixels[18] = 0;
        app_runos_test_machine_gpu_submit(engine);
        app_runos_test_machine_gpu_finish(engine, before + i + 1);
        lib_test_assert(pixels[18] == pixels[20 + pitches[i] / 4]);
    }
    /* Cycle more than the old eight views, then change the original
     * source while its view is inactive. A hit must still see the write. */
    struct ID3D11ShaderResourceView *original = engine->gpu.input[0].view;
    for (unsigned width = 2; width <= 12; ++width) {
        control->render.source_width = width;
        control->render.source_pitch = width * 4;
        app_runos_test_machine_gpu_submit(engine);
        app_runos_test_machine_gpu_finish(engine, before + 5 + width);
    }
    lib_test_assert(engine->gpu.recent[10].view == original);
    control->render.source_width = 1;
    control->render.source_pitch = 4;
    pixels[21] = 0xff102030u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 18);
    lib_test_assert(engine->gpu.input[0].view == original && pixels[18] == pixels[21]);

    /* The box starts at (2,1), including the entire changed texel. */
    control->render.source_width = control->render.source_height = 4;
    control->render.source_pitch = 16;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 19);
    pixels[26] ^= 0x00000100u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 20);
    lib_test_assert(pixels[7] == pixels[26]);
    lib_test_assert(!lib_memory_compare(engine->gpu.input[0].pixels, pixels + 20, 16 * 4));

    /* Distant changes on the next row expand both sides. */
    pixels[26] ^= 0x00000100u;
    pixels[28] ^= 0x00010000u;
    pixels[31] ^= 0x00000001u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 21);
    lib_test_assert(pixels[7] == pixels[26] && pixels[10] == pixels[28] && pixels[13] == pixels[31]);

    /* A packed L8 texel at (2,2) requires both byte and row offsets. */
    app_runos_test_machine_gpu_sample(control, 4, 4, 0.625f);
    control->strip.state.source_xrgb = APP_RUNOS_BOARD_L8;
    pixels[22] = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 22);
    pixels[22] = 0x00550000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 23);
    lib_test_assert(pixels[6] == 0xff555555u);
    lib_test_assert(!lib_memory_compare(engine->gpu.input[0].pixels, pixels + 20, 16));

    /* Same layout, different content. Revisit after a direct write. */
    original = engine->gpu.input[0].view;
    control->render.operand = 96;
    pixels[26] = 0x00660000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 24);
    lib_test_assert(engine->gpu.recent[0].view == original && pixels[6] == 0xff666666u);
    control->render.operand = 80;
    pixels[22] = 0x00770000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 25);
    lib_test_assert(engine->gpu.input[0].view == original && pixels[6] == 0xff777777u);

    control->render.source_pitch = 8;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 26);
    lib_test_assert(engine->gpu.recent[0].view == original);
    control->render.source_pitch = 4;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 27);
    lib_test_assert(engine->gpu.input[0].view == original && pixels[6] == 0xff777777u);
}

static void app_runos_test_machine_gpu_batch(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const lib_u32 before = control->completed;
    const lib_u32 bytes = APP_RUNOS_BOARD_COMPACT_BYTES + 2 * APP_RUNOS_BOARD_BATCH_STRIDE;
    lib_test_assert(app_runos_board_batch_count(bytes) == 2);
    lib_test_assert(!app_runos_board_batch_count(bytes - 36));
    lib_test_assert(!app_runos_board_batch_count(bytes - APP_RUNOS_BOARD_BATCH_STRIDE));
    app_runos_test_machine_gpu_strip(strip);
    control->render = (app_runos_board_render){.pitch = 16, .rows = 4};
    control->packets = 1 + bytes / sizeof(app_runos_board_packet);
    strip->vertex.count = 2;
    strip->vertex.code[1] = (app_runos_board_instruction){1,49,15,0,{{16,0xe4,0,1}}};
    strip->pixel = (app_runos_board_program){.count = 1, .code = {{1,48,15,0,{{12,0xe4}}}}};
    for (unsigned i = 0; i < 2; ++i) {
        float data[4][3][4] = {0};
        for (unsigned j = 0; j < 4; ++j) {
            lib_memory_copy(data[j][0], strip->inputs[j][0], sizeof(data[j][0]));
            data[j][2][i] = data[j][2][3] = 1.f;
        }
        lib_memory_copy((lib_u8 *)strip + APP_RUNOS_BOARD_COMPACT_BYTES +
            i * APP_RUNOS_BOARD_BATCH_STRIDE, data, sizeof(data));
    }
    for (unsigned i = 0; i < 16; ++i) pixels[i] = i;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 1);
    for (unsigned i = 0; i < 16; ++i)
        lib_test_assert(pixels[i] == (i == 5 || i == 6 || i == 9 || i == 10 ? 0xff00ff00u : i));
}

static void app_runos_test_machine_gpu_mesh(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const lib_u32 before = control->completed;
    const lib_u32 bytes = app_runos_board_mesh_bytes(60);
    float input[6][10][4] = {0};
    app_runos_test_machine_gpu_strip(strip);
    control->render = (app_runos_board_render){.pitch = 16, .rows = 4};
    control->packets = 1 + bytes / sizeof(app_runos_board_packet);
    strip->state.x = strip->state.clip = 0;
    strip->state.width = 4;
    strip->count = 3;
    strip->vertex.count = 2;
    strip->vertex.code[1] = (app_runos_board_instruction){1,49,15,0,{{23,0xe4,0,1}}};
    strip->pixel = (app_runos_board_program){.count = 1, .code = {{1,48,15,0,{{12,0xe4}}}}};
    for (unsigned i = 0; i < 6; ++i) {
        lib_memory_copy(input[i][0], strip->inputs[i < 3 ? i : 6 - i][0], sizeof(input[i][0]));
        input[i][9][1] = input[i][9][3] = 1.f;
    }
    strip->inputs[0][0][0] = 2;
    strip->inputs[0][0][1] = 10;
    lib_test_assert(app_runos_board_mesh_valid(strip, bytes));
    lib_test_assert(!app_runos_board_mesh_valid(strip, bytes - 36));
    lib_memory_copy((lib_u8 *)strip + APP_RUNOS_BOARD_COMPACT_BYTES, input, sizeof(input));
    for (unsigned i = 0; i < 16; ++i) pixels[i] = i;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 1);
    for (unsigned i = 0; i < 16; ++i) lib_test_assert(pixels[i] == 0xff00ff00u);
    strip->state.blend = APP_RUNOS_BOARD_BLEND;
    strip->state.source = 14;
    strip->state.destination = 1;
    strip->inputs[0][0][2] = 0x40123456u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 2);
    for (unsigned i = 0; i < 16; ++i) lib_test_assert(pixels[i] == 0x40003400u);
}

static void app_runos_test_machine_gpu_filter(app_runos_board_strip *strip)
{
    static const unsigned char taps[] = {0, 4, 5, 1, 6, 2, 7, 3};
    const float ones[4] = {1, 1, 1, 1};
    app_runos_board_instruction *ops = strip->pixel.code;
    strip->pixel.count = 26;
    for (unsigned char i = 0; i < 8; ++i) {
        unsigned char t = taps[i];
        ops[i] = (app_runos_board_instruction){1, i / 2, 1 + i % 2, 0,
            {{16 + i / 2, i % 2 ? 0xff : 0xaa, 0, 1}}};
        ops[i + 8] = (app_runos_board_instruction){66, t, 15, 0,
            {{t < 4 ? t : 12 + t, 0xe4, 0, t >= 4}}};
        ops[i + 16] = (app_runos_board_instruction){4, 0, 7, 0,
            {{17 + i, 0xe4, 0, 0}, {t, 0xe4, 0, 0}, {0, 0xe4, 0, 0}}};
    }
    ops[16] = (app_runos_board_instruction){5, 0, 7, 0, {{0, 0xe4, 0, 0}, {17, 0xe4, 0, 0}}};
    ops[24] = (app_runos_board_instruction){1, 0, 8, 0, {{16, 0, 0, 0}}};
    ops[25] = (app_runos_board_instruction){1, 48, 15, 0, {{0, 0xe4, 0, 0}}};
    static const float weights[8][4] = {{0}};
    lib_memory_copy(strip->constants[1], weights, sizeof(weights));
    lib_memory_copy(strip->constants[1][0], ones, sizeof(ones));
    lib_memory_copy(strip->constants[1][8], ones, sizeof(ones));
}

static void app_runos_test_machine_gpu_coverage(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const lib_u32 before = control->completed;
    const float transform[][4] = {
        {1,1,1,1}, {0.5f,0,0,-1.25f}, {0,-0.125f,0,1.0625f}, {0,0,1,0}, {0,0,0,1}
    };
    app_runos_test_machine_gpu_strip(strip);
    control->render = (app_runos_board_render){.pitch = 16, .rows = 16};
    strip->state.x = strip->state.clip = 0;
    strip->state.width = 4;
    strip->state.height = 16;
    strip->vertex.count = 4;
    for (unsigned i = 0; i < 4; ++i) {
        const float v[] = {i & 1 ? 4 : 0, i & 2 ? 8 : 6, 0.5f, 1};
        lib_memory_copy(strip->inputs[i][0], v, sizeof(v));
        strip->vertex.code[i] = (app_runos_board_instruction){9,48,1u << i,0,{{12,0xe4,0,0},{17+i,0xe4,0,0}}};
    }
    lib_memory_copy(strip->constants[0], transform, sizeof(transform));
    strip->pixel = (app_runos_board_program){.count = 1, .code = {{1,48,15,0,{{16,0xe4,0,0}}}}};
    lib_memory_copy(strip->constants[1], transform, sizeof(transform[0]));
    for (unsigned i = 0; i < 64; ++i) pixels[i] = i;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 1);
    lib_test_assert(engine->gpu.front.read_y == 5 && engine->gpu.front.read_rows == 5);
    for (unsigned i = 0; i < 64; ++i)
        lib_test_assert(pixels[i] == (i >= 24 && i < 32 ? 0xffffffffu : i));
    /* A position override invalidates the projected bounds. */
    strip->vertex.count = 5;
    strip->vertex.code[4] = (app_runos_board_instruction){1,48,2,0,{{12,0xe4,0,0}}};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 2);
    lib_test_assert(engine->gpu.front.read_rows == 16);
    /* Homogeneous expansion, projection and half-pixel adjustment.
     * Independent UV work between them must not affect coverage. */
    const float screen[][4] = {
        {1,0,0,0}, {0,0,1,0}, {0}, {0}, {0.5f,0,0,-1}, {0,-0.125f,0,1},
        {0,0,0,1}, {-0.25f,0.0625f,0,0}
    };
    lib_memory_copy(strip->constants[0], screen, sizeof(screen));
    strip->vertex = (app_runos_board_program){.count = 13, .code = {
        {4,0,15,0,{{12,0x24,0,0},{16,0x40,0,0},{16,0x15,0,0}}},
        {9,48,4,0,{{0,0xe4,0,0},{17,0xe4,0,0}}},
        [8] = {9,1,1,0,{{0,0xe4,0,0},{20,0xe4,0,0}}},
        {9,1,2,0,{{0,0xe4,0,0},{21,0xe4,0,0}}},
        {9,0,1,0,{{0,0xe4,0,0},{22,0xe4,0,0}}},
        {4,48,3,0,{{0,0,0,0},{23,0xe4,0,0},{1,0xe4,0,0}}},
        {1,48,8,0,{{0,0,0,0}}}
    }};
    for (unsigned i = 2; i < 8; ++i)
        strip->vertex.code[i] = (app_runos_board_instruction){1,49,3,0,{{13,0xe4,0,0}}};
    pixels[24] = pixels[31] = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 3);
    lib_test_assert(engine->gpu.front.read_rows == 5 && pixels[24] == 0xffffffffu && pixels[31] == pixels[24]);

    /* The second instance extends the first rectangle by four rows. */
    float mesh[8][2][4] = {0};
    for (unsigned i = 0; i < 8; ++i) {
        lib_memory_copy(mesh[i][0], strip->inputs[i % 4][0], sizeof(mesh[i][0]));
        if (i >= 4) mesh[i][0][1] += 4.f;
    }
    strip->inputs[0][0][0] = 2;
    strip->inputs[0][0][1] = 2;
    control->packets = 1 + app_runos_board_mesh_bytes(16) / sizeof(app_runos_board_packet);
    lib_memory_copy((lib_u8 *)strip + APP_RUNOS_BOARD_COMPACT_BYTES, mesh, sizeof(mesh));
    for (unsigned i = 0; i < 64; ++i) pixels[i] = i;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 4);
    lib_test_assert(engine->gpu.front.read_y == 5 && engine->gpu.front.read_rows == 9);
    for (unsigned i = 0; i < 64; ++i)
        lib_test_assert(pixels[i] == ((i >= 24 && i < 32) || (i >= 40 && i < 48) ? 0xffffffffu : i));
    /* The filter places projection before its UV moves, using c2..c5. */
    lib_memory_copy(strip->constants[0] + 2, screen + 4, 4 * sizeof(screen[0]));
    lib_memory_copy(strip->vertex.code + 2, strip->vertex.code + 8, 5 * sizeof(strip->vertex.code[0]));
    for (unsigned i = 2; i < 6; ++i) strip->vertex.code[i].source[1].slot -= 2;
    strip->vertex.count = 8;
    pixels[24] = pixels[40] = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 5);
    lib_test_assert(engine->gpu.front.read_y == 5 && engine->gpu.front.read_rows == 9);
    lib_test_assert(pixels[24] == 0xffffffffu && pixels[40] == pixels[24] && pixels[36] == 36);
    mesh[7][0][3] = 2.f;
    lib_memory_copy((lib_u8 *)strip + APP_RUNOS_BOARD_COMPACT_BYTES, mesh, sizeof(mesh));
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 6);
    lib_test_assert(engine->gpu.front.read_rows == 16);

    /* A local hit must not certify untouched texels for later draws. */
    control->render.operand = 64 * 4;
    control->render.source_width = control->render.source_height = 8;
    control->render.source_pitch = 32;
    strip->vertex.count = 9;
    strip->vertex.code[8] = (app_runos_board_instruction){1,51,3,0,{{16,0xe4,0,1}}};
    strip->pixel = (app_runos_board_program){.count = 2, .code = {
        {66,0,15,0,{{16,0xe4,0,1}}}, {1,48,15,0,{{0,0xe4,0,0}}}
    }};
    float image[8][3][4] = {0};
    mesh[7][0][3] = 1;
    for (unsigned i = 0; i < 8; ++i)
        lib_memory_copy(image[i][0], mesh[i][0], sizeof(image[i][0]));
    strip->inputs[0][0][1] = 3;
    control->packets = 1 + app_runos_board_mesh_bytes(24) / sizeof(app_runos_board_packet);
    lib_memory_copy((lib_u8 *)strip + APP_RUNOS_BOARD_COMPACT_BYTES, image, sizeof(image));
    pixels[64] = pixels[127] = 0xffff0000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 7);
    pixels[127] = 0xff00ff00u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 8);
    lib_test_assert(pixels[24] == pixels[64] && pixels[40] == pixels[64]);
    lib_test_assert(!lib_memory_compare(engine->gpu.input[0].pixels + 63 * 4, pixels + 64, 4));
    for (unsigned i = 4; i < 8; ++i) image[i][2][0] = image[i][2][1] = 1;
    lib_memory_copy((lib_u8 *)strip + APP_RUNOS_BOARD_COMPACT_BYTES, image, sizeof(image));
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 9);
    lib_test_assert(pixels[24] == pixels[64] && pixels[40] == pixels[127]);
    for (unsigned i = 0; i < 4; ++i) image[i][2][0] = image[i][2][1] = 1;
    lib_memory_copy(control->draw_data + APP_RUNOS_BOARD_COMPACT_BYTES, image, sizeof(image));
    pixels[64] = 0xff0000ffu;
    pixels[127] = 0xffabcdefu;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 10);
    lib_test_assert(pixels[24] == pixels[127] && pixels[40] == pixels[127]);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels, pixels + 64, 4));
    strip->state.address_u = strip->state.address_v = 1;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 11);
    lib_test_assert(pixels[24] == pixels[64] && pixels[40] == pixels[64]);

    /* Only the final packed zw tap sees the change at the opposite corner. */
    app_runos_test_machine_gpu_filter(strip);
    strip->state.address_u = strip->state.address_v = 3;
    float filter[8][10][4] = {0};
    for (unsigned i = 0; i < 8; ++i) {
        lib_memory_copy(filter[i][0], mesh[i][0], sizeof(mesh[i][0]));
        filter[i][9][0] = filter[i][9][1] = 1;
        strip->vertex.code[8 + i] = (app_runos_board_instruction){1,51 + i / 2,i % 2 ? 12 : 3,0,
            {{16 + i,i % 2 ? 0x44 : 0xe4,0,1}}};
    }
    strip->vertex.count = 16;
    strip->inputs[0][0][1] = 10;
    control->packets = 1 + app_runos_board_mesh_bytes(80) / sizeof(app_runos_board_packet);
    lib_memory_copy(control->draw_data + APP_RUNOS_BOARD_COMPACT_BYTES, filter, sizeof(filter));
    pixels[127] = 0xff4468aau;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 12);
    lib_test_assert(pixels[24] == pixels[127] && pixels[40] == pixels[127]);

    /* Linear filtering at the final zw tap spans four texels.
     * Verify that an unrelated corner really stays out of the upload. */
    for (unsigned i = 0; i < 8; ++i)
        filter[i][9][0] = filter[i][9][1] = 0.25f;
    strip->state.min_filter = strip->state.mag_filter = 2;
    pixels[73] = pixels[81] = 0xff204060u;
    pixels[74] = pixels[82] = 0xff6080a0u;
    pixels[127] = 0xff813d04u;
    lib_memory_copy(control->draw_data + APP_RUNOS_BOARD_COMPACT_BYTES, filter, sizeof(filter));
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 13);
    lib_test_assert(pixels[24] == 0xff406080u && pixels[40] == pixels[24]);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels + 63 * 4, pixels + 127, 4));
    strip->state.min_filter = strip->state.mag_filter = 1;

    /* A single wide quad reads UV from the separate input array. */
    control->packets = 1 + APP_RUNOS_BOARD_WIDE_BYTES / sizeof(app_runos_board_packet);
    strip->vertex.count = 9;
    strip->pixel = (app_runos_board_program){.count = 3, .code = {
        {66,0,15,0,{{16,0xe4,0,1}}}, {1,0,8,0,{{16,0,0,0}}}, {1,48,15,0,{{0,0xe4,0,0}}}
    }};
    strip->constants[1][0][0] = 0;
    for (unsigned i = 0; i < 4; ++i) {
        lib_memory_copy(strip->inputs[i][0], mesh[i][0], sizeof(mesh[i][0]));
        lib_memory_set(strip->extra_inputs[i][0], 0, sizeof(strip->extra_inputs[i][0]));
    }
    pixels[127] = 0xffffffffu;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 14);
    lib_test_assert(pixels[24] == (pixels[64] & 0xffffffu));
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels + 63 * 4, pixels + 127, 4));
    strip->count = 3;
    pixels[64] = 0xff102030u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 15);
    lib_test_assert(pixels[24] == 0x102030u && pixels[31] == 0xffu);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels + 63 * 4, pixels + 127, 4));

    /* A diffuse image can move link zero from either UV input. */
    lib_memory_copy(strip->constants[0], transform, sizeof(transform));
    strip->count = 4;
    for (unsigned i = 0; i < 4; ++i) {
        strip->vertex.code[i] = (app_runos_board_instruction){9,48,1u << i,0,{{12,0xe4,0,0},{17+i,0xe4,0,0}}};
        lib_memory_copy(strip->inputs[i][1], transform[0], sizeof(transform[0]));
    }
    strip->vertex.count = 6;
    strip->vertex.code[4] = (app_runos_board_instruction){1,58,15,0,{{16,0,0,0}}};
    strip->vertex.code[5] = (app_runos_board_instruction){1,49,3,0,{{13,0xe4,0,0}}};
    strip->pixel.code[0] = (app_runos_board_instruction){66,0,15,0,{{12,0xe4,0,0}}};
    strip->pixel.code[1] = (app_runos_board_instruction){5,0,15,0,{{0,0xe4,0,0},{23,0xe4,0,1}}};
    pixels[64] = 0xff654321u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 16);
    lib_test_assert(pixels[24] == pixels[127]);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels, pixels + 64, 4));
    strip->vertex.count = 7;
    strip->vertex.code[5] = (app_runos_board_instruction){1,49,3,0,{{16,0xe4,0,1}}};
    strip->vertex.code[6] = (app_runos_board_instruction){1,51,15,0,{{13,0xe4,0,0}}};
    pixels[127] = 0xffabcdefu;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 17);
    lib_test_assert(pixels[24] == pixels[64]);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels + 63 * 4, pixels + 127, 4));
    /* Non-unit pixel scale invalidates coverage but not the UV bounds. */
    const float scale = 0.25f;
    lib_memory_copy(strip->constants[0][1], &scale, sizeof(scale));
    pixels[64] = 0xff843712u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 18);
    lib_test_assert(pixels[24] == pixels[64] && engine->gpu.front.read_rows == 16);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels + 63 * 4, pixels + 127, 4));
    /* A varying W restores full source validation. */
    lib_memory_copy(strip->constants[0][4], &scale, sizeof(scale));
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 19);
    lib_test_assert(!lib_memory_compare(engine->gpu.input[0].pixels + 63 * 4, pixels + 127, 4));

    /* A packed atlas uses affine coordinates from the third vector.
     * Cross the axes and translate to the center of texel (1,2). */
    lib_memory_copy(strip->constants[0], screen, sizeof(screen));
    const float atlas[][4] = {{0,0.125f,0.0625f,0}, {0.125f,0,0.0625f,0}};
    lib_memory_copy(strip->constants[0] + 2, atlas, sizeof(atlas));
    strip->vertex = (app_runos_board_program){.count = 15, .code = {
        {4,0,15,0,{{12,0x24,0,0},{16,0x40,0,0},{16,0x15,0,0}}},
        {9,48,4,0,{{0,0xe4,0,0},{17,0xe4,0,0}}},
        {5,1,3,0,{{16,0xe4,0,1},{18,0xe4,0,0}}},
        {2,1,1,0,{{1,0x55,0,0},{1,0,0,0}}},
        {2,51,1,0,{{1,0,0,0},{18,0xaa,0,0}}},
        {5,1,3,0,{{16,0xe4,0,1},{19,0xe4,0,0}}},
        {2,1,1,0,{{1,0x55,0,0},{1,0,0,0}}},
        {2,51,2,0,{{1,0,0,0},{19,0xaa,0,0}}},
        {9,1,1,0,{{0,0xe4,0,0},{20,0xe4,0,0}}},
        {9,1,2,0,{{0,0xe4,0,0},{21,0xe4,0,0}}},
        {9,0,1,0,{{0,0xe4,0,0},{22,0xe4,0,0}}},
        {4,48,3,0,{{0,0,0,0},{23,0xe4,0,0},{1,0xe4,0,0}}},
        {1,48,8,0,{{0,0,0,0}}},
        {1,49,15,0,{{16,0,0,0}}},
        {1,52,15,0,{{13,0xe4,0,0}}}
    }};
    strip->pixel = (app_runos_board_program){.count = 2, .code = {
        {66,0,15,0,{{16,0xe4,0,1}}}, {1,48,15,0,{{0,0xe4,0,0}}}
    }};
    float tiles[8][3][4] = {0};
    for (unsigned i = 0; i < 8; ++i) {
        lib_memory_copy(tiles[i][0], mesh[i][0], sizeof(tiles[i][0]));
        tiles[i][2][0] = 2;
        tiles[i][2][1] = 1;
    }
    strip->inputs[0][0][0] = 2;
    strip->inputs[0][0][1] = 3;
    control->packets = 1 + app_runos_board_mesh_bytes(24) / sizeof(app_runos_board_packet);
    lib_memory_copy(control->draw_data + APP_RUNOS_BOARD_COMPACT_BYTES, tiles, sizeof(tiles));
    pixels[81] = 0xff114488u;
    pixels[127] = 0xff020304u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 20);
    lib_test_assert(pixels[24] == pixels[81] && pixels[40] == pixels[81]);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels + 63 * 4, pixels + 127, 4));
    /* Move the second tile to the far corner. A change between
     * tiles need not update the shadow until the fallback draw. */
    for (unsigned i = 4; i < 8; ++i) tiles[i][2][0] = tiles[i][2][1] = 7;
    lib_memory_copy(control->draw_data + APP_RUNOS_BOARD_COMPACT_BYTES, tiles, sizeof(tiles));
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 21);
    lib_test_assert(pixels[24] == pixels[81] && pixels[40] == pixels[127]);
    pixels[92] = 0xff875432u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 22);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels + 28 * 4, pixels + 92, 4));
    strip->vertex.code[7].source[1].slot = 18;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 23);
    lib_test_assert(!lib_memory_compare(engine->gpu.input[0].pixels + 28 * 4, pixels + 92, 4));
    strip->vertex.code[7].source[1].slot = 19;
    lib_memory_copy(strip->constants[0][0] + 1, &scale, sizeof(scale));
    pixels[92] = 0xff837462u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 24);
    lib_test_assert(!lib_memory_compare(engine->gpu.input[0].pixels + 28 * 4, pixels + 92, 4));

    /* The diffuse shader sends the affine result to link zero. */
    lib_memory_copy(strip->constants[0], transform, sizeof(transform));
    lib_memory_copy(strip->constants[0] + 5, atlas, sizeof(atlas));
    strip->vertex = (app_runos_board_program){.count = 12, .code = {
        [4] = {5,1,3,0,{{16,0xe4,0,1},{21,0xe4,0,0}}},
        {5,0,3,0,{{16,0xe4,0,1},{22,0xe4,0,0}}},
        {2,1,8,0,{{1,0x55,0,0},{1,0,0,0}}},
        {2,0,8,0,{{0,0x55,0,0},{0,0,0,0}}},
        {2,49,1,0,{{1,0xff,0,0},{21,0xaa,0,0}}},
        {2,49,2,0,{{0,0xff,0,0},{22,0xaa,0,0}}},
        {1,58,15,0,{{16,0,0,0}}},
        {1,51,15,0,{{13,0xe4,0,0}}}
    }};
    for (unsigned i = 0; i < 4; ++i)
        strip->vertex.code[i] = (app_runos_board_instruction){9,48,1u << i,0,{{12,0xe4,0,0},{17+i,0xe4,0,0}}};
    strip->pixel = (app_runos_board_program){.count = 3, .code = {
        {66,0,15,0,{{12,0xe4,0,0}}}, {5,0,15,0,{{0,0xe4,0,0},{23,0xe4,0,1}}},
        {1,48,15,0,{{0,0xe4,0,0}}}
    }};
    lib_memory_copy(control->draw_data + APP_RUNOS_BOARD_COMPACT_BYTES, tiles, sizeof(tiles));
    pixels[92] = 0xff543210u;
    pixels[24] = pixels[40] = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 25);
    lib_test_assert(pixels[24] == pixels[81] && pixels[40] == pixels[127]);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels + 28 * 4, pixels + 92, 4));
}

static void app_runos_test_machine_gpu_unpacked(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const lib_u32 before = control->completed;
    app_runos_test_machine_gpu_strip(strip);
    control->packets = 1 + APP_RUNOS_BOARD_WIDE_BYTES / sizeof(app_runos_board_packet);
    control->render = (app_runos_board_render){.pitch = 20, .rows = 4, .operand = 80,
        .source_width = 8, .source_height = 1, .source_pitch = 32};
    strip->vertex = (app_runos_board_program){.count = 13, .code = {
        {5,11,15,0,{{12,0},{16,0xe4}}},
        {4,11,15,0,{{12,0x55},{17,0xe4},{11,0xe4}}},
        {4,11,15,0,{{12,0xaa},{18,0xe4},{11,0xe4}}},
        {2,48,15,0,{{19,0xe4},{11,0xe4}}},
        {1,58,15,0,{{13,0xe4}}}
    }};
    for (unsigned i = 0; i < 8; ++i)
        strip->vertex.code[5+i] = (app_runos_board_instruction){1,i ? 50+i : 49,3,0,{{16+i,0xe4,0,1}}};
    const float identity[4][4] = {{1},{0,1},{0,0,1},{0,0,0,1}};
    const float weights[4][4] = {{1},{0},{0,0,0,1},{0,0,0,0.5f}};
    lib_memory_copy(strip->constants[0], identity, sizeof(identity));
    lib_memory_copy(strip->constants[1], weights, sizeof(weights));
    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned tap = 0; tap < 7; ++tap) strip->extra_inputs[i][tap][0] = 0x3f000000u;
        strip->extra_inputs[i][7][0] = 0x3f800000u;
    }
    strip->pixel = (app_runos_board_program){.count = 21, .code = {
        {66,0,15,0,{{12,0xe4}}},
        {66,7,15,0,{{16,0xe4,0,1}}},
        {66,2,15,0,{{17,0xe4,0,1}}},
        {66,9,15,0,{{18,0xe4,0,1}}},
        {66,4,15,0,{{19,0xe4,0,1}}},
        {66,11,15,0,{{20,0xe4,0,1}}},
        {66,6,15,0,{{21,0xe4,0,1}}},
        {66,1,15,0,{{22,0xe4,0,1}}},
        {5,8,7,0,{{0,0xe4},{17,0}}},
        {4,10,7,0,{{7,0xe4},{17,0x55},{8,0xe4}}},
        {4,0,7,0,{{2,0xe4},{17,0xaa},{10,0xe4}}},
        {4,2,7,0,{{9,0xe4},{17,0xff},{0,0xe4}}},
        {4,4,7,0,{{4,0xe4},{18,0},{2,0xe4}}},
        {4,8,7,0,{{11,0xe4},{18,0x55},{4,0xe4}}},
        {4,3,7,0,{{6,0xe4},{18,0xaa},{8,0xe4}}},
        {4,10,7,0,{{1,0xe4},{18,0xff},{3,0xe4}}},
        {1,5,8,0,{{19,0xff,1,0}}},
        {2,0,8,0,{{5,0xff},{16,0}}},
        {1,10,8,0,{{16,0}}},
        {4,2,15,0,{{10,0xe4},{0,0xff},{19,0xe4}}},
        {1,48,15,0,{{2,0xe4}}}
    }};
    pixels[27] = 0xff4468aau;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 1);
    lib_test_assert(pixels[6] == 0xff223455u);
    pixels[20] ^= 0x00ffffffu;
    pixels[27] = 0xff224466u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 2);
    lib_test_assert(pixels[6] == 0xff112233u);
    lib_test_assert(lib_memory_compare(engine->gpu.input[0].pixels, pixels + 20, 4));
    strip->pixel.code[15].source[1].swizzle = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 3);
    lib_test_assert(pixels[6] == 0xff000000u);
    /* Distinct weights and texel centres catch swapped intermediate taps. */
    strip->pixel.code[15].source[1].swizzle = 0xff;
    const float ramp[4][4] = {{1},{1.f/64,2.f/64,3.f/64,4.f/64},{5.f/64,6.f/64,7.f/64,8.f/64}};
    lib_memory_copy(strip->constants[1], ramp, sizeof(ramp));
    for (unsigned tap = 0; tap < 8; ++tap) {
        pixels[20 + tap] = 0xff000080u | (tap << 20) | ((14u - tap) << 12);
        const float centre = (tap + 0.5f) / 8.f;
        for (unsigned i = 0; i < 4; ++i)
            lib_memory_copy(strip->extra_inputs[i][tap], &centre, sizeof(centre));
    }
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 4);
    lib_test_assert(pixels[6] == 0xff2a5448u);
}

static void app_runos_test_machine_gpu_image(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_strip *strip = &control->strip;
    const lib_u32 before = control->completed;
    const float tint[] = {1, 0, 1, 1};
    app_runos_test_machine_gpu_strip(strip);
    control->packets = 1 + APP_RUNOS_BOARD_WIDE_BYTES / sizeof(app_runos_board_packet);
    control->render = (app_runos_board_render){.pitch = 20, .rows = 4, .operand = 80,
        .source_width = 1, .source_height = 1, .source_pitch = 4};
    pixels[20] = 0x804468aau;
    lib_memory_copy(strip->constants[0][0], tint, sizeof(tint));
    strip->vertex.count = 3;
    strip->vertex.code[1] = (app_runos_board_instruction){1, 51, 15, 0, {{13, 0xe4, 0, 0}}};
    strip->vertex.code[2] = (app_runos_board_instruction){1, 52, 15, 0, {{16, 0xe4, 0, 0}}};
    strip->pixel = (app_runos_board_program){.count = 3, .code = {
        {66, 0, 15, 0, {{16, 0xe4, 0, 1}}},
        {5, 0, 15, 0, {{0, 0xe4, 0, 0}, {17, 0xe4, 0, 1}}},
        {1, 48, 15, 0, {{0, 0xe4, 0, 0}}}
    }};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 1);
    lib_test_assert(engine->gpu.image_pixel && pixels[6] == 0x804400aau);
    strip->pixel.code[1].source[1].swizzle = 0x55; /* Green is zero on all lanes. */
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 2);
    lib_test_assert(!pixels[6]);
    strip->pixel.count = 2;
    strip->pixel.code[1] = strip->pixel.code[2];
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 3);
    lib_test_assert(pixels[6] == pixels[20]);
    /* Two packed coordinates per interpolator, one non-zero weight.
     * Change the last tap after the first draw to require the interpreter. */
    app_runos_test_machine_gpu_filter(strip);
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 4);
    lib_test_assert(engine->gpu.filter_pixel && pixels[6] == 0xff4468aau);
    strip->pixel.code[23].source[1].swizzle = 0;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 5);
    lib_test_assert(pixels[6] == 0xff444444u);
    /* Coordinates in v0 and tint in t7 with a scalar opacity. */
    strip->vertex.code[1].destination = 49;
    strip->vertex.code[2].destination = 58;
    strip->pixel = (app_runos_board_program){.count = 4, .code = {
        {66, 0, 15, 0, {{12, 0xe4, 0, 0}}},
        {5, 0, 15, 0, {{0, 0xe4, 0, 0}, {23, 0xe4, 0, 1}}},
        {5, 0, 15, 0, {{0, 0xe4, 0, 0}, {16, 0xff, 0, 0}}},
        {1, 48, 15, 0, {{0, 0xe4, 0, 0}}}
    }};
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 6);
    lib_test_assert(pixels[6] == 0x804400aau);
    /* Swap formats, then reuse the view with different guest bytes. */
    strip->state.source_xrgb = APP_RUNOS_BOARD_L8;
    pixels[20] = 0x80;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 7);
    lib_test_assert(pixels[6] == 0xff800080u);
    strip->state.source_xrgb = APP_RUNOS_BOARD_ARGB;
    pixels[20] = 0xff42663au;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, before + 8);
    lib_test_assert(pixels[6] == 0xff42003au);
}

/* Real DMA list with two write masks. Red from the first draw must
 * survive green in the second, including after an expanding clip. */
static void app_runos_test_machine_gpu_list(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_board_pci_bus bus = {.memory_bytes = 0xa0000};
    const lib_u32 length = 1 + APP_RUNOS_BOARD_COMPACT_BYTES / sizeof(app_runos_board_packet);
    const app_runos_board_list list = {1, 36, APP_RUNOS_BOARD_DRAW_LIST, {length, length}};
    const app_runos_board_packet draw = {1, 36, APP_RUNOS_BOARD_DRAW, 0, 0, 16, 4, 16, 0};
    static app_runos_board_strip strip;
    lib_test_assert(x86_core_base_machine_neutral_create(&app_runos_board_profile, &bus.core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_freeze_execution_providers(bus.core) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_reset(bus.core) == LIB_STATUS_OK);
    control->bus = &bus;
    control->display = &engine->display;
    engine->display.pci.command = 4;
    app_runos_test_machine_gpu_strip(&strip);
    strip.state.x = 0;
    strip.state.width = 4;
    strip.pixel.count = 1;
    strip.pixel.code[0] = (app_runos_board_instruction){1, 48, 15, 0, {{17, 0xe4, 0, 0}}};
    for (unsigned gap = 0; gap < 2; ++gap) {
        const lib_u32 before = control->completed;
        control->descriptor = 0x20000;
        control->packets = 1 + length * 2;
        control->pending = 0;
        control->queued = LIB_TRUE;
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x20000, &list, sizeof(list)) == LIB_STATUS_OK);
        for (unsigned i = 0; i < 2; ++i) {
            const lib_u32 at = 0x20000 + (1 + i * length) * (lib_u32)sizeof(draw);
            strip.state.write_mask = 1u << i;
            strip.state.scissor[0] = i ? (gap ? 3 : 0) : 1;
            strip.state.scissor[2] = i ? 4 : 2;
            lib_test_assert(x86_core_base_machine_memory_write(bus.core, at, &draw, sizeof(draw)) == LIB_STATUS_OK);
            lib_test_assert(x86_core_base_machine_memory_write(bus.core, at + sizeof(draw), &strip,
                APP_RUNOS_BOARD_COMPACT_BYTES) == LIB_STATUS_OK);
        }
        for (unsigned i = 0; i < 16; ++i) pixels[i] = 0xff000011u;
        app_runos_machine_gpu_service(engine);
        lib_test_assert(engine->gpu.submitted && control->accepted == 2 - gap);
        pixels[0] = 42;
        if (gap) pixels[6] = 43;
        app_runos_test_machine_gpu_finish(engine, before + 1);
        lib_test_assert(pixels[0] == 42 && pixels[5] == (gap ? 0xffff0011u : 0xffffff11u));
        lib_test_assert(pixels[6] == (gap ? 43 : 0xff00ff11u) && pixels[7] == 0xff00ff11u);
    }
    /* Twelve ordered writes. The last item writes blue only, proving
     * that the upper six lengths were consumed before the single ACK. */
    {
        const lib_u32 serial = control->completed;
        app_runos_board_list full = {1, 36, APP_RUNOS_BOARD_DRAW_LIST, {0}};
        for (unsigned i = 0; i < APP_RUNOS_BOARD_LIST_LIMIT; ++i)
            full.length[i] = length | (length << 16);
        control->descriptor = 0x20000;
        control->packets = 1 + length * APP_RUNOS_BOARD_LONG_LIMIT;
        control->pending = 0;
        control->queued = LIB_TRUE;
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x20000, &full, sizeof(full)) == LIB_STATUS_OK);
        strip.state.scissor[0] = 1;
        strip.state.scissor[2] = 2;
        for (unsigned i = 0; i < APP_RUNOS_BOARD_LONG_LIMIT; ++i) {
            const lib_u32 at = 0x20000 + (1 + i * length) * (lib_u32)sizeof(draw);
            strip.state.write_mask = i == APP_RUNOS_BOARD_LONG_LIMIT - 1 ? 4u : 1u;
            lib_test_assert(x86_core_base_machine_memory_write(bus.core, at, &draw, sizeof(draw)) == LIB_STATUS_OK);
            lib_test_assert(x86_core_base_machine_memory_write(bus.core, at + sizeof(draw), &strip,
                APP_RUNOS_BOARD_COMPACT_BYTES) == LIB_STATUS_OK);
        }
        pixels[5] = 0xff002211u;
        app_runos_machine_gpu_service(engine);
        lib_test_assert(engine->gpu.submitted && control->accepted == APP_RUNOS_BOARD_LONG_LIMIT);
        app_runos_test_machine_gpu_finish(engine, serial + 1);
        lib_test_assert(pixels[5] == 0xffff22ffu);
        strip.state.write_mask = 2;
        strip.state.scissor[0] = 3;
        strip.state.scissor[2] = 4;
    }
    /* Keep a 4x5 spare while a 4x4 draw owns the D16 cache. */
    control->render = (app_runos_board_render){.pitch = 16, .rows = 5};
    control->packets = length;
    control->strip = strip;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, control->completed + 1);
    control->render.rows = 4;
    control->strip.state.depth_func = 8;
    control->strip.state.depth_pitch = 8;
    control->strip.state.depth_offset = 256;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, control->completed + 1);
    lib_test_assert(engine->gpu.depth && engine->gpu.target.height == 4 && engine->gpu.spare.height == 5);
    /* The following DMA owns another surface. Both are submitted
     * before the first Map. The second result waits for its own ACK. */
    const lib_u32 before = control->completed;
    const app_runos_board_list second = {1, 36, APP_RUNOS_BOARD_DRAW_LIST, {length}};
    app_runos_board_packet other = draw;
    other.offset = 64;
    other.rows = 5;
    lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x30000, &second, sizeof(second)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x30000 + sizeof(second), &other, sizeof(other)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x30000 + sizeof(second) + sizeof(other),
        &strip, APP_RUNOS_BOARD_COMPACT_BYTES) == LIB_STATUS_OK);
    control->render = (app_runos_board_render){.pitch = 16, .rows = 4};
    control->packets = length;
    control->strip = strip;
    pixels[7] = pixels[23] = 0;
    app_runos_test_machine_gpu_submit(engine);
    /* The first DMA already consumed its list. The posted list starts at zero. */
    control->accepted = control->offered = 1;
    control->next_packets = 1 + length;
    control->next_descriptor = 0x30000;
    control->posted = LIB_TRUE;
    app_runos_test_machine_gpu_finish(engine, before + 1);
    lib_test_assert(control->prepared.bytes && pixels[7] == 0xff00u && !pixels[23]);
    app_runos_board_display_ack(control, APP_RUNOS_BOARD_COMPLETE);
    app_runos_test_machine_gpu_finish(engine, before + 2);
    lib_test_assert(!control->posted && pixels[23] == 0xff00u);
    lib_test_assert(engine->gpu.target.height == 5 && !engine->gpu.depth);
    other.rows = draw.rows;

    /* Both contained draws inherit red before either result is visible. */
    const app_runos_board_list pair = {1, 36, APP_RUNOS_BOARD_DRAW_LIST, {length, length}};
    const lib_u32 tail = 0x30000 + sizeof(pair) + length * sizeof(draw);
    lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x30000, &pair, sizeof(pair)) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(bus.core, tail, &draw, sizeof(draw)) == LIB_STATUS_OK);
    strip.state.write_mask = 4;
    lib_test_assert(x86_core_base_machine_memory_write(bus.core, tail + sizeof(draw), &strip,
        APP_RUNOS_BOARD_COMPACT_BYTES) == LIB_STATUS_OK);
    lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x30000 + sizeof(second), &draw, sizeof(draw)) == LIB_STATUS_OK);
    strip.state.write_mask = 1;
    control->render = (app_runos_board_render){.pitch = 16, .rows = 4};
    control->packets = length;
    control->strip = strip;
    pixels[7] = 0;
    app_runos_test_machine_gpu_submit(engine);
    control->next_packets = 1 + 2 * length;
    control->posted = LIB_TRUE;
    app_runos_test_machine_gpu_finish(engine, before + 3);
    lib_test_assert(control->prepared.bytes && control->prepared_accepted == 2 && pixels[7] == 0xff0000u);
    app_runos_board_display_ack(control, APP_RUNOS_BOARD_COMPLETE);
    app_runos_test_machine_gpu_finish(engine, before + 4);
    lib_test_assert(pixels[7] == 0xffffffu);

    /* Cache a packed input, then forward newer GPU pixels from the
     * same address. A later CPU write must still refresh the old view. */
    app_runos_test_machine_gpu_sample(control, 4, 16, 0.375f);
    control->render.offset = 64;
    control->render.pitch = 16;
    control->render.operand = 0;
    const app_runos_board_render packed = control->render;
    pixels[5] = 0xff221199u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, control->completed + 1);
    lib_test_assert(pixels[22] == pixels[5]);
    const lib_u8 *shadow = engine->gpu.input[0].pixels;
    lib_test_assert(shadow);

    /* A posted sampler needs the first DMA's white texel before Map.
     * Outside a clipped first pass it must see untouched guest pixels. */
    for (unsigned variant = 0; variant < 5; ++variant) {
        const lib_bool clipped = variant == 1 || variant == 3;
        const lib_u32 serial = control->completed;
        app_runos_test_machine_gpu_sample(control, 4, 16, 0.375f);
        const app_runos_board_packet sample = {1, 36, APP_RUNOS_BOARD_DRAW,
            0, 64, (4u << 16) | 16, (4u << 16) | 4, 16, 16};
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x40000, &pair, sizeof(pair)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x40000 + sizeof(second), &sample,
            sizeof(sample)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x40000 + sizeof(second) + sizeof(sample),
            &control->strip, APP_RUNOS_BOARD_COMPACT_BYTES) == LIB_STATUS_OK);
        const lib_u32 next = 0x40000 + sizeof(pair) + length * sizeof(draw);
        /* The second draw reuses the view with different coordinates.
         * The clipped source leaves this texel under guest ownership. */
        if (variant == 3) {
            app_runos_test_machine_gpu_sample(control, 4, 16, 0.125f);
            pixels[0] = 0xff3796bdu;
        }
        app_runos_board_packet follow = sample;
        /* A shorter view still overlaps but cannot use the forwarded view. */
        if (variant == 2) follow.rows = (3u << 16) | 4;
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, next, &follow, sizeof(follow)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, next + sizeof(follow),
            &control->strip, APP_RUNOS_BOARD_COMPACT_BYTES) == LIB_STATUS_OK);
        control->render = (app_runos_board_render){.pitch = 16, .rows = 4};
        control->packets = length;
        control->strip = strip;
        control->strip.state.clip = clipped;
        control->strip.state.write_mask = 15;
        pixels[5] = clipped ? 0xff1264adu : 0;
        pixels[22] = 0;
        app_runos_test_machine_gpu_submit(engine);
        control->accepted = control->offered = 1;
        control->next_descriptor = 0x40000;
        control->next_packets = 1 + 2 * length;
        control->posted = LIB_TRUE;
        app_runos_test_machine_gpu_finish(engine, serial + 1);
        lib_test_assert(control->prepared.bytes && !pixels[22]);
        lib_test_assert(control->prepared_accepted == (variant == 2 ? 1 : 2));
        if (variant == 4) {
            /* BAR reset between publication and ACK drops the posted
             * list even when both GPU queries have already completed. */
            *control = (app_runos_board_control){.bus = &bus, .display = &engine->display};
            app_runos_machine_gpu_service(engine);
            lib_test_assert(!engine->gpu.submitted && !control->completed && !control->pending && !pixels[22]);
            continue;
        }
        app_runos_board_display_ack(control, APP_RUNOS_BOARD_COMPLETE);
        app_runos_test_machine_gpu_finish(engine, serial + 2);
        lib_test_assert(pixels[5] == (clipped ? 0xff1264adu : 0xffffffffu));
        lib_test_assert(pixels[22] == (variant == 3 ? 0xff3796bdu : pixels[5]));
        if (!variant) {
            lib_test_assert(engine->gpu.recent[0].pixels == shadow);
            app_runos_test_machine_gpu_sample(control, 4, 16, 0.375f);
            control->render = packed;
            pixels[5] = 0xff115533u;
            app_runos_test_machine_gpu_submit(engine);
            app_runos_test_machine_gpu_finish(engine, serial + 3);
            lib_test_assert(engine->gpu.input[0].pixels == shadow && pixels[22] == pixels[5]);
        }
    }
    /* Two padded L8 rows end at byte 64 or cross the pending target.
     * The latter must wait even though its first row is disjoint. */
    for (unsigned overlap = 0; overlap < 2; ++overlap) {
        const lib_u32 serial = control->completed;
        const app_runos_board_packet sample = {1, 36, APP_RUNOS_BOARD_DRAW,
            52 + 4 * overlap, 64, (4u << 16) | 16, (2u << 16) | 4, 16, 8};
        control->pending = 0;
        control->descriptor = 0x30000;
        control->packets = 1 + 2 * length;
        control->queued = LIB_TRUE;
        strip.state.source_xrgb = APP_RUNOS_BOARD_L8;
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x30000 + sizeof(pair),
            &other, sizeof(other)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, tail, &sample, sizeof(sample)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, tail + sizeof(sample),
            &strip, APP_RUNOS_BOARD_COMPACT_BYTES) == LIB_STATUS_OK);
        app_runos_machine_gpu_service(engine);
        lib_test_assert(engine->gpu.submitted && control->accepted == 2 - overlap);
        app_runos_test_machine_gpu_finish(engine, serial + 1);
    }
    /* Two different output shapes share one staging map. Reading back
     * the first result in the second filter forces a visibility boundary. */
    struct ID3D11Texture2D *stacked = LIB_NULL;
    for (unsigned dependent = 0; dependent < 2; ++dependent) {
        const lib_u32 serial = control->completed;
        const app_runos_board_list filters = {1, 36, APP_RUNOS_BOARD_DRAW_LIST, {1, 1}};
        const app_runos_board_packet rects[] = {
            {1, 36, APP_RUNOS_BOARD_LINEAR, 128, 0, (2u << 16) | 8, (1u << 16) | 1, 16, 8},
            {1, 36, APP_RUNOS_BOARD_LINEAR, dependent ? 0 : 136, 12, (1u << 16) | 4, (1u << 16) | 2, 16, 4}
        };
        pixels[32] = pixels[33] = 0xff112233u;
        pixels[34] = 0xff667788u;
        pixels[0] = pixels[2] = pixels[6] = 42;
        control->descriptor = 0x20000;
        control->packets = 3;
        control->pending = 0;
        control->queued = LIB_TRUE;
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x20000, &filters, sizeof(filters)) == LIB_STATUS_OK);
        lib_test_assert(x86_core_base_machine_memory_write(bus.core, 0x20000 + sizeof(filters),
            rects, sizeof(rects)) == LIB_STATUS_OK);
        app_runos_machine_gpu_service(engine);
        lib_test_assert(engine->gpu.submitted && control->accepted == 2 - dependent);
        app_runos_test_machine_gpu_finish(engine, serial + 1);
        if (!dependent) stacked = engine->gpu.target.surface;
        else lib_test_assert(engine->gpu.target.surface == stacked && engine->gpu.target.height >= 3);
        lib_test_assert(pixels[0] == pixels[32] && pixels[1] == pixels[33]);
        lib_test_assert(pixels[2] == 42 && pixels[6] == 42);
        lib_test_assert(pixels[3] == pixels[7] && pixels[3] == pixels[dependent ? 32 : 34]);
    }
    lib_test_assert(x86_core_base_machine_destroy(bus.core) == LIB_STATUS_OK);
    control->bus = LIB_NULL;
}

static void app_runos_test_machine_gpu_states(app_runos_machine_engine *engine, lib_u32 *pixels)
{
    app_runos_board_control *control = &engine->display.control;
    app_runos_test_machine_gpu_sample(control, 1, 4, 0);
    app_runos_board_draw_state *state = &control->strip.state;
    const lib_u32 serial = control->completed;
    /* Revisit a mask, evict it, then rebuild the device. Scissor and
     * sample mask must still change when the immutable states match. */
    static const struct {
        lib_u8 mask, right, blend;
        lib_u32 color;
    } draws[] = {
        {1, 3, 0, 0xff110000u}, {2, 3, 0, 0xff002200u}, {1, 2, 0, 0xff110000u},
        {4, 3, 0, 0xff000033u}, {8, 3, 0, 0xff000000u}, {3, 3, 0, 0xff112200u},
        {7, 3, 0, 0xff112233u}, {1, 3, 0, 0xff110000u},
        {1, 3, APP_RUNOS_BOARD_MASK_SAMPLE, 0xff000000u}, {1, 3, 0, 0xff110000u}
    };
    app_runos_machine_gpu_destroy(&engine->gpu);
    pixels[20] = 0xff112233u;
    const unsigned count = sizeof(draws) / sizeof(draws[0]);
    for (unsigned i = 0; i < count; ++i) {
        pixels[6] = pixels[7] = 0xff000000u;
        state->write_mask = draws[i].mask;
        state->scissor[2] = draws[i].right;
        state->blend = draws[i].blend;
        app_runos_test_machine_gpu_submit(engine);
        app_runos_test_machine_gpu_finish(engine, serial + i + 1);
        lib_test_assert(pixels[6] == draws[i].color);
        lib_test_assert(pixels[7] == (draws[i].right == 2 ? 0xff000000u : draws[i].color));
    }
    app_runos_machine_gpu_destroy(&engine->gpu);
    pixels[6] = 0xff000000u;
    app_runos_test_machine_gpu_submit(engine);
    app_runos_test_machine_gpu_finish(engine, serial + count + 1);
    lib_test_assert(pixels[6] == 0xff110000u);
}

int app_runos_test_machine_gpu(void)
{
    static app_runos_machine_engine engine;
    lib_u32 pixels[128] = {0};
    app_runos_board_control *control = &engine.display.control;
    engine.display.chip.pixels = pixels;
    engine.display.chip.bytes = sizeof(pixels);
    control->render = (app_runos_board_render){.pitch = 20, .rows = 4, .operand = 0xff112233u};
    app_runos_test_machine_gpu_submit(&engine);
    /* BAR reset cancels the pending readback. A late completion must
     * neither write pixels nor signal the next submission. */
    lib_test_assert(engine.gpu.submitted);
    control->queued = LIB_FALSE;
    control->render.bytes = 0;
    app_runos_machine_gpu_service(&engine);
    lib_test_assert(!engine.gpu.flush);
    lib_test_assert(!engine.gpu.submitted && !control->completed && !control->pending && !pixels[0]);
    lib_win32_handle network = lib_win32_create_event_a(LIB_NULL, FALSE, FALSE, LIB_NULL);
    lib_test_assert(network);
    lib_test_assert(app_runos_machine_slice_event(&engine.gpu, 1u, 1u, network) == network);
    app_runos_test_machine_gpu_submit(&engine);
    /* A fresh device has no earlier signal to satisfy this wait. */
    if (engine.gpu.ready) {
        const app_runos_machine_heartbeat clock = {.wait_us = 100u, .device_budget_us = 977u};
        const lib_u32 budget = app_runos_machine_budget_us(&clock, clock.wait_us, LIB_TRUE, LIB_FALSE);
        lib_test_assert(!app_runos_machine_slice_event(&engine.gpu, budget, clock.wait_us, LIB_NULL));
        lib_test_assert(app_runos_machine_slice_event(&engine.gpu, budget, budget, LIB_NULL) == engine.gpu.ready);
        lib_test_assert(app_runos_machine_slice_event(&engine.gpu, budget, budget + 1u, LIB_NULL) == engine.gpu.ready);
        lib_test_assert(app_runos_machine_slice_event(&engine.gpu, budget, budget, network) == engine.gpu.ready);
        lib_test_assert(app_runos_machine_slice_event(&engine.gpu, budget, clock.wait_us, network) == network);
        lib_test_assert(lib_win32_wait_for_single_object(engine.gpu.ready, 3000) == LIB_WIN32_WAIT_OBJECT_0);
        lib_test_assert(control->queued && !control->pending && engine.gpu.submitted);
        /* Delay return of the context lease even after the GPU signal.
         * The executor must leave both pixels and completion untouched. */
        if (engine.gpu.flush) {
            lib_test_assert(lib_win32_wait_for_single_object(engine.gpu.flush, 3000) == LIB_WIN32_WAIT_OBJECT_0);
            lib_win32_close_handle(engine.gpu.flush);
        }
        engine.gpu.flush = lib_win32_create_event_a(LIB_NULL, TRUE, FALSE, LIB_NULL);
        lib_test_assert(engine.gpu.flush);
        app_runos_machine_gpu_service(&engine);
        lib_test_assert(control->queued && !control->pending && !pixels[0]);
        lib_test_assert(lib_win32_set_event(engine.gpu.flush));
        /* Restore the auto-reset wake consumed by the bounded wait. */
        engine.halted = LIB_TRUE;
        app_runos_machine_gpu_resume(&engine);
        lib_test_assert(engine.halted && control->queued && !control->pending);
        lib_test_assert(lib_win32_set_event(engine.gpu.ready));
        app_runos_machine_gpu_resume(&engine);
        lib_test_assert(!engine.halted);
    }
    lib_win32_close_handle(network);
    app_runos_test_machine_gpu_finish(&engine, 1);
    lib_test_assert(!engine.gpu.flush);
    control->render.operand = 80;
    control->render.source_pitch = 4;
    control->render.source_width = control->render.source_height = 1;
    app_runos_test_machine_gpu_strip(&control->strip);
    app_runos_test_machine_gpu_submit(&engine);
    lib_test_assert(engine.gpu.submitted);
    pixels[5] = 1; /* Outside the viewport, changed during asynchronous rendering. */
    pixels[3] = 2; /* Outside the scissor. */
    app_runos_test_machine_gpu_finish(&engine, 2);
    lib_test_assert(pixels[5] == 1 && pixels[3] == 2 && pixels[4] == 0 && pixels[16] == 0xff112233u);
    lib_test_assert(pixels[6] == 0xffffffbfu && pixels[7] == pixels[6] &&
        pixels[11] == pixels[6] && pixels[12] == pixels[6]);
    control->strip.state.scissor[2] = 0;
    app_runos_test_machine_gpu_submit(&engine);
    lib_test_assert(!engine.gpu.submitted && pixels[6] == 0xffffffbfu);
    app_runos_test_machine_gpu_finish(&engine, 3);
    /* A full-target stretch must not inherit the preceding draw's
     * empty clip, shader, viewport or readback offset. Preserve padding. */
    control->strip.count = 0;
    control->render.offset = 4;
    pixels[20] = 0xff345678u;
    app_runos_test_machine_gpu_submit(&engine);
    app_runos_test_machine_gpu_finish(&engine, 4);
    lib_test_assert(pixels[1] == 0xff345678u && pixels[19] == pixels[1]);
    lib_test_assert(pixels[0] == 0xff112233u && pixels[5] == 1);
    /* The same texel and dimensions must preserve ARGB across an XRGB draw. */
    control->render.offset = 0;
    control->strip.count = 4;
    control->strip.state.scissor[2] = 3;
    control->strip.pixel = (app_runos_board_program){
        .count = 1, .code = {{66, 48, 15, 0, {{12, 0xe4, 0, 0}}}}
    };
    pixels[20] = 0x42345678u;
    for (unsigned i = 0; i < 3; ++i) {
        control->strip.state.source_xrgb = i == 1;
        app_runos_test_machine_gpu_submit(&engine);
        app_runos_test_machine_gpu_finish(&engine, 5 + i);
        lib_test_assert(pixels[6] == (i == 1 ? 0xff345678u : pixels[20]));
    }
    /* Identity M4x4 lowered to four independent masked dot products. */
    control->strip.vertex.count = 4;
    for (unsigned i = 0; i < 4; ++i) {
        control->strip.constants[0][i][i] = 0x3f800000u;
        control->strip.vertex.code[i] = (app_runos_board_instruction){
            9, 48, (lib_u8)(1u << i), 0, {{12, 0xe4, 0, 0}, {(lib_u8)(16 + i), 0xe4, 0, 0}}
        };
    }
    /* Switch directly from sampled ARGB to a solid draw on the same GPU. */
    control->render.source_width = control->render.source_height = 0;
    control->render.source_pitch = control->render.operand = 0;
    control->strip.pixel.code[0] = (app_runos_board_instruction){1, 48, 15, 0, {{17, 0xe4, 0, 0}}};
    app_runos_test_machine_gpu_submit(&engine);
    app_runos_test_machine_gpu_finish(&engine, 8);
    lib_test_assert(pixels[6] == 0xffffffffu && pixels[5] == 1);
    /* Pipeline the vertex light coefficients through TEXCOORD0 into RGB. */
    control->strip.vertex.count = 5;
    control->strip.vertex.code[4] = (app_runos_board_instruction){16, 49, 15, 0, {{20, 0xe4, 0, 0}}};
    control->strip.pixel.code[0].source[0].slot = 12;
    const float light[4] = {0.5f, 0.5f, 0, 2};
    lib_memory_copy(control->strip.constants[0][4], light, sizeof(light));
    app_runos_test_machine_gpu_submit(&engine);
    app_runos_test_machine_gpu_finish(&engine, 9);
    lib_test_assert(pixels[6] == 0xffff8040u);
    control->strip.constants[0][4][0] = 0xbf000000u;
    app_runos_test_machine_gpu_submit(&engine);
    app_runos_test_machine_gpu_finish(&engine, 10);
    lib_test_assert(pixels[6] == 0xffff0000u);
    /* The viewport starts at x=1. A point at (-1,0.5) hits (1,1)
     * only. A line from there crosses (2,1) but not the next row. */
    control->strip.inputs[0][0][1] = control->strip.inputs[1][0][1] = 0x3f000000u;
    control->strip.constants[0][4][0] = 0x3f000000u;
    control->strip.count = 1;
    app_runos_test_machine_gpu_submit(&engine);
    app_runos_test_machine_gpu_finish(&engine, 11);
    lib_test_assert(pixels[6] == 0xffff8040u && pixels[7] == 0xffff0000u && pixels[11] == 0xffff0000u);
    pixels[8] = 2; /* Immediately beyond the right clip edge. */
    control->strip.count = 2;
    app_runos_test_machine_gpu_submit(&engine);
    app_runos_test_machine_gpu_finish(&engine, 12);
    lib_test_assert(pixels[7] == 0xffff8040u && pixels[11] == 0xffff0000u && pixels[8] == 2);
    app_runos_test_machine_gpu_arithmetic(&engine, pixels);
    control->strip.count = 4;
    control->strip.pixel.code[0] = (app_runos_board_instruction){66, 48, 15, 0, {{12, 0xe4, 0, 0}}};
    app_runos_test_machine_gpu_reject(&engine);
    control->strip.pixel.code[0].opcode = 1;
    control->strip.pixel.code[0].source[0].slot = 17;
    control->strip.vertex.code[0].opcode = 88;
    app_runos_test_machine_gpu_reject(&engine);
    app_runos_test_machine_gpu_extended(&engine, pixels);
    app_runos_test_machine_gpu_relative(&engine, pixels);
    app_runos_test_machine_gpu_texture(&engine, pixels);
    app_runos_test_machine_gpu_interpolators(&engine, pixels);
    app_runos_test_machine_gpu_loops(&engine, pixels);
    app_runos_test_machine_gpu_samplers(&engine, pixels);
    app_runos_test_machine_gpu_calls(&engine, pixels);
    app_runos_test_machine_gpu_scalars(&engine, pixels);
    app_runos_test_machine_gpu_fog(&engine, pixels);
    app_runos_test_machine_gpu_depth(&engine, pixels);
    app_runos_test_machine_gpu_clipped_stretch(&engine, pixels);
    app_runos_test_machine_gpu_linear(&engine, pixels);
    app_runos_test_machine_gpu_bias(&engine, pixels);
    app_runos_test_machine_gpu_stencil(&engine, pixels);
    app_runos_test_machine_gpu_luma(&engine, pixels);
    app_runos_test_machine_gpu_blocks(&engine, pixels);
    app_runos_test_machine_gpu_mips(&engine, pixels);
    app_runos_test_machine_gpu_cube(&engine, pixels);
    app_runos_test_machine_gpu_volume(&engine, pixels);
    app_runos_test_machine_gpu_signed(&engine, pixels);
    app_runos_test_machine_gpu_srgb(&engine, pixels);
    app_runos_test_machine_gpu_srgb_write(&engine, pixels);
    app_runos_test_machine_gpu_autogen(&engine, pixels);
    app_runos_test_machine_gpu_blend(&engine, pixels);
    app_runos_test_machine_gpu_refresh(&engine, pixels);
    app_runos_test_machine_gpu_image(&engine, pixels);
    app_runos_test_machine_gpu_unpacked(&engine, pixels);
    app_runos_test_machine_gpu_coverage(&engine, pixels);
    app_runos_test_machine_gpu_batch(&engine, pixels);
    app_runos_test_machine_gpu_mesh(&engine, pixels);
    app_runos_test_machine_gpu_list(&engine, pixels);
    app_runos_test_machine_gpu_states(&engine, pixels);
    app_runos_machine_gpu_destroy(&engine.gpu);
    return 0;
}
