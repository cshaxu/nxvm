#include "driver_interface.h"
#include "lib/types/memory_interface.h"
#include <d3d11_2.h>
#include <initguid.h>
#include <d3d11_3.h>
#include "runos_shaders.h"

/* Vista Glass cycles through five blend states in overlapping motion.
 * Compare the original, zero-initialized descriptors on the owning device,
 * never guest addresses or the driver's normalized GetDesc result. */
typedef struct app_runos_machine_state {
    ID3D11DeviceChild *object;
    union {
        D3D11_BLEND_DESC blend;
        D3D11_RASTERIZER_DESC raster;
        D3D11_SAMPLER_DESC sampler;
    } desc;
} app_runos_machine_state;

enum {
    APP_RUNOS_MACHINE_BLEND, APP_RUNOS_MACHINE_RASTER, APP_RUNOS_MACHINE_SAMPLER,
    APP_RUNOS_MACHINE_STATE_KINDS, APP_RUNOS_MACHINE_STATE_SLOTS = 5
};

typedef struct app_runos_machine_states {
    app_runos_machine_state slots[APP_RUNOS_MACHINE_STATE_KINDS][APP_RUNOS_MACHINE_STATE_SLOTS];
    unsigned next[APP_RUNOS_MACHINE_STATE_KINDS];
} app_runos_machine_states;

static app_runos_machine_state *app_runos_machine_lookup(app_runos_machine_states *states,
    unsigned kind, const void *desc, lib_size bytes)
{
    app_runos_machine_state *slots = states->slots[kind];
    for (unsigned i = 0; i < APP_RUNOS_MACHINE_STATE_SLOTS; ++i)
        if (slots[i].object && !lib_memory_compare(&slots[i].desc, desc, bytes)) return &slots[i];
    app_runos_machine_state *slot = &slots[states->next[kind]];
    states->next[kind] = (states->next[kind] + 1u) % APP_RUNOS_MACHINE_STATE_SLOTS;
    if (slot->object) ID3D11DeviceChild_Release(slot->object);
    slot->object = LIB_NULL;
    lib_memory_copy(&slot->desc, desc, bytes);
    return slot;
}

/* One ordered prefix of draws owns the target and readback surface.
 * No guest memory is referenced by Direct3D. */
static void app_runos_machine_release_depth(app_runos_machine_gpu *gpu)
{
    if (gpu->depth_view) ID3D11DepthStencilView_Release(gpu->depth_view);
    if (gpu->depth_staging) ID3D11Texture2D_Release(gpu->depth_staging);
    if (gpu->depth_upload) ID3D11Texture2D_Release(gpu->depth_upload);
    if (gpu->depth) ID3D11Texture2D_Release(gpu->depth);
    gpu->depth_view = LIB_NULL;
    gpu->depth = gpu->depth_upload = gpu->depth_staging = LIB_NULL;
    gpu->depth_bytes = 0;
}

static void app_runos_machine_release_target(app_runos_machine_target *target)
{
    if (target->srgb_view) ID3D11RenderTargetView_Release(target->srgb_view);
    if (target->view) ID3D11RenderTargetView_Release(target->view);
    if (target->staging) ID3D11Texture2D_Release(target->staging);
    if (target->surface) ID3D11Texture2D_Release(target->surface);
    target->view = target->srgb_view = LIB_NULL;
    target->staging = target->surface = LIB_NULL;
    target->width = target->height = 0;
}

static void app_runos_machine_release_input(app_runos_machine_input *input)
{
    lib_release(input->pixels);
    if (input->view) ID3D11ShaderResourceView_Release(input->view);
    *input = (app_runos_machine_input){0};
}

lib_bool app_runos_machine_gpu_cold(const app_runos_machine_gpu *gpu)
{
    return !gpu->submitted && !gpu->flush && GetTickCount64() - gpu->last_flush_ms >= 1000u;
}

/* A cold hardware flush can block for hundreds of milliseconds. Only
 * transfer the immediate context at an idle queue head. The task owns
 * it until return, even if the completion event was already signalled. */
static DWORD WINAPI app_runos_machine_flush(void *context)
{
    app_runos_machine_gpu *gpu = context;
    if (gpu->notifier)
        ID3D11DeviceContext3_Flush1(gpu->notifier, D3D11_CONTEXT_TYPE_ALL, gpu->ready);
    else ID3D11DeviceContext_Flush(gpu->context);
    gpu->last_flush_ms = GetTickCount64();
    return 0;
}

static lib_bool app_runos_machine_flush_join(app_runos_machine_gpu *gpu, DWORD timeout)
{
    if (!gpu->flush) return LIB_TRUE;
    if (lib_win32_wait_for_single_object(gpu->flush, timeout) != LIB_WIN32_WAIT_OBJECT_0)
        return LIB_FALSE;
    lib_win32_close_handle(gpu->flush);
    gpu->flush = LIB_NULL;
    return LIB_TRUE;
}

void app_runos_machine_gpu_destroy(app_runos_machine_gpu *gpu)
{
    (void)app_runos_machine_flush_join(gpu, INFINITE);
    if (gpu->states) {
        for (unsigned kind = 0; kind < APP_RUNOS_MACHINE_STATE_KINDS; ++kind)
            for (unsigned i = 0; i < APP_RUNOS_MACHINE_STATE_SLOTS; ++i) {
                ID3D11DeviceChild *object = gpu->states->slots[kind][i].object;
                if (object) ID3D11DeviceChild_Release(object);
            }
        lib_release(gpu->states);
    }
    app_runos_machine_release_depth(gpu);
    app_runos_machine_release_target(&gpu->target);
    app_runos_machine_release_target(&gpu->spare);
    if (gpu->parameters) ID3D11Buffer_Release(gpu->parameters);
    if (gpu->strip_vertex) ID3D11VertexShader_Release(gpu->strip_vertex);
    if (gpu->depth_pixel) ID3D11PixelShader_Release(gpu->depth_pixel);
    if (gpu->strip_pixel) ID3D11PixelShader_Release(gpu->strip_pixel);
    if (gpu->filter_pixel) ID3D11PixelShader_Release(gpu->filter_pixel);
    if (gpu->image_pixel) ID3D11PixelShader_Release(gpu->image_pixel);
    for (unsigned i = 0; i < APP_RUNOS_BOARD_SAMPLERS; ++i)
        app_runos_machine_release_input(&gpu->input[i]);
    for (unsigned i = 0; i < APP_RUNOS_MACHINE_VIEWS; ++i)
        app_runos_machine_release_input(&gpu->recent[i]);
    if (gpu->vertex) ID3D11VertexShader_Release(gpu->vertex);
    if (gpu->pixel) ID3D11PixelShader_Release(gpu->pixel);
    if (gpu->linear_pixel) ID3D11PixelShader_Release(gpu->linear_pixel);
    if (gpu->front.event) ID3D11Query_Release(gpu->front.event);
    if (gpu->back.event) ID3D11Query_Release(gpu->back.event);
    if (gpu->notifier) ID3D11DeviceContext3_Release(gpu->notifier);
    if (gpu->context) ID3D11DeviceContext_Release(gpu->context);
    if (gpu->device) ID3D11Device_Release(gpu->device);
    if (gpu->ready) lib_win32_close_handle(gpu->ready);
    *gpu = (app_runos_machine_gpu){0};
}

static HRESULT app_runos_machine_gpu_create(app_runos_machine_gpu *gpu)
{
    const D3D11_QUERY_DESC desc = {D3D11_QUERY_EVENT, 0};
    HRESULT hr = D3D11CreateDevice(LIB_NULL, D3D_DRIVER_TYPE_HARDWARE, LIB_NULL,
        D3D11_CREATE_DEVICE_BGRA_SUPPORT, LIB_NULL, 0, D3D11_SDK_VERSION,
        &gpu->device, LIB_NULL, &gpu->context);
    if (FAILED(hr)) return hr;
    /* Completion can wake the executor early. The query remains the
     * authority for readback, including on hosts without Context3. */
    if (SUCCEEDED(ID3D11DeviceContext_QueryInterface(gpu->context, &IID_ID3D11DeviceContext3,
            (void **)&gpu->notifier))) {
        gpu->ready = lib_win32_create_event_a(LIB_NULL, FALSE, FALSE, LIB_NULL);
        if (!gpu->ready) return HRESULT_FROM_WIN32(GetLastError());
    }
    hr = ID3D11Device_CreateQuery(gpu->device, &desc, &gpu->front.event);
    if (FAILED(hr)) return hr;
    return ID3D11Device_CreateQuery(gpu->device, &desc, &gpu->back.event);
}

static HRESULT app_runos_machine_gpu_target(app_runos_machine_gpu *gpu, UINT width, UINT height, lib_bool linear)
{
    /* Linear passes use logical viewports and copy only their output box.
     * Reuse capacity without inheriting pixels or changing draw geometry. */
    if (linear && width <= gpu->target.width && height <= gpu->target.height) return S_OK;
    if (gpu->target.width == width && gpu->target.height == height) return S_OK;
    app_runos_machine_release_depth(gpu);
    /* Alternate between the composition surface and the smaller filter pass.
     * Only the allocation survives. Draws still load the current rectangle. */
    if (!gpu->submitted) {
        app_runos_machine_target last = gpu->target;
        gpu->target = gpu->spare;
        gpu->spare = last;
    }
    if (gpu->target.width == width && gpu->target.height == height) return S_OK;
    app_runos_machine_release_target(&gpu->target);
    D3D11_TEXTURE2D_DESC desc = {width, height, 1, 1, DXGI_FORMAT_B8G8R8A8_TYPELESS,
        {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
    HRESULT hr = ID3D11Device_CreateTexture2D(gpu->device, &desc, LIB_NULL, &gpu->target.surface);
    if (FAILED(hr)) return hr;
    D3D11_RENDER_TARGET_VIEW_DESC view = {0};
    view.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
    view.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    hr = ID3D11Device_CreateRenderTargetView(gpu->device, (ID3D11Resource *)gpu->target.surface,
        &view, &gpu->target.view);
    if (FAILED(hr)) return hr;
    view.Format = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    hr = ID3D11Device_CreateRenderTargetView(gpu->device, (ID3D11Resource *)gpu->target.surface,
        &view, &gpu->target.srgb_view);
    if (FAILED(hr)) return hr;
    desc.BindFlags = 0;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    hr = ID3D11Device_CreateTexture2D(gpu->device, &desc, LIB_NULL, &gpu->target.staging);
    if (FAILED(hr)) return hr;
    gpu->target.width = width;
    gpu->target.height = height;
    return S_OK;
}

/* Depth resources cannot receive UpdateSubresource or a partial copy.
 * Keep one same-size transfer pair for the lifetime of this target. */
static HRESULT app_runos_machine_depth_target(app_runos_machine_gpu *gpu, lib_bool d24s8)
{
    const UINT bytes = d24s8 ? 4u : 2u;
    if (gpu->depth_bytes == bytes) return S_OK;
    app_runos_machine_release_depth(gpu);
    gpu->depth_bytes = bytes;
    D3D11_TEXTURE2D_DESC desc = {gpu->target.width, gpu->target.height, 1, 1,
        d24s8 ? DXGI_FORMAT_R24G8_TYPELESS : DXGI_FORMAT_R16_TYPELESS,
        {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_DEPTH_STENCIL, 0, 0};
    D3D11_DEPTH_STENCIL_VIEW_DESC view = {0};
    view.Format = d24s8 ? DXGI_FORMAT_D24_UNORM_S8_UINT : DXGI_FORMAT_D16_UNORM;
    view.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    HRESULT hr = ID3D11Device_CreateTexture2D(gpu->device, &desc, LIB_NULL, &gpu->depth);
    if (FAILED(hr)) return hr;
    hr = ID3D11Device_CreateDepthStencilView(gpu->device, (ID3D11Resource *)gpu->depth,
        &view, &gpu->depth_view);
    if (FAILED(hr)) return hr;
    desc.BindFlags = 0;
    hr = ID3D11Device_CreateTexture2D(gpu->device, &desc, LIB_NULL, &gpu->depth_upload);
    if (FAILED(hr)) return hr;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    return ID3D11Device_CreateTexture2D(gpu->device, &desc, LIB_NULL, &gpu->depth_staging);
}

/* D3D9 and D3D11 use the same stencil operation and comparison codes.
 * Both use clockwise front faces with the current rasterizer state. */
static D3D11_DEPTH_STENCILOP_DESC app_runos_machine_stencil_face(app_runos_board_stencil_face face)
{
    return (D3D11_DEPTH_STENCILOP_DESC){(D3D11_STENCIL_OP)face.fail,
        (D3D11_STENCIL_OP)face.zfail, (D3D11_STENCIL_OP)face.pass, (D3D11_COMPARISON_FUNC)face.func};
}

static HRESULT app_runos_machine_depth_bind(app_runos_machine_gpu *gpu,
    const app_runos_board_draw_state *state, const app_runos_board_stencil *stencil, const lib_u8 *base)
{
    HRESULT hr = app_runos_machine_depth_target(gpu, stencil->d24s8);
    if (FAILED(hr)) return hr;
    D3D11_DEPTH_STENCIL_DESC desc = {0};
    desc.DepthEnable = TRUE;
    desc.DepthFunc = (D3D11_COMPARISON_FUNC)state->depth_func;
    desc.DepthWriteMask = state->depth_write ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
    if (stencil->enabled) {
        desc.StencilEnable = TRUE;
        desc.StencilReadMask = stencil->read_mask;
        desc.StencilWriteMask = stencil->write_mask;
        desc.FrontFace = app_runos_machine_stencil_face(stencil->front);
        desc.BackFace = stencil->two_sided ? app_runos_machine_stencil_face(stencil->back) : desc.FrontFace;
    }
    ID3D11DepthStencilState *depth;
    hr = ID3D11Device_CreateDepthStencilState(gpu->device, &desc, &depth);
    if (FAILED(hr)) return hr;
    ID3D11DeviceContext_OMSetDepthStencilState(gpu->context, depth, stencil->reference);
    ID3D11DepthStencilState_Release(depth);
    ID3D11DeviceContext_UpdateSubresource(gpu->context, (ID3D11Resource *)gpu->depth_upload, 0,
        LIB_NULL, base + state->depth_offset, state->depth_pitch, 0);
    ID3D11DeviceContext_CopyResource(gpu->context, (ID3D11Resource *)gpu->depth,
        (ID3D11Resource *)gpu->depth_upload);
    gpu->read_depth = state->depth_write || app_runos_board_stencil_writes(stencil);
    return S_OK;
}

typedef struct app_runos_machine_parameters {
    app_runos_board_instruction vs[APP_RUNOS_BOARD_VERTEX_OPS], ps[APP_RUNOS_BOARD_PIXEL_OPS];
    lib_u32 vc[256][4], pc[32][4], inputs[4][2][4], extra[4][14][4];
    lib_u32 lengths[2];
    float adjust[2];
    lib_u32 sample_flags, fog;
    float depth_bias, slope_bias;
    lib_u32 volumes, vector_width, points, padding;
    lib_u32 batch[APP_RUNOS_BOARD_MESH_VECTORS][4];
} app_runos_machine_parameters;

static lib_bool app_runos_machine_sample(const app_runos_board_instruction *op)
{
    /* Plain loads also support the original direct output packet. */
    const lib_u32 mode = op->source[1].slot;
    const lib_u32 coord = op->source[0].slot + 256u * op->source[0].slot_hi;
    if (!mode) return LIB_TRUE;
    return mode <= 2 && op->destination < 12 && op->mask == 15 && !op->saturate &&
        (coord <= 12 || (coord >= 272 && coord <= 278)) &&
        op->source[0].swizzle == 0xe4 && !op->source[0].negate;
}

/* The regular ALU opcodes share both stages. The remaining shapes
 * have destination or stage constraints. */
static lib_bool app_runos_machine_arithmetic(const app_runos_board_instruction *op, lib_bool pixel)
{
    switch (op->opcode) {
    case 16: case 17: case 34: return !pixel;
    case 33: return op->destination < 12 && op->mask < 8;
    case 37: return op->destination < 12 && op->mask <= 3;
    case 36: return op->destination < 12 && op->destination != (op->source[0].slot + 256u * op->source[0].slot_hi);
    case 88: case 90: return pixel;
    default: return (op->opcode >= 1 && op->opcode <= 15) || op->opcode == 18 || op->opcode == 19 ||
        op->opcode == 32 || op->opcode == 35;
    }
}

static lib_bool app_runos_machine_scalar_output(const app_runos_board_instruction *op, lib_bool pixel)
{
    if (op->mask != 1 || op->saturate) return LIB_FALSE;
    if (!pixel) return op->destination <= 61 && app_runos_machine_arithmetic(op, pixel);
    const unsigned swizzle = op->source[0].swizzle;
    return op->destination == 62 && op->opcode == 1 && !op->source[0].negate &&
        swizzle == (swizzle & 3u) * 0x55u;
}

static lib_bool app_runos_machine_instruction(const app_runos_board_instruction *op, lib_bool pixel, lib_u32 *sampled)
{
    if (op->opcode == 46) return !pixel && op->destination == 50 && !op->saturate;
    if (op->opcode == 65) return pixel && op->destination <= 19 && op->mask == 15 && !op->saturate;
    if (op->destination >= 60) return app_runos_machine_scalar_output(op, pixel);
    if (op->destination >= 12 && (op->destination < 48 || op->destination == 50 ||
        (pixel && op->destination != 48))) return LIB_FALSE;
    if (op->opcode == 66) {
        const unsigned unit = op->source[1].swizzle;
        if (!pixel || unit >= APP_RUNOS_BOARD_SAMPLERS || op->source[1].negate || op->source[1].slot_hi)
            return LIB_FALSE;
        *sampled |= 1u << unit;
        return app_runos_machine_sample(op);
    }
    return app_runos_machine_arithmetic(op, pixel);
}

/* Only extended vertex programs supply the entire addressable constant bank.
 * slot_hi bit zero completes the slot. The upper bits select a0.x through w or aL. */
static lib_bool app_runos_machine_sources(const app_runos_board_instruction *op, lib_bool pixel,
    lib_u32 constants, lib_u32 last_input, lib_u32 written)
{
    for (unsigned j = 0; j < 3; ++j) {
        const lib_u32 high = op->source[j].slot_hi;
        const lib_u32 slot = op->source[j].slot + 256u * (high & 1u);
        const lib_u32 relative = high >> 1;
        if (op->source[j].negate > 1) return LIB_FALSE;
        if (slot >= 272) {
            if (slot > last_input || relative) return LIB_FALSE;
            continue;
        }
        if ((slot > (pixel || last_input == 12 ? 12u : 13u) && slot < 16) || slot >= 16u + constants) return LIB_FALSE;
        if (relative && (constants != 256 || slot < 16 || relative > 5 ||
            !(written & (1u << (relative - 1))))) return LIB_FALSE;
    }
    return LIB_TRUE;
}

enum { APP_RUNOS_MACHINE_AL = 16, APP_RUNOS_MACHINE_OUTPUT = 32, APP_RUNOS_MACHINE_DEPTH = 64 };

typedef struct app_runos_machine_flow {
    struct { lib_u32 end, written, visits; } stack[APP_RUNOS_BOARD_LOOP_DEPTH];
    lib_u32 depth, written, visits;
    lib_u32 calls, resume, caller_depth;
    lib_bool returned;
} app_runos_machine_flow;

/* Charge a header at its parent's frequency and END at the body's.
 * Even four nested 255-trip loops fit in a 32-bit visit count. */
static lib_bool app_runos_machine_loop(app_runos_machine_flow *flow,
    const app_runos_board_instruction *op, lib_u32 pc)
{
    if (op->opcode == 27) {
        if (flow->depth == APP_RUNOS_BOARD_LOOP_DEPTH || op->source[0].swizzle > 1) return LIB_FALSE;
        const app_runos_board_instruction header = {27, op->destination, op->mask, op->saturate,
            {{op->source[0].slot, op->source[0].swizzle, 0, 0}}};
        if (lib_memory_compare(op, &header, sizeof(header))) return LIB_FALSE;
        const lib_u32 level = flow->depth++;
        flow->stack[level].end = pc + op->destination + 1;
        flow->stack[level].written = flow->written;
        flow->stack[level].visits = flow->visits;
        flow->visits *= op->mask;
        if (op->source[0].swizzle) flow->written |= APP_RUNOS_MACHINE_AL;
        return LIB_TRUE;
    }
    const app_runos_board_instruction end = {.opcode = 29};
    if (flow->depth == flow->caller_depth || lib_memory_compare(op, &end, sizeof(end))) return LIB_FALSE;
    const lib_u32 level = --flow->depth;
    if (flow->stack[level].end != pc) return LIB_FALSE;
    /* A skipped body cannot initialize an address or produce an output. */
    if (!flow->visits) flow->written = flow->stack[level].written;
    else flow->written = (flow->written & ~(lib_u32)APP_RUNOS_MACHINE_AL) |
        (flow->stack[level].written & APP_RUNOS_MACHINE_AL);
    flow->visits = flow->stack[level].visits;
    return LIB_TRUE;
}

static const app_runos_board_instruction *app_runos_machine_op(const app_runos_board_program *program,
    const app_runos_board_instruction *tail, lib_u32 pc)
{
    return pc < APP_RUNOS_BOARD_INSTRUCTIONS ? &program->code[pc] : &tail[pc - APP_RUNOS_BOARD_INSTRUCTIONS];
}

/* Visit each called body with the caller's address registers and loop
 * frequency. Only main can call, and every entry must follow a RET. */
static lib_bool app_runos_machine_call(app_runos_machine_flow *flow, const app_runos_board_strip *strip,
    const app_runos_board_instruction *op, lib_u32 *pc)
{
    const lib_u32 target = op->destination;
    const app_runos_board_instruction call = {.opcode = 25, .destination = op->destination};
    if (flow->resume || flow->returned || ++flow->calls > 16 || lib_memory_compare(op, &call, sizeof(call)))
        return LIB_FALSE;
    if (target <= *pc || target >= strip->vertex.count ||
        app_runos_machine_op(&strip->vertex, strip->vertex_tail, target - 1)->opcode != 28) return LIB_FALSE;
    flow->caller_depth = flow->depth;
    flow->resume = *pc + 1;
    *pc = target - 1;
    return LIB_TRUE;
}

static lib_bool app_runos_machine_return(app_runos_machine_flow *flow,
    const app_runos_board_instruction *op, lib_u32 *pc)
{
    const app_runos_board_instruction ret = {.opcode = 28};
    if (flow->depth != flow->caller_depth || lib_memory_compare(op, &ret, sizeof(ret))) return LIB_FALSE;
    if (flow->resume) {
        *pc = flow->resume - 1;
        flow->resume = flow->caller_depth = 0;
        return LIB_TRUE;
    }
    if (!(flow->written & APP_RUNOS_MACHINE_OUTPUT)) return LIB_FALSE;
    /* After main returns, validate the layout of even uncalled bodies.
     * Their register dependencies and cost apply only at actual CALLs. */
    flow->returned = LIB_TRUE;
    flow->visits = 0;
    flow->written = LIB_UINT32_MAX;
    return LIB_TRUE;
}

static lib_bool app_runos_machine_data_op(const app_runos_board_instruction *op, lib_bool pixel,
    lib_u32 *sampled, lib_u32 constants, lib_u32 last_input, lib_u32 *written)
{
    if (!app_runos_machine_instruction(op, pixel, sampled)) return LIB_FALSE;
    if (!op->mask || op->mask > 15 || op->saturate > 1) return LIB_FALSE;
    if (!app_runos_machine_sources(op, pixel, constants, last_input, *written)) return LIB_FALSE;
    if (op->opcode == 46) *written |= op->mask;
    if (op->destination == 48) *written |= APP_RUNOS_MACHINE_OUTPUT;
    if (op->destination == 62) {
        if (*written & APP_RUNOS_MACHINE_DEPTH) return LIB_FALSE;
        *written |= APP_RUNOS_MACHINE_DEPTH;
    }
    return LIB_TRUE;
}

static lib_bool app_runos_machine_program_valid(const app_runos_board_strip *strip, lib_bool pixel,
    lib_u32 *sampled, lib_bool extended, lib_u32 last_input)
{
    const app_runos_board_program *program = pixel ? &strip->pixel : &strip->vertex;
    const app_runos_board_instruction *tail = pixel ? strip->pixel_tail : strip->vertex_tail;
    const lib_u32 limit = pixel ? APP_RUNOS_BOARD_PIXEL_OPS : APP_RUNOS_BOARD_VERTEX_OPS;
    const lib_u32 constants = pixel || !extended ? 32u : 256u;
    app_runos_machine_flow flow = {.visits = 1};
    lib_u32 remaining = APP_RUNOS_BOARD_VERTEX_BUDGET;
    if (!program->count || program->count > (extended ? limit : APP_RUNOS_BOARD_INSTRUCTIONS)) return LIB_FALSE;
    for (lib_u32 i = 0; i < program->count; ++i) {
        const app_runos_board_instruction *op = app_runos_machine_op(program, tail, i);
        if (flow.visits > remaining) return LIB_FALSE;
        remaining -= flow.visits;
        if (op->opcode == 25) {
            if (pixel || !app_runos_machine_call(&flow, strip, op, &i)) return LIB_FALSE;
            continue;
        }
        if (op->opcode == 28) {
            if (pixel || !app_runos_machine_return(&flow, op, &i)) return LIB_FALSE;
            continue;
        }
        if (op->opcode == 27 || op->opcode == 29) {
            if (pixel || !app_runos_machine_loop(&flow, op, i)) return LIB_FALSE;
            continue;
        }
        if (!app_runos_machine_data_op(op, pixel, sampled, constants, last_input, &flow.written)) return LIB_FALSE;
    }
    if (flow.depth || flow.resume) return LIB_FALSE;
    if (flow.returned) return app_runos_machine_op(program, tail, program->count - 1)->opcode == 28;
    return !flow.calls && (flow.written & APP_RUNOS_MACHINE_OUTPUT);
}

/* D3D9 factors ZERO through INVDESTCOLOR have the D3D11 encodings.
 * For the alpha equation convert the four colour factors explicitly. */
static D3D11_BLEND app_runos_machine_alpha_factor(D3D11_BLEND factor)
{
    switch (factor) {
    case D3D11_BLEND_SRC_COLOR: return D3D11_BLEND_SRC_ALPHA;
    case D3D11_BLEND_INV_SRC_COLOR: return D3D11_BLEND_INV_SRC_ALPHA;
    case D3D11_BLEND_DEST_COLOR: return D3D11_BLEND_DEST_ALPHA;
    case D3D11_BLEND_INV_DEST_COLOR: return D3D11_BLEND_INV_DEST_ALPHA;
    default: return factor;
    }
}

/* A rejected packet has no pending GPU event. Preserve the compiled
 * programs and device, but discard partial bindings before the next job. */
#define APP_RUNOS_MACHINE_BAD_DRAW MAKE_HRESULT(SEVERITY_ERROR, FACILITY_ITF, 0x200)

/* Factors and operations start at one. Only a separate equation supplies
 * the upper nibble, even when the draw disables blending. */
static lib_bool app_runos_machine_blend_field(UINT field, UINT limit, lib_bool separate)
{
    const UINT rgb = field & 15u, alpha = field >> 4;
    return rgb && rgb <= limit && alpha <= limit && (alpha != 0) == separate;
}

static lib_bool app_runos_machine_factor(UINT value, lib_bool extended)
{
    return (value >= D3D11_BLEND_ZERO && value <= D3D11_BLEND_INV_DEST_COLOR) ||
        (extended && (value == D3D11_BLEND_BLEND_FACTOR || value == D3D11_BLEND_INV_BLEND_FACTOR));
}

static lib_bool app_runos_machine_factors(UINT field, lib_bool separate, lib_bool extended)
{
    return app_runos_machine_factor(field & 15u, extended) &&
        (separate ? app_runos_machine_factor(field >> 4, extended) : !(field >> 4));
}

static void app_runos_machine_rgba(UINT color, float rgba[4])
{
    rgba[0] = ((color >> 16) & 255u) / 255.f;
    rgba[1] = ((color >> 8) & 255u) / 255.f;
    rgba[2] = (color & 255u) / 255.f;
    rgba[3] = (color >> 24) / 255.f;
}

static HRESULT app_runos_machine_blend(app_runos_machine_gpu *gpu, const app_runos_board_strip *strip,
    lib_bool extended, lib_bool mesh)
{
    D3D11_BLEND_DESC desc = {0};
    D3D11_RENDER_TARGET_BLEND_DESC *target = desc.RenderTarget;
    const app_runos_board_draw_state *s = &strip->state;
    const lib_bool separate = (s->blend & APP_RUNOS_BOARD_SEPARATE_ALPHA) != 0;
    if ((s->blend & ~(APP_RUNOS_BOARD_BLEND | APP_RUNOS_BOARD_SEPARATE_ALPHA | APP_RUNOS_BOARD_MASK_SAMPLE)) ||
        !app_runos_machine_factors(s->source, separate, extended || mesh) ||
        !app_runos_machine_factors(s->destination, separate, extended || mesh) ||
        !app_runos_machine_blend_field(s->operation, D3D11_BLEND_OP_MAX, separate) ||
        (s->write_mask & ~(D3D11_COLOR_WRITE_ENABLE_ALL | APP_RUNOS_BOARD_SRGB_WRITE))) return APP_RUNOS_MACHINE_BAD_DRAW;
    const UINT shift = separate ? 4u : 0u;
    target->BlendEnable = (s->blend & APP_RUNOS_BOARD_BLEND) != 0;
    target->SrcBlend = (D3D11_BLEND)(s->source & 15u);
    target->DestBlend = (D3D11_BLEND)(s->destination & 15u);
    target->BlendOp = (D3D11_BLEND_OP)(s->operation & 15u);
    target->SrcBlendAlpha = app_runos_machine_alpha_factor((D3D11_BLEND)(s->source >> shift));
    target->DestBlendAlpha = app_runos_machine_alpha_factor((D3D11_BLEND)(s->destination >> shift));
    target->BlendOpAlpha = (D3D11_BLEND_OP)(s->operation >> shift);
    target->RenderTargetWriteMask = s->write_mask & D3D11_COLOR_WRITE_ENABLE_ALL;
    app_runos_machine_state *slot = app_runos_machine_lookup(gpu->states, APP_RUNOS_MACHINE_BLEND, &desc, sizeof(desc));
    ID3D11BlendState *state = (ID3D11BlendState *)slot->object;
    if (!state) {
        HRESULT hr = ID3D11Device_CreateBlendState(gpu->device, &desc, &state);
        if (FAILED(hr)) return hr;
        slot->object = (ID3D11DeviceChild *)state;
    }
    const UINT mask = s->blend & APP_RUNOS_BOARD_MASK_SAMPLE ? 0 : LIB_UINT32_MAX;
    float factor[4];
    app_runos_machine_rgba(mesh ? strip->inputs[0][0][2] : extended ? strip->blend_factor : LIB_UINT32_MAX, factor);
    ID3D11DeviceContext_OMSetBlendState(gpu->context, state, factor, mask);
    return S_OK;
}

static HRESULT app_runos_machine_raster(app_runos_machine_gpu *gpu, const app_runos_board_strip *strip)
{
    D3D11_RASTERIZER_DESC desc = {0};
    if (strip->state.cull < D3D11_CULL_NONE || strip->state.cull > D3D11_CULL_BACK) return APP_RUNOS_MACHINE_BAD_DRAW;
    desc.FillMode = D3D11_FILL_SOLID;
    desc.CullMode = (D3D11_CULL_MODE)strip->state.cull;
    desc.DepthClipEnable = TRUE;
    desc.ScissorEnable = strip->state.clip != 0;
    app_runos_machine_state *slot = app_runos_machine_lookup(gpu->states, APP_RUNOS_MACHINE_RASTER, &desc, sizeof(desc));
    ID3D11RasterizerState *state = (ID3D11RasterizerState *)slot->object;
    if (!state) {
        HRESULT hr = ID3D11Device_CreateRasterizerState(gpu->device, &desc, &state);
        if (FAILED(hr)) return hr;
        slot->object = (ID3D11DeviceChild *)state;
    }
    ID3D11DeviceContext_RSSetState(gpu->context, state);
    if (strip->state.clip) {
        const lib_i32 *r = strip->state.scissor;
        D3D11_RECT rect = {r[0], r[1], r[2], r[3]};
        if (rect.left > rect.right || rect.top > rect.bottom) return APP_RUNOS_MACHINE_BAD_DRAW;
        ID3D11DeviceContext_RSSetScissorRects(gpu->context, 1, &rect);
    }
    return S_OK;
}

static lib_bool app_runos_machine_extended(const app_runos_board_control *control)
{
    const lib_u32 bytes = (control->packets - 1u) * sizeof(app_runos_board_packet);
    return bytes >= APP_RUNOS_BOARD_EXTENDED_BYTES && !app_runos_board_mesh_length(bytes);
}

/* Slot zero is the original render operand for both stretch and draw. */
static app_runos_board_texture app_runos_machine_texture(const app_runos_board_control *control, unsigned unit)
{
    if (unit) return control->strip.textures[unit - 1];
    const app_runos_board_render *job = &control->render;
    const app_runos_board_draw_state *s = &control->strip.state;
    lib_u32 format = control->strip.count ? s->source_xrgb : (lib_u32)job->opaque;
    if (control->strip.count && app_runos_machine_extended(control))
        format |= control->strip.volume_depth << 8;
    return (app_runos_board_texture){job->operand, job->source_pitch, job->source_width, job->source_height,
        s->address_u, control->strip.count ? s->address_v : 0, s->min_filter, s->mag_filter, format};
}

/* Generated tails exist only on the host. Guest face offsets count uploaded levels. */
static UINT app_runos_machine_texture_levels(const app_runos_board_texture *tex)
{
    return tex->address_v & APP_RUNOS_BOARD_AUTOGEN
        ? app_runos_board_level_count(tex->width, tex->height) : app_runos_board_sample_levels(tex->xrgb);
}

static HRESULT app_runos_machine_sampler(app_runos_machine_gpu *gpu, unsigned unit, const app_runos_board_texture *tex)
{
    D3D11_SAMPLER_DESC desc = {0};
    const UINT u = tex->address_u & 15u, first = tex->address_u >> 4;
    const UINT v = tex->address_v & 15u;
    const UINT w = (tex->address_v & ~(APP_RUNOS_BOARD_AUTOGEN | APP_RUNOS_BOARD_SRGB_READ)) >> 4;
    const UINT minify = tex->min_filter & 15u, mip = tex->min_filter >> 4;
    const UINT magnify = tex->mag_filter & 15u, anisotropy = 1u + (tex->mag_filter >> 4);
    if ((tex->address_v & APP_RUNOS_BOARD_AUTOGEN) && (app_runos_board_sample_depth(tex->xrgb) ||
        app_runos_board_sample_format(tex->xrgb) > APP_RUNOS_BOARD_XRGB ||
        app_runos_board_sample_levels(tex->xrgb) != 1)) return APP_RUNOS_MACHINE_BAD_DRAW;
    if (!tex->width || u < D3D11_TEXTURE_ADDRESS_WRAP || u > D3D11_TEXTURE_ADDRESS_CLAMP ||
        v < D3D11_TEXTURE_ADDRESS_WRAP || v > D3D11_TEXTURE_ADDRESS_CLAMP || w > D3D11_TEXTURE_ADDRESS_CLAMP ||
        minify < 1 || minify > 3 || magnify < 1 || magnify > 3 || mip > 2 || anisotropy > 2) return APP_RUNOS_MACHINE_BAD_DRAW;
    const UINT last = app_runos_machine_texture_levels(tex) - 1u;
    desc.AddressU = (D3D11_TEXTURE_ADDRESS_MODE)u;
    desc.AddressV = (D3D11_TEXTURE_ADDRESS_MODE)v;
    desc.AddressW = w ? (D3D11_TEXTURE_ADDRESS_MODE)w : D3D11_TEXTURE_ADDRESS_WRAP;
    desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
    desc.MinLOD = (float)(first < last ? first : last);
    desc.MaxLOD = mip ? (float)last : desc.MinLOD;
    desc.MaxAnisotropy = anisotropy;
    /* D3D11 selects anisotropy for the whole sampler. Otherwise its
     * minification, magnification and mip bits are independent. */
    desc.Filter = minify == 3 || magnify == 3 ? D3D11_FILTER_ANISOTROPIC :
        (D3D11_FILTER)(((minify - 1u) << 4) | ((magnify - 1u) << 2) | (mip == 2));
    app_runos_machine_state *slot = app_runos_machine_lookup(gpu->states, APP_RUNOS_MACHINE_SAMPLER, &desc, sizeof(desc));
    ID3D11SamplerState *state = (ID3D11SamplerState *)slot->object;
    if (!state) {
        HRESULT hr = ID3D11Device_CreateSamplerState(gpu->device, &desc, &state);
        if (FAILED(hr)) return hr;
        slot->object = (ID3D11DeviceChild *)state;
    }
    ID3D11DeviceContext_PSSetSamplers(gpu->context, unit, 1, &state);
    return S_OK;
}

static HRESULT app_runos_machine_strip_bind(app_runos_machine_gpu *gpu,
    const app_runos_board_control *control, lib_bool extended, lib_u32 groups, lib_u32 width, lib_u32 *sampled)
{
    const app_runos_board_strip *strip = &control->strip;
    const lib_u32 packets = control->packets;
    const lib_bool full = packets == 1 + sizeof(*strip) / sizeof(app_runos_board_packet);
    const lib_bool wide = full || packets == 1 + APP_RUNOS_BOARD_WIDE_BYTES / sizeof(app_runos_board_packet);
    if (!strip->state.width || strip->state.width > gpu->target.width || strip->state.x > gpu->target.width - strip->state.width ||
        !strip->state.height || strip->state.height > gpu->target.height || strip->state.y > gpu->target.height - strip->state.height ||
        !(strip->state.near_z >= 0 && strip->state.near_z <= strip->state.far_z && strip->state.far_z <= 1)) return APP_RUNOS_MACHINE_BAD_DRAW;
    if (!app_runos_machine_program_valid(strip, LIB_FALSE, sampled, extended, wide ? 285u : width > 2 ? 269u + width : width == 1 ? 12u : 13u) ||
        !app_runos_machine_program_valid(strip, LIB_TRUE, sampled, extended, 280u) ||
        (!full && *sampled > 1)) return APP_RUNOS_MACHINE_BAD_DRAW;
    if (!gpu->states) {
        gpu->states = lib_allocate(sizeof(*gpu->states));
        if (!gpu->states) return E_OUTOFMEMORY;
        *gpu->states = (app_runos_machine_states){0};
    }
    HRESULT state = app_runos_machine_blend(gpu, strip, extended,
        app_runos_board_mesh_length((packets - 1u) * sizeof(app_runos_board_packet)) != 0);
    if (SUCCEEDED(state)) state = app_runos_machine_raster(gpu, strip);
    if (FAILED(state)) return state;
    lib_u32 sample_flags = 0, volumes = 0;
    for (unsigned i = 0; (*sampled >> i); ++i) {
        if (!(*sampled & (1u << i))) continue;
        const app_runos_board_texture tex = app_runos_machine_texture(control, i);
        state = app_runos_machine_sampler(gpu, i, &tex);
        if (FAILED(state)) return state;
        if (app_runos_board_sample_format(tex.xrgb) == APP_RUNOS_BOARD_L8) sample_flags |= 1u << i;
        if (app_runos_board_sample_cube(tex.xrgb)) sample_flags |= 1u << (APP_RUNOS_BOARD_SAMPLERS + i);
        if (app_runos_board_sample_depth(tex.xrgb)) volumes |= 1u << i;
    }
    if (!gpu->parameters) {
        const D3D11_BUFFER_DESC desc = {sizeof(app_runos_machine_parameters), D3D11_USAGE_DYNAMIC,
            D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0};
        HRESULT hr = ID3D11Device_CreateVertexShader(gpu->device, app_runos_machine_strip_vs,
            sizeof(app_runos_machine_strip_vs), LIB_NULL, &gpu->strip_vertex);
        if (FAILED(hr)) return hr;
        hr = ID3D11Device_CreatePixelShader(gpu->device, app_runos_machine_strip_ps,
            sizeof(app_runos_machine_strip_ps), LIB_NULL, &gpu->strip_pixel);
        if (FAILED(hr)) return hr;
        hr = ID3D11Device_CreateBuffer(gpu->device, &desc, LIB_NULL, &gpu->parameters);
        if (FAILED(hr)) return hr;
    }
    ID3D11DeviceContext *ctx = gpu->context;
    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = ID3D11DeviceContext_Map(ctx, (ID3D11Resource *)gpu->parameters, 0,
        D3D11_MAP_WRITE_DISCARD, 0, &mapped);
    if (FAILED(hr)) return hr;
    app_runos_machine_parameters *data = mapped.pData;
    lib_memory_copy(data->vs, strip->vertex.code, sizeof(strip->vertex.code));
    lib_memory_copy(data->ps, strip->pixel.code, sizeof(strip->pixel.code));
    lib_memory_copy(data->vc, strip->constants[0], sizeof(strip->constants[0]));
    lib_memory_copy(data->pc, strip->constants[1], sizeof(strip->constants[1]));
    if (extended) {
        lib_memory_copy(data->vs + APP_RUNOS_BOARD_INSTRUCTIONS, strip->vertex_tail, sizeof(strip->vertex_tail));
        lib_memory_copy(data->ps + APP_RUNOS_BOARD_INSTRUCTIONS, strip->pixel_tail, sizeof(strip->pixel_tail));
        lib_memory_copy(data->vc + 32, strip->vertex_constants, sizeof(strip->vertex_constants));
    }
    lib_memory_copy(data->inputs, strip->inputs, sizeof(strip->inputs));
    if (wide) lib_memory_copy(data->extra, strip->extra_inputs, sizeof(strip->extra_inputs));
    data->lengths[0] = strip->vertex.count;
    data->lengths[1] = strip->pixel.count;
    /* D3D9 samples integer pixel centers, D3D11 adds half a pixel. */
    data->adjust[0] = 1.f / (float)strip->state.width;
    data->adjust[1] = -1.f / (float)strip->state.height;
    data->sample_flags = sample_flags;
    data->volumes = volumes;
    data->vector_width = width;
    data->points = strip->count;
    const lib_u8 *tail = control->draw_data + APP_RUNOS_BOARD_COMPACT_BYTES;
    if (groups && app_runos_board_mesh_length((packets - 1u) * sizeof(app_runos_board_packet)))
        lib_memory_copy(data->batch, tail, groups * strip->count * width * sizeof(data->batch[0]));
    else for (lib_u32 i = 0; i < groups; ++i)
        lib_memory_copy(data->batch + i * 12, tail + i * APP_RUNOS_BOARD_BATCH_STRIDE, 12 * sizeof(data->batch[0]));
    data->fog = strip->state.fog;
    const lib_bool biased = extended && strip->count >= 3 && strip->state.depth_func;
    data->depth_bias = biased ? strip->depth_bias : 0;
    data->slope_bias = biased ? strip->slope_bias : 0;
    ID3D11DeviceContext_Unmap(ctx, (ID3D11Resource *)gpu->parameters, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(ctx, 0, 1, &gpu->parameters);
    ID3D11DeviceContext_PSSetConstantBuffers(ctx, 0, 1, &gpu->parameters);
    return S_OK;
}

static HRESULT app_runos_machine_stretch_program(app_runos_machine_gpu *gpu, lib_bool linear)
{
    if (!gpu->pixel) {
        HRESULT hr = ID3D11Device_CreateVertexShader(gpu->device, app_runos_machine_stretch_vs,
            sizeof(app_runos_machine_stretch_vs), LIB_NULL, &gpu->vertex);
        if (FAILED(hr)) return hr;
        hr = ID3D11Device_CreatePixelShader(gpu->device, app_runos_machine_stretch_ps,
            sizeof(app_runos_machine_stretch_ps), LIB_NULL, &gpu->pixel);
        if (FAILED(hr)) return hr;
    }
    if (linear) {
        /* D3D11's null sampler is linear clamp. Discard any earlier draw sampler. */
        ID3D11SamplerState *sampler = LIB_NULL;
        ID3D11DeviceContext_PSSetSamplers(gpu->context, 0, 1, &sampler);
        if (!gpu->linear_pixel)
            return ID3D11Device_CreatePixelShader(gpu->device, app_runos_machine_linear_ps,
                sizeof(app_runos_machine_linear_ps), LIB_NULL, &gpu->linear_pixel);
    }
    return S_OK;
}

static lib_bool app_runos_machine_retain_view(lib_u32 width, lib_u32 height, lib_u32 format)
{
    /* Single-level colour and luminance, at most 8 MiB per view. */
    return format <= APP_RUNOS_BOARD_L8 && width * height <= 2u * 1024 * 1024;
}

static lib_bool app_runos_machine_find_input(app_runos_machine_gpu *gpu,
    const app_runos_board_texture *tex, lib_u32 key, lib_u32 offset)
{
    app_runos_machine_input *input = &gpu->input[0];
    if (input->view && !app_runos_machine_retain_view(input->width, input->height, input->format >> 2))
        app_runos_machine_release_input(input);
    unsigned i = 0;
    while (i < APP_RUNOS_MACHINE_VIEWS) {
        const app_runos_machine_input *slot = &gpu->recent[i];
        if (slot->width == tex->width && slot->height == tex->height && slot->format == key &&
            slot->offset == offset) break;
        ++i;
    }
    const lib_bool found = i < APP_RUNOS_MACHINE_VIEWS;
    app_runos_machine_input hit = {0};
    if (found) hit = gpu->recent[i];
    else app_runos_machine_release_input(&gpu->recent[--i]);
    while (i) {
        gpu->recent[i] = gpu->recent[i - 1];
        --i;
    }
    gpu->recent[0] = *input;
    *input = hit;
    /* Exchanging a large active view for a small hit can also grow
     * history. Keep its newest prefix within the original budget. */
    UINT remaining = APP_RUNOS_MACHINE_VIEW_PIXELS;
    for (i = 0; i < APP_RUNOS_MACHINE_VIEWS; ++i) {
        const app_runos_machine_input *slot = &gpu->recent[i];
        const UINT pixels = slot->width * slot->height;
        if (pixels > remaining) break;
        remaining -= pixels;
    }
    for (; i < APP_RUNOS_MACHINE_VIEWS; ++i) app_runos_machine_release_input(&gpu->recent[i]);
    return found;
}

static HRESULT app_runos_machine_texture_view(app_runos_machine_gpu *gpu, unsigned unit,
    const app_runos_board_texture *tex, lib_bool forwarding)
{
    /* Native XRGB sampling supplies opaque alpha. Only L8 needs a shader swizzle. */
    static const DXGI_FORMAT formats[][2] = {
        [APP_RUNOS_BOARD_ARGB] = {DXGI_FORMAT_B8G8R8A8_UNORM, DXGI_FORMAT_B8G8R8A8_UNORM_SRGB},
        [APP_RUNOS_BOARD_XRGB] = {DXGI_FORMAT_B8G8R8X8_UNORM, DXGI_FORMAT_B8G8R8X8_UNORM_SRGB},
        [APP_RUNOS_BOARD_L8] = {DXGI_FORMAT_R8_UNORM},
        [APP_RUNOS_BOARD_BC1] = {DXGI_FORMAT_BC1_UNORM, DXGI_FORMAT_BC1_UNORM_SRGB},
        [APP_RUNOS_BOARD_BC2] = {DXGI_FORMAT_BC2_UNORM, DXGI_FORMAT_BC2_UNORM_SRGB},
        [APP_RUNOS_BOARD_BC3] = {DXGI_FORMAT_BC3_UNORM, DXGI_FORMAT_BC3_UNORM_SRGB},
        [APP_RUNOS_BOARD_V16U16] = {DXGI_FORMAT_R16G16_SNORM},
        [APP_RUNOS_BOARD_V8U8] = {DXGI_FORMAT_R8G8_SNORM},
        [APP_RUNOS_BOARD_Q8W8V8U8] = {DXGI_FORMAT_R8G8B8A8_SNORM}
    };
    const UINT srgb = (tex->address_v & APP_RUNOS_BOARD_SRGB_READ) != 0;
    const UINT autogen = (tex->address_v & APP_RUNOS_BOARD_AUTOGEN) != 0;
    const lib_u32 key = (tex->xrgb << 2) | (autogen << 1) | srgb;
    const lib_bool cache = !unit && app_runos_machine_retain_view(tex->width, tex->height, tex->xrgb);
    /* Forwarded pixels and padded rows share the transient layout.
     * Neither may overwrite a packed view with a valid CPU shadow. */
    const lib_u32 offset = cache && !forwarding && tex->pitch == app_runos_board_level_pitch(tex->width, tex->xrgb)
        ? tex->offset : LIB_UINT32_MAX;
    /* Alternating equal-sized surfaces need separate shadows. Offset
     * selects a candidate only. Pixel comparison still proves reuse. */
    if (gpu->input[unit].width == tex->width && gpu->input[unit].height == tex->height &&
        gpu->input[unit].format == key && gpu->input[unit].offset == offset) return S_FALSE;
    const UINT levels = app_runos_machine_texture_levels(tex);
    const UINT depth = app_runos_board_sample_depth(tex->xrgb);
    const UINT code = app_runos_board_sample_format(tex->xrgb);
    const DXGI_FORMAT format = formats[code][srgb];
    if (format == DXGI_FORMAT_UNKNOWN) return APP_RUNOS_MACHINE_BAD_DRAW;
    /* Retain only views with a bounded, single-level pixel layout. */
    if (cache && app_runos_machine_find_input(gpu, tex, key, offset)) return S_FALSE;
    app_runos_machine_release_input(&gpu->input[unit]);
    ID3D11Resource *resource;
    D3D11_SHADER_RESOURCE_VIEW_DESC cube = {0};
    HRESULT hr;
    if (depth) {
        const D3D11_TEXTURE3D_DESC desc = {tex->width, tex->height, depth, levels, format,
            D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0};
        ID3D11Texture3D *texture;
        hr = ID3D11Device_CreateTexture3D(gpu->device, &desc, LIB_NULL, &texture);
        if (FAILED(hr)) return hr;
        resource = (ID3D11Resource *)texture;
    } else {
        D3D11_TEXTURE2D_DESC desc = {tex->width, tex->height, levels, 1, format,
            {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0};
        if (autogen && levels > 1) {
            desc.BindFlags |= D3D11_BIND_RENDER_TARGET;
            desc.MiscFlags |= D3D11_RESOURCE_MISC_GENERATE_MIPS;
        }
        if (app_runos_board_sample_cube(tex->xrgb)) {
            desc.ArraySize = APP_RUNOS_BOARD_CUBE_FACES;
            desc.MiscFlags |= D3D11_RESOURCE_MISC_TEXTURECUBE;
            cube.Format = format;
            cube.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
            cube.TextureCube.MipLevels = levels;
        }
        ID3D11Texture2D *texture;
        hr = ID3D11Device_CreateTexture2D(gpu->device, &desc, LIB_NULL, &texture);
        if (FAILED(hr)) return hr;
        resource = (ID3D11Resource *)texture;
    }
    hr = ID3D11Device_CreateShaderResourceView(gpu->device, resource,
        cube.ViewDimension ? &cube : LIB_NULL, &gpu->input[unit].view);
    ID3D11Resource_Release(resource);
    if (FAILED(hr)) return hr;
    gpu->input[unit].width = tex->width;
    gpu->input[unit].height = tex->height;
    gpu->input[unit].format = key;
    gpu->input[unit].offset = offset;
    return S_OK;
}

static D3D11_BOX app_runos_machine_changed_box(const lib_u8 *copy, const lib_u8 *pixels,
    D3D11_BOX area, UINT pitch, UINT step)
{
    const UINT span = (area.right - area.left) * step;
    copy += area.left * step;
    pixels += area.left * step;
    /* Direct CPU and DMA stores can touch any row. Trim only proven
     * identical edges, keeping a single transfer for disjoint changes. */
    UINT top = area.top, bottom = area.bottom;
    while (top < bottom && !lib_memory_compare(copy + top * pitch, pixels + top * pitch, span)) ++top;
    if (top == bottom) return (D3D11_BOX){0};
    while (bottom > top + 1 && !lib_memory_compare(copy + (bottom - 1) * pitch,
        pixels + (bottom - 1) * pitch, span)) --bottom;
    /* The first changed row contains at least one differing byte.
     * Shrink its clean margins across the rest of the box. Halving
     * bounds failed comparisons logarithmically over the entire box. */
    UINT left = top * pitch, right = left + span;
    while (copy[left] == pixels[left]) ++left;
    while (copy[right - 1] == pixels[right - 1]) --right;
    left = (left - top * pitch) / step;
    right = (top * pitch + span - right) / step;
    for (UINT y = top + 1; y < bottom && (left || right); ++y) {
        const UINT start = y * pitch, end = start + span;
        while (left && lib_memory_compare(copy + start, pixels + start, left * step)) left /= 2;
        while (right && lib_memory_compare(copy + end - right * step,
            pixels + end - right * step, right * step)) right /= 2;
    }
    return (D3D11_BOX){area.left + left, top, 0, area.right - right, bottom, 1};
}

typedef struct app_runos_machine_tiles {
    /* An affine atlas instance needs at least three vertices of three vectors. */
    D3D11_BOX box[APP_RUNOS_BOARD_MESH_VECTORS / 9];
    unsigned count;
} app_runos_machine_tiles;

/* The first view often supplies the same desktop image to many draws.
 * Its lifetime fixes size and format. Compare the pixels themselves:
 * guest stores and DMA do not have to pass through this renderer. */
static lib_bool app_runos_machine_same_source(app_runos_machine_gpu *gpu,
    const app_runos_board_texture *tex, const lib_u8 *base, const D3D11_BOX *area, D3D11_BOX *rows, const app_runos_machine_tiles *tiles)
{
    if (!app_runos_machine_retain_view(tex->width, tex->height, tex->xrgb)) return LIB_FALSE;
    const UINT step = app_runos_board_sample_bytes(tex->xrgb);
    const UINT pitch = tex->width * step;
    const UINT bytes = pitch * tex->height;
    const lib_u8 *pixels = base + tex->offset;
    if (tex->pitch != pitch) {
        lib_release(gpu->input[0].pixels);
        gpu->input[0].pixels = LIB_NULL;
        return LIB_FALSE;
    }
    lib_u8 *copy = gpu->input[0].pixels;
    if (!copy) {
        copy = lib_allocate(bytes);
        if (!copy) return LIB_FALSE;
        gpu->input[0].pixels = copy;
        lib_memory_copy(copy, pixels, bytes);
        return LIB_FALSE;
    }
    /* Disjoint sprites may span most of a texture. On the first
     * difference, update the union to retain one upload per draw. */
    for (unsigned i = 0; i < tiles->count; ++i) {
        if (app_runos_machine_changed_box(copy, pixels, tiles->box[i], pitch, step).bottom) break;
        if (i + 1 == tiles->count) return LIB_TRUE;
    }
    const D3D11_BOX all = {0, 0, 0, tex->width, tex->height, 1};
    *rows = app_runos_machine_changed_box(copy, pixels, area ? *area : all, pitch, step);
    if (!rows->bottom) return LIB_TRUE;
    /* Keep the shadow in sync with exactly the rectangle being uploaded.
     * The trimmed margins have already compared equal. */
    const UINT span = (rows->right - rows->left) * step;
    if (span == pitch) {
        const UINT offset = rows->top * pitch;
        lib_memory_copy(copy + offset, pixels + offset, (rows->bottom - rows->top) * pitch);
    } else {
        for (UINT y = rows->top; y < rows->bottom; ++y) {
            const UINT offset = y * pitch + rows->left * step;
            lib_memory_copy(copy + offset, pixels + offset, span);
        }
    }
    return LIB_FALSE;
}

/* Only a single-level 2D view can supply a restricted rectangle. */
static void app_runos_machine_upload(ID3D11DeviceContext *ctx, ID3D11Resource *source,
    ID3D11ShaderResourceView *view, const app_runos_board_texture *tex, const lib_u8 *base,
    const D3D11_BOX *rows)
{
    const UINT format = app_runos_board_sample_format(tex->xrgb);
    const UINT levels = app_runos_board_sample_levels(tex->xrgb);
    const UINT host_levels = app_runos_machine_texture_levels(tex);
    const UINT faces = app_runos_board_sample_cube(tex->xrgb) ? APP_RUNOS_BOARD_CUBE_FACES : 1;
    UINT width = tex->width, height = tex->height, pitch = tex->pitch;
    UINT depth = app_runos_board_sample_depth(tex->xrgb);
    const UINT stride = faces > 1 ? app_runos_board_chain_bytes(width, height, format, levels) : 0;
    const lib_u8 *data = base + tex->offset;
    if (rows) data += rows->top * pitch + rows->left * app_runos_board_sample_bytes(format);
    for (UINT level = 0; ; ++level) {
        const UINT slice = pitch * app_runos_board_level_rows(height, format);
        for (UINT face = 0; face < faces; ++face)
            ID3D11DeviceContext_UpdateSubresource(ctx, source, face * host_levels + level,
                rows, data + face * stride, pitch, slice);
        if (level + 1 == levels) break;
        data += slice * (depth ? depth : 1);
        if (depth > 1) depth >>= 1;
        if (width > 1) width >>= 1;
        if (height > 1) height >>= 1;
        pitch = app_runos_board_level_pitch(width, format);
    }
    if (host_levels > levels) ID3D11DeviceContext_GenerateMips(ctx, view);
}

static void app_runos_machine_seed(app_runos_machine_gpu *gpu, ID3D11Resource *target,
    const app_runos_board_render *job, const lib_u8 *base, D3D11_BOX box)
{
    if (box.left >= box.right || box.top >= box.bottom) return;
    ID3D11DeviceContext_UpdateSubresource(gpu->context, target, 0,
        &box, base + job->offset + box.top * job->pitch + box.left * 4u, job->pitch, 0);
}

static lib_bool app_runos_machine_contains(const D3D11_BOX *outer, const D3D11_BOX *inner)
{
    return outer->left <= inner->left && outer->top <= inner->top &&
        outer->right >= inner->right && outer->bottom >= inner->bottom;
}

/* Extend a resident rectangle only if the union has no holes. Neither
 * seed over earlier GPU writes nor collect unowned pixels in the gap. */
static lib_bool app_runos_machine_extend(app_runos_machine_gpu *gpu, ID3D11Resource *target,
    const app_runos_board_render *job, const lib_u8 *base, const D3D11_BOX *old, D3D11_BOX *next)
{
    const UINT l = min(old->left, next->left), r = max(old->right, next->right);
    const UINT t = min(old->top, next->top), b = max(old->bottom, next->bottom);
    if (app_runos_machine_contains(old, next)) {
        *next = *old;
        return LIB_TRUE;
    }
    if ((l < old->left || r > old->right) && (next->top != t || next->bottom != b)) return LIB_FALSE;
    if ((t < old->top || b > old->bottom) && (next->left != l || next->right != r)) return LIB_FALSE;
    if (next->left > old->right || next->right < old->left ||
        next->top > old->bottom || next->bottom < old->top) return LIB_FALSE;
    app_runos_machine_seed(gpu, target, job, base, (D3D11_BOX){l, t, 0, r, old->top, 1});
    app_runos_machine_seed(gpu, target, job, base, (D3D11_BOX){l, old->bottom, 0, r, b, 1});
    app_runos_machine_seed(gpu, target, job, base, (D3D11_BOX){l, old->top, 0, old->left, old->bottom, 1});
    app_runos_machine_seed(gpu, target, job, base, (D3D11_BOX){old->right, old->top, 0, r, old->bottom, 1});
    *next = (D3D11_BOX){l, t, 0, r, b, 1};
    return LIB_TRUE;
}

/* A posted draw can inherit an identical target. The previous staging
 * copy is already ordered before this copy on the immediate context.
 * Read only the uncovered bands from guest memory. */
static void app_runos_machine_inherit(app_runos_machine_gpu *gpu, ID3D11Resource *target,
    const app_runos_board_render *job, const lib_u8 *base, D3D11_BOX box)
{
    const app_runos_machine_completion *prev = &gpu->back;
    const UINT l = max(box.left, prev->read_x), t = max(box.top, prev->read_y);
    const UINT r = min(box.right, prev->read_x + prev->read_width);
    const UINT b = min(box.bottom, prev->read_y + prev->read_rows);
    if (l >= r || t >= b) {
        app_runos_machine_seed(gpu, target, job, base, box);
        return;
    }
    const D3D11_BOX overlap = {l, t, 0, r, b, 1};
    ID3D11DeviceContext_CopySubresourceRegion(gpu->context, target,
        0, l, t, 0, (ID3D11Resource *)gpu->spare.surface, 0, &overlap);
    app_runos_machine_extend(gpu, target, job, base, &overlap, &box);
}

typedef struct app_runos_machine_binding {
    app_runos_board_texture texture;
    const app_runos_board_render *pending;
    D3D11_BOX forwarded;
} app_runos_machine_binding;

/* The first DMA still owns its written rectangle on the GPU.
 * Complete only the requested sampler footprint from guest memory.
 * Later draws can have a different footprint, even for the same view. */
static void app_runos_machine_forward_pixels(app_runos_machine_gpu *gpu,
    app_runos_machine_binding *binding, const lib_u8 *base, const D3D11_BOX *area)
{
    const D3D11_BOX all = {0, 0, 0, binding->texture.width, binding->texture.height, 1};
    /* Only this stopped-VP submission owns the binding. Never infer
     * coverage across a gap between two disjoint requests. */
    const D3D11_BOX requested = area ? *area : all;
    if (app_runos_machine_contains(&binding->forwarded, &requested)) return;
    binding->forwarded = requested;
    app_runos_machine_input *input = &gpu->input[0];
    ID3D11Resource *source;
    ID3D11ShaderResourceView_GetResource(input->view, &source);
    app_runos_machine_inherit(gpu, source, binding->pending, base, requested);
    ID3D11Resource_Release(source);
}

static HRESULT app_runos_machine_inputs(app_runos_machine_gpu *gpu, const app_runos_board_control *control,
    const lib_u8 *base, lib_u32 sampled, app_runos_machine_binding *resident, const D3D11_BOX *area,
    const app_runos_machine_tiles *tiles)
{
    /* A sampler can change dimension across draws. Clear unused banks too. */
    ID3D11ShaderResourceView *views[3 * APP_RUNOS_BOARD_SAMPLERS] = {0};
    for (unsigned i = 0; i < APP_RUNOS_BOARD_SAMPLERS; ++i) {
        if (!(sampled & (1u << i))) {
            if (i && gpu->input[i].view) app_runos_machine_release_input(&gpu->input[i]);
            continue;
        }
        const app_runos_board_texture tex = app_runos_machine_texture(control, i);
        const lib_bool bound = !i && resident->texture.width &&
            !lib_memory_compare(&resident->texture, &tex, sizeof(tex));
        HRESULT hr = app_runos_machine_texture_view(gpu, i, &tex, bound && resident->pending);
        if (FAILED(hr)) return hr;
        ID3D11Resource *source;
        const unsigned bank = app_runos_board_sample_depth(tex.xrgb) ? 2 : (app_runos_board_sample_cube(tex.xrgb) ? 1 : 0);
        views[i + bank * APP_RUNOS_BOARD_SAMPLERS] = gpu->input[i].view;
        /* Slot zero survives intervening untextured draws. This proof is
         * local to one VP-stopped submission with no intervening DMA. */
        if (!i) {
            if (bound) {
                if (resident->pending) app_runos_machine_forward_pixels(gpu, resident, base, area);
                continue;
            }
            resident->pending = LIB_NULL;
            if (area) resident->texture.width = 0;
            else resident->texture = tex;
        }
        D3D11_BOX rows = {0};
        if (!i && app_runos_machine_same_source(gpu, &tex, base, area, &rows, tiles)) continue;
        ID3D11ShaderResourceView_GetResource(gpu->input[i].view, &source);
        app_runos_machine_upload(gpu->context, source, gpu->input[i].view, &tex, base,
            rows.bottom ? &rows : LIB_NULL);
        ID3D11Resource_Release(source);
    }
    ID3D11DeviceContext_PSSetShaderResources(gpu->context, 0, 3 * APP_RUNOS_BOARD_SAMPLERS, views);
    return S_OK;
}

/* Recognize only straight-line orthographic position calculations.
 * Other outputs cannot affect coverage. Keep the ordinary viewport
 * for control flow, unknown transforms and non-triangle primitives. */
static unsigned app_runos_machine_projection(const app_runos_board_program *vs)
{
    static const app_runos_board_instruction direct[] = {
        {9,48,1,0,{{12,0xe4,0,0},{17,0xe4,0,0}}}, {9,48,2,0,{{12,0xe4,0,0},{18,0xe4,0,0}}},
        {9,48,4,0,{{12,0xe4,0,0},{19,0xe4,0,0}}}, {9,48,8,0,{{12,0xe4,0,0},{20,0xe4,0,0}}}
    };
    static const app_runos_board_instruction expand = {4,0,15,0,{{12,0x24,0,0},{16,0x40,0,0},{16,0x15,0,0}}};
    /* UV arithmetic may precede projection or follow it. Only accept
     * a complete contiguous XYW sequence with its matching constants. */
    const unsigned start = vs->count >= 7 && vs->code[2].opcode == 9 &&
        vs->code[2].source[1].slot == 18 ? 2 : 8;
    const unsigned char col = start == 2 ? 18 : 20;
    const app_runos_board_instruction project[] = {
        {9,1,1,0,{{0,0xe4,0,0},{col,0xe4,0,0}}}, {9,1,2,0,{{0,0xe4,0,0},{col+1,0xe4,0,0}}},
        {9,0,1,0,{{0,0xe4,0,0},{col+2,0xe4,0,0}}}, {4,48,3,0,{{0,0,0,0},{col+3,0xe4,0,0},{1,0xe4,0,0}}},
        {1,48,8,0,{{0,0,0,0}}}
    };
    if (vs->count > APP_RUNOS_BOARD_INSTRUCTIONS) return 0;
    if (vs->count >= 4 && !lib_memory_compare(vs->code, direct, sizeof(direct))) {
        for (unsigned i = 4; i < vs->count; ++i)
            if (vs->code[i].destination == 48 || (vs->code[i].opcode >= 25 && vs->code[i].opcode <= 29))
                return 0;
        return 1;
    }
    if (vs->count < start + 5 || lib_memory_compare(vs->code, &expand, sizeof(expand)) ||
        lib_memory_compare(vs->code + start, project, sizeof(project))) return 0;
    /* The other instructions write Z, varyings or temporaries, never
     * r0 or position XYW. r1.xy is fully overwritten by project. */
    for (unsigned i = 1; i < vs->count; ++i) {
        if (i >= start && i < start + 5) continue;
        const app_runos_board_instruction *op = vs->code + i;
        if (!op->destination || op->opcode > 9 ||
            (op->destination == 48 && op->mask != 4)) return 0;
    }
    return col - 16;
}

/* UV interpolation only needs a constant positive W. The stricter
 * screen-space translation bounds apply to destination coverage. */
static unsigned app_runos_machine_unit_projection(const app_runos_board_strip *strip)
{
    const unsigned first = app_runos_machine_projection(&strip->vertex);
    if (!first) return 0;
    static const float unit_w[] = {0,0,0,1};
    const unsigned w = first == 1 ? 4 : first + 2;
    return lib_memory_compare(strip->constants[0][w], unit_w, sizeof(unit_w)) ? 0 : first;
}

/* Under these bounds the largest projected product is at most
 * 32768 pixels. FP32 rounding, clip and subpixel snapping fit inside
 * one pixel. Round outwards even when the triangle is off screen. */
static lib_bool app_runos_machine_pixel_origin(const app_runos_board_strip *strip, double *ox, double *oy)
{
    const unsigned first = app_runos_machine_unit_projection(strip);
    if (!first) return LIB_FALSE;
    float c[8][4];
    lib_memory_copy(c, strip->constants[0], sizeof(c));
    const float *x = c[first], *y = c[first + 1];
    const float width = (float)strip->state.width, height = (float)strip->state.height;
    const float axes[][3] = {{2.f / width,0,0},{0,-2.f / height,0}};
    if (lib_memory_compare(x, axes[0], sizeof(axes[0])) ||
        lib_memory_compare(y, axes[1], sizeof(axes[1]))) return LIB_FALSE;
    double dx = x[3], dy = y[3];
    if (first != 1) {
        if (c[0][0] != 1 || c[0][1] != 0 || x[3] != -1 || y[3] != 1) return LIB_FALSE;
        dx += c[first + 3][0];
        dy += c[first + 3][1];
    }
    if (!(dx >= -2 && dx <= 2 && dy >= -2 && dy <= 2)) return LIB_FALSE;
    *ox = strip->state.x + (dx + 1) * width / 2 + 0.5;
    *oy = strip->state.y + (1 - dy) * height / 2 + 0.5;
    return LIB_TRUE;
}

static void app_runos_machine_coverage(const app_runos_board_control *control, lib_u32 mesh_width,
    lib_i32 *left, lib_i32 *top, lib_i32 *right, lib_i32 *bottom)
{
    const app_runos_board_strip *strip = &control->strip;
    double dx, dy;
    if (!app_runos_machine_pixel_origin(strip, &dx, &dy)) return;
    lib_i32 l = *right, t = *bottom, r = *left, b = *top;
    /* Dense batches store position at register zero of every vertex.
     * Bound the union before narrowing the clip, including the last
     * instance. One unproven coordinate retains the complete clip. */
    const lib_u32 count = strip->count * (mesh_width ? strip->inputs[0][0][0] : 1);
    const lib_u8 *positions = mesh_width ? control->draw_data + APP_RUNOS_BOARD_COMPACT_BYTES :
        (const lib_u8 *)strip->inputs;
    const lib_u32 stride = mesh_width ? mesh_width * 16 : sizeof(strip->inputs[0]);
    for (unsigned i = 0; i < count; ++i) {
        float v[4];
        lib_memory_copy(v, positions + i * stride, sizeof(v));
        for (unsigned j = 0; j < 3; ++j)
            if (!(v[j] >= -16384 && v[j] <= 16384)) return;
        if (v[3] != 1) return;
        lib_i32 px = (lib_i32)(v[0] + dx), py = (lib_i32)(v[1] + dy);
        if (px - 1 < l) l = px - 1;
        if (py - 1 < t) t = py - 1;
        if (px + 2 > r) r = px + 2;
        if (py + 2 > b) b = py + 2;
    }
    if (l > *left) *left = l;
    if (t > *top) *top = t;
    if (r < *right) *right = r;
    if (b < *bottom) *bottom = b;
}

/* Only the clipped viewport can change. Keep guest writes elsewhere intact
 * while the command is running, including other pixels on the same row. */
static lib_bool app_runos_machine_draw_box(const app_runos_board_control *control, lib_u32 groups,
    lib_u32 mesh_width, D3D11_BOX *box)
{
    const app_runos_board_strip *strip = &control->strip;
    lib_i32 left = (lib_i32)strip->state.x, top = (lib_i32)strip->state.y;
    lib_i32 right = left + (lib_i32)strip->state.width, bottom = top + (lib_i32)strip->state.height;
    if (strip->state.clip) {
        if (strip->state.scissor[0] > left) left = strip->state.scissor[0];
        if (strip->state.scissor[1] > top) top = strip->state.scissor[1];
        if (strip->state.scissor[2] < right) right = strip->state.scissor[2];
        if (strip->state.scissor[3] < bottom) bottom = strip->state.scissor[3];
    }
    if ((!groups || mesh_width) && strip->count >= 3)
        app_runos_machine_coverage(control, mesh_width, &left, &top, &right, &bottom);
    if (left >= right || top >= bottom) return LIB_FALSE;
    *box = (D3D11_BOX){(UINT)left, (UINT)top, 0, (UINT)right, (UINT)bottom, 1};
    return LIB_TRUE;
}

/* Match complete instructions after normal validation. No guest identifiers
 * or cached handles participate in shader selection. */
static lib_bool app_runos_machine_image_program(const app_runos_board_program *program)
{
    static const app_runos_board_instruction sample = {66, 0, 15, 0, {{16, 0xe4, 0, 1}}};
    static const app_runos_board_instruction multiply = {5, 0, 15, 0, {{0, 0xe4, 0, 0}, {17, 0xe4, 0, 1}}};
    static const app_runos_board_instruction alpha = {1, 0, 8, 0, {{16, 0, 0, 0}}};
    static const app_runos_board_instruction output = {1, 48, 15, 0, {{0, 0xe4, 0, 0}}};
    static const app_runos_board_instruction diffuse = {66, 0, 15, 0, {{12, 0xe4, 0, 0}}};
    static const app_runos_board_instruction color = {5, 0, 15, 0, {{0, 0xe4, 0, 0}, {23, 0xe4, 0, 1}}};
    static const app_runos_board_instruction modulation = {5, 0, 15, 0, {{0, 0xe4, 0, 0}, {16, 0xe4, 0, 1}}};
    static const app_runos_board_instruction opacity = {5, 0, 15, 0, {{0, 0xe4, 0, 0}, {16, 0xff, 0, 0}}};
    const lib_u32 n = program->count;
    const app_runos_board_instruction *ops = program->code;
    if (n < 2 || n > 4 || lib_memory_compare(ops + n - 1, &output, sizeof(output))) return LIB_FALSE;
    if (!lib_memory_compare(ops, &sample, sizeof(sample)))
        return n == 2 || (n == 3 && (!lib_memory_compare(ops + 1, &multiply, sizeof(multiply)) ||
            !lib_memory_compare(ops + 1, &alpha, sizeof(alpha))));
    return n >= 3 && !lib_memory_compare(ops, &diffuse, sizeof(diffuse)) &&
        !lib_memory_compare(ops + 1, &color, sizeof(color)) &&
        (n == 3 || !lib_memory_compare(ops + 2, &modulation, sizeof(modulation)) ||
            !lib_memory_compare(ops + 2, &opacity, sizeof(opacity)));
}

/* Eight independent UVs, two vectors of scalar weights and a final
 * colour interpolation. Match every operand before specializing. */
static lib_bool app_runos_machine_unpacked_filter(const app_runos_board_instruction *ops)
{
    static const unsigned char sample[] = {0,7,2,9,4,11,6,1};
    static const unsigned char sum[] = {8,10,0,2,4,8,3,10};
    static const app_runos_board_instruction finish[] = {
        {1,5,8,0,{{19,0xff,1,0}}},
        {2,0,8,0,{{5,0xff,0,0},{16,0,0,0}}},
        {1,10,8,0,{{16,0,0,0}}},
        {4,2,15,0,{{10,0xe4,0,0},{0,0xff,0,0},{19,0xe4,0,0}}},
        {1,48,15,0,{{2,0xe4,0,0}}}
    };
    for (unsigned i = 0; i < 8; ++i) {
        const app_runos_board_instruction fetch = {66,sample[i],15,0,
            {{i ? 15 + i : 12,0xe4,0,i != 0}}};
        const app_runos_board_instruction weight = {i ? 4 : 5,sum[i],7,0,
            {{sample[i],0xe4,0,0},{17 + i / 4,0x55 * (i % 4),0,0},
             {i ? sum[i - 1] : 0,i ? 0xe4 : 0,0,0}}};
        if (lib_memory_compare(ops + i, &fetch, sizeof(fetch)) ||
            lib_memory_compare(ops + 8 + i, &weight, sizeof(weight))) return LIB_FALSE;
    }
    return !lib_memory_compare(ops + 16, finish, sizeof(finish));
}

/* Packed UV pairs feed a separable eight-tap RGB filter. Check every
 * operand, including masks and modifiers, before using the native path. */
static lib_bool app_runos_machine_filter_program(const app_runos_board_program *program)
{
    static const unsigned char order[] = {0, 4, 5, 1, 6, 2, 7, 3};
    static const app_runos_board_instruction tint[] = {
        {5, 0, 8, 0, {{0, 0x55, 0, 0}, {16, 0, 0, 0}}},
        {4, 0, 8, 0, {{0, 0, 0, 0}, {16, 0x55, 0, 0}, {0, 0xff, 0, 0}}},
        {4, 0, 8, 0, {{0, 0xaa, 0, 0}, {16, 0xaa, 0, 0}, {0, 0xff, 0, 0}}},
        {5, 0, 7, 0, {{0, 0xe4, 0, 0}, {25, 0, 0, 0}}},
        {4, 0, 7, 0, {{0, 0xff, 0, 0}, {26, 0xe4, 0, 0}, {0, 0xe4, 0, 0}}},
        {2, 0, 7, 0, {{0, 0xe4, 0, 0}, {27, 0xe4, 0, 0}}}
    };
    const unsigned n = program->count;
    if (n == 21) return app_runos_machine_unpacked_filter(program->code);
    if (n != 26 && n != 32) return LIB_FALSE;
    const app_runos_board_instruction *ops = program->code;
    const app_runos_board_instruction alpha = {1, 0, 8, 0, {{16, n == 26 ? 0 : 0xff, 0, 0}}};
    const app_runos_board_instruction output = {1, 48, 15, 0, {{0, 0xe4, 0, 0}}};
    if (lib_memory_compare(ops + n - 1, &output, sizeof(output)) ||
        lib_memory_compare(ops + n - 2, &alpha, sizeof(alpha)) ||
        (n == 32 && lib_memory_compare(ops + 24, tint, sizeof(tint)))) return LIB_FALSE;
    for (unsigned char i = 0; i < 8; ++i) {
        const unsigned char tap = order[i];
        const app_runos_board_instruction uv = {1, i / 2, 1 + i % 2, 0,
            {{16 + i / 2, i % 2 ? 0xff : 0xaa, 0, 1}}};
        const app_runos_board_instruction sample = {66, tap, 15, 0,
            {{tap < 4 ? tap : tap + 12, 0xe4, 0, tap >= 4}}};
        const app_runos_board_instruction weight = {4, 0, 7, 0,
            {{17 + i, 0xe4, 0, 0}, {tap, 0xe4, 0, 0}, {0, 0xe4, 0, 0}}};
        const app_runos_board_instruction first = {5, 0, 7, 0, {{0, 0xe4, 0, 0}, {17, 0xe4, 0, 0}}};
        if (lib_memory_compare(ops + i, &uv, sizeof(uv)) ||
            lib_memory_compare(ops + 8 + i, &sample, sizeof(sample)) ||
            lib_memory_compare(ops + 16 + i, i ? &weight : &first, sizeof(weight))) return LIB_FALSE;
    }
    return LIB_TRUE;
}

static HRESULT app_runos_machine_native_pixel(app_runos_machine_gpu *gpu,
    const app_runos_board_program *program, ID3D11PixelShader **pixel)
{
    const lib_bool image = app_runos_machine_image_program(program);
    if (!image && !app_runos_machine_filter_program(program)) return S_OK;
    ID3D11PixelShader **slot = image ? &gpu->image_pixel : &gpu->filter_pixel;
    if (!*slot) {
        HRESULT hr = ID3D11Device_CreatePixelShader(gpu->device,
            image ? app_runos_machine_image_ps : app_runos_machine_filter_ps,
            image ? sizeof(app_runos_machine_image_ps) : sizeof(app_runos_machine_filter_ps), LIB_NULL, slot);
        if (FAILED(hr)) return hr;
    }
    *pixel = *slot;
    return S_OK;
}

/* Recognize both affine output components, including the addends.
 * The projection check already covers positions and constant W. */
static lib_bool app_runos_machine_atlas_uv(const app_runos_board_program *vs)
{
    if (vs->count != 15) return LIB_FALSE;
    for (unsigned axis = 0; axis < 2; ++axis) {
        const app_runos_board_instruction row[] = {
            {5,1,3,0,{{16,0xe4,0,1},{18+axis,0xe4,0,0}}},
            {2,1,1,0,{{1,0x55,0,0},{1,0,0,0}}},
            {2,51,1u << axis,0,{{1,0,0,0},{18+axis,0xaa,0,0}}}
        };
        if (lib_memory_compare(vs->code + 2 + axis * 3, row, sizeof(row))) return LIB_FALSE;
    }
    return vs->code[1].destination == 48 && vs->code[13].destination == 49 &&
        vs->code[14].destination == 52;
}

/* Bound intermediates as well as the result. With ordinary FP32
 * inputs this keeps rounding inside the existing extra texel. */
static lib_bool app_runos_machine_atlas_point(float uv[2], float rows[2][4])
{
    const float u = uv[0], v = uv[1];
    if (!(u >= -16384 && u <= 16384 && v >= -16384 && v <= 16384)) return LIB_FALSE;
    for (unsigned axis = 0; axis < 2; ++axis) {
        const float *row = rows[axis];
        if (!(row[0] >= -2 && row[0] <= 2 && row[1] >= -2 && row[1] <= 2)) return LIB_FALSE;
        const float x = u * row[0], y = v * row[1];
        if (!(x >= -2 && x <= 2 && y >= -2 && y <= 2)) return LIB_FALSE;
        uv[axis] = (x + y) + row[2];
    }
    return LIB_TRUE;
}

/* Projected triangles can pass one image coordinate or eight filter
 * taps straight through. Check the complete set of varying writes. */
static unsigned app_runos_machine_uv_slot(const app_runos_board_strip *strip, unsigned taps, unsigned *atlas)
{
    const app_runos_board_program *vs = &strip->vertex;
    if (taps == 8 && strip->pixel.count == 21) {
        static const app_runos_board_instruction transform[] = {
            {5,11,15,0,{{12,0,0,0},{16,0xe4,0,0}}},
            {4,11,15,0,{{12,0x55,0,0},{17,0xe4,0,0},{11,0xe4,0,0}}},
            {4,11,15,0,{{12,0xaa,0,0},{18,0xe4,0,0},{11,0xe4,0,0}}},
            {2,48,15,0,{{19,0xe4,0,0},{11,0xe4,0,0}}},
            {1,58,15,0,{{13,0xe4,0,0}}}
        };
        if (vs->count != 13 || lib_memory_compare(vs->code, transform, sizeof(transform))) return 0;
        float rows[4][4];
        lib_memory_copy(rows, strip->constants[0], sizeof(rows));
        for (unsigned i = 0; i < 4; ++i)
            if (rows[i][3] != (float)(i == 3)) return 0;
        for (unsigned i = 0; i < taps; ++i) {
            const app_runos_board_instruction move = {1,i ? 50 + i : 49,3,0,{{16 + i,0xe4,0,1}}};
            if (lib_memory_compare(vs->code + 5 + i, &move, sizeof(move))) return 0;
        }
        return 2;
    }
    const unsigned first = app_runos_machine_unit_projection(strip);
    if (!first) return 0;
    if (taps == 1 && strip->pixel.code[0].source[0].slot == 12) {
        /* Diffuse image programs sample link zero. The optional
         * modulation occupies a separate varying and input. */
        static const app_runos_board_instruction color = {1,58,15,0,{{16,0,0,0}}};
        static const app_runos_board_instruction single = {1,49,3,0,{{13,0xe4,0,0}}};
        static const app_runos_board_instruction pair[] = {
            {1,49,3,0,{{16,0xe4,0,1}}}, {1,51,15,0,{{13,0xe4,0,0}}}
        };
        /* The diffuse variant computes the same affine UV with two
         * temporaries and sends it to link zero instead of link one. */
        static const app_runos_board_instruction affine[] = {
            {5,1,3,0,{{16,0xe4,0,1},{21,0xe4,0,0}}},
            {5,0,3,0,{{16,0xe4,0,1},{22,0xe4,0,0}}},
            {2,1,8,0,{{1,0x55,0,0},{1,0,0,0}}},
            {2,0,8,0,{{0,0x55,0,0},{0,0,0,0}}},
            {2,49,1,0,{{1,0xff,0,0},{21,0xaa,0,0}}},
            {2,49,2,0,{{0,0xff,0,0},{22,0xaa,0,0}}}
        };
        if (first == 1 && vs->count == 12 && vs->code[10].destination == 58 &&
            vs->code[11].destination == 51 && !lib_memory_compare(vs->code + 4, affine, sizeof(affine))) {
            *atlas = 5;
            return 2;
        }
        if (first != 1 || vs->count < 6 || lib_memory_compare(vs->code + 4, &color, sizeof(color))) return 0;
        if (vs->count == 6 && !lib_memory_compare(vs->code + 5, &single, sizeof(single))) return 1;
        if (vs->count == 7 && !lib_memory_compare(vs->code + 5, pair, sizeof(pair))) return 2;
        return 0;
    }
    static const float expand[] = {1,0};
    if (lib_memory_compare(strip->constants[0][0], expand, sizeof(expand))) return 0;
    if (first == 4 && taps == 1 && app_runos_machine_atlas_uv(vs)) {
        *atlas = 2;
        return 2;
    }
    if (first != 2 || vs->count != 8 + taps || vs->code[7].destination != 49) return 0;
    for (unsigned i = 0; i < taps; ++i) {
        const app_runos_board_instruction move = {1, 51 + i / 2, i % 2 ? 12 : 3, 0,
            {{16 + i, i % 2 ? 0x44 : 0xe4, 0, 1}}};
        if (lib_memory_compare(vs->code + 8 + i, &move, sizeof(move))) return 0;
    }
    return 2;
}

/* With constant positive W, interpolated UV lies between the vertex
 * extrema. Include a texel for linear sampling and one for rounding.
 * Clamp the coordinates before expansion, including off-image quads. */
static lib_bool app_runos_machine_sample_box(const app_runos_board_control *control,
    unsigned width, unsigned taps, D3D11_BOX *area, app_runos_machine_tiles *tiles)
{
    const app_runos_board_strip *strip = &control->strip;
    const app_runos_board_texture tex = app_runos_machine_texture(control, 0);
    if (strip->count < 3 || tex.address_u != D3D11_TEXTURE_ADDRESS_CLAMP ||
        (tex.address_v & 15u) != D3D11_TEXTURE_ADDRESS_CLAMP || (tex.address_v & APP_RUNOS_BOARD_AUTOGEN) ||
        (tex.min_filter & 15u) > 2 || (tex.mag_filter & 15u) > 2) return LIB_FALSE;
    unsigned atlas = 0;
    const unsigned slot = app_runos_machine_uv_slot(strip, taps, &atlas);
    if (!slot || (width && width < slot + taps)) return LIB_FALSE;
    float rows[2][4];
    if (atlas) lib_memory_copy(rows, strip->constants[0] + atlas, sizeof(rows));
    const lib_u8 *data = control->draw_data + APP_RUNOS_BOARD_COMPACT_BYTES;
    UINT l = tex.width, t = tex.height, r = 0, b = 0;
    const lib_bool split = atlas && width && strip->inputs[0][0][0] <= APP_RUNOS_BOARD_MESH_VECTORS / 9;
    UINT left = l, top = t, right = 0, bottom = 0;
    const UINT vertices = strip->count * (width ? strip->inputs[0][0][0] : 1);
    for (unsigned i = 0; i < vertices; ++i, data += width * 16) {
        float pos[4];
        const lib_u8 *coords = width ? data + slot * 16 :
            slot == 1 ? (const lib_u8 *)strip->inputs[i][1] : (const lib_u8 *)strip->extra_inputs[i];
        lib_memory_copy(pos, width ? data : (const lib_u8 *)strip->inputs[i], sizeof(pos));
        if (pos[3] != 1) return LIB_FALSE;
        for (unsigned j = 0; j < taps; ++j) {
            float uv[2];
            lib_memory_copy(uv, coords + j * 16, sizeof(uv));
            if (atlas && !app_runos_machine_atlas_point(uv, rows)) return LIB_FALSE;
            if (!(uv[0] >= -1 && uv[0] <= 2 && uv[1] >= -1 && uv[1] <= 2)) return LIB_FALSE;
            const UINT x = (UINT)(min(1.f, max(0.f, uv[0])) * tex.width);
            const UINT y = (UINT)(min(1.f, max(0.f, uv[1])) * tex.height);
            l = min(l, x);
            t = min(t, y);
            r = max(r, x);
            b = max(b, y);
        }
        if (split ? (i + 1) % strip->count : i + 1 != vertices) continue;
        *area = (D3D11_BOX){l > 2 ? l - 2 : 0, t > 2 ? t - 2 : 0, 0,
            min(r + 3, tex.width), min(b + 3, tex.height), 1};
        if (!split) break;
        tiles->box[i / strip->count] = *area;
        left = min(left, area->left);
        top = min(top, area->top);
        right = max(right, area->right);
        bottom = max(bottom, area->bottom);
        l = tex.width;
        t = tex.height;
        r = b = 0;
    }
    if (split) {
        *area = (D3D11_BOX){left, top, 0, right, bottom, 1};
        tiles->count = strip->inputs[0][0][0];
        return LIB_TRUE;
    }
    return area->left || area->top || area->right < tex.width || area->bottom < tex.height;
}

static HRESULT app_runos_machine_stretch(app_runos_machine_gpu *gpu,
    const app_runos_board_control *control, const lib_u8 *base, D3D11_BOX *box,
    app_runos_machine_binding *resident, const D3D11_BOX *valid, lib_bool inherit)
{
    const app_runos_board_render *job = &control->render;
    const app_runos_board_strip *strip = &control->strip;
    ID3D11DeviceContext *ctx = gpu->context;
    D3D11_VIEWPORT viewport;
    ID3D11VertexShader *vertex;
    ID3D11PixelShader *pixel;
    ID3D11DepthStencilView *depth = LIB_NULL;
    lib_u32 sampled = 0;
    UINT count = strip->count;
    const lib_u32 bytes = count ? (control->packets - 1u) * (lib_u32)sizeof(app_runos_board_packet) : 0;
    const int mesh = app_runos_board_mesh_length(bytes);
    const lib_u32 groups = mesh ? strip->inputs[0][0][0] : app_runos_board_batch_count(bytes);
    const lib_u32 width = mesh ? strip->inputs[0][0][1] : groups ? 3 : 0;
    if (count) {
        const lib_bool extended = app_runos_machine_extended(control);
        HRESULT hr = app_runos_machine_strip_bind(gpu, control, extended, groups, width, &sampled);
        if (FAILED(hr)) return hr;
        if (!app_runos_machine_draw_box(control, groups, mesh ? width : 0, box)) return S_FALSE;
        if (strip->state.depth_func) {
            static const app_runos_board_stencil plain = {0};
            hr = app_runos_machine_depth_bind(gpu, &strip->state, extended ? &strip->stencil : &plain, base);
            if (FAILED(hr)) return hr;
            if (!gpu->depth_pixel) {
                hr = ID3D11Device_CreatePixelShader(gpu->device, app_runos_machine_depth_ps,
                    sizeof(app_runos_machine_depth_ps), LIB_NULL, &gpu->depth_pixel);
                if (FAILED(hr)) return hr;
            }
            depth = gpu->depth_view;
        }
        /* Extending an inherited clip from guest RAM could miss earlier
         * GPU writes that are still awaiting their first collection. */
        if (inherit && valid && !app_runos_machine_contains(valid, box)) return S_FALSE;
        ID3D11Resource *target = (ID3D11Resource *)gpu->target.surface;
        if (inherit && !valid) app_runos_machine_inherit(gpu, target, job, base, *box);
        else if (!valid) app_runos_machine_seed(gpu, target, job, base, *box);
        else if (!app_runos_machine_extend(gpu, target, job, base, valid, box)) return S_FALSE;
        viewport = (D3D11_VIEWPORT){(float)strip->state.x, (float)strip->state.y,
            (float)strip->state.width, (float)strip->state.height, strip->state.near_z, strip->state.far_z};
        vertex = gpu->strip_vertex;
        pixel = depth ? gpu->depth_pixel : gpu->strip_pixel;
        if (!depth && !strip->state.fog && app_runos_machine_texture(control, 0).xrgb <= APP_RUNOS_BOARD_XRGB) {
            hr = app_runos_machine_native_pixel(gpu, &strip->pixel, &pixel);
            if (FAILED(hr)) return hr;
        }
    } else {
        HRESULT hr = app_runos_machine_stretch_program(gpu, job->linear);
        if (FAILED(hr)) return hr;
        ID3D11DeviceContext_RSSetState(ctx, LIB_NULL);
        ID3D11DeviceContext_OMSetBlendState(ctx, LIB_NULL, LIB_NULL, LIB_UINT32_MAX);
        viewport = job->linear
            ? (D3D11_VIEWPORT){0, (float)box->top, (float)(job->bytes / 4u), (float)job->rows, 0, 1}
            : (D3D11_VIEWPORT){0, 0, (float)gpu->target.width, (float)gpu->target.height, 0, 1};
        vertex = gpu->vertex;
        pixel = job->linear ? gpu->linear_pixel : gpu->pixel;
        count = 3;
        sampled = 1;
    }
    D3D11_BOX area;
    const unsigned taps = pixel == gpu->filter_pixel ? 8 : pixel == gpu->image_pixel ? 1 : 0;
    app_runos_machine_tiles tiles;
    tiles.count = 0;
    const lib_bool bounded = taps && (mesh || !groups) && app_runos_machine_sample_box(control, width, taps, &area, &tiles);
    HRESULT inputs = app_runos_machine_inputs(gpu, control, base, sampled, resident, bounded ? &area : LIB_NULL, &tiles);
    if (FAILED(inputs)) return inputs;
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &viewport);
    ID3D11RenderTargetView *view = strip->count && (strip->state.write_mask & APP_RUNOS_BOARD_SRGB_WRITE)
        ? gpu->target.srgb_view : gpu->target.view;
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &view, depth);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, count == 1 ? D3D11_PRIMITIVE_TOPOLOGY_POINTLIST :
        count == 2 ? D3D11_PRIMITIVE_TOPOLOGY_LINELIST : D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D11DeviceContext_VSSetShader(ctx, vertex, LIB_NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, pixel, LIB_NULL, 0);
    if (groups) ID3D11DeviceContext_DrawInstanced(ctx, count, groups, 0, 0);
    else ID3D11DeviceContext_Draw(ctx, count, 0);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 0, LIB_NULL, LIB_NULL);
    if (gpu->read_depth)
        ID3D11DeviceContext_CopyResource(ctx, (ID3D11Resource *)gpu->depth_staging,
            (ID3D11Resource *)gpu->depth);
    return S_OK;
}

/* Allow one validated input disjoint from the pending target.
 * Multiple samplers and depth keep their own visibility boundaries. */
static lib_bool app_runos_machine_source_clear(const app_runos_board_control *control,
    const app_runos_board_render *first)
{
    const app_runos_board_render *next = &control->render;
    if ((control->strip.count && control->strip.state.depth_func) ||
        control->packets == 1 + sizeof(control->strip) / sizeof(app_runos_board_packet))
        return LIB_FALSE;
    if (!next->source_width) return LIB_TRUE;
    const app_runos_board_texture tex = app_runos_machine_texture(control, 0);
    if (tex.offset >= first->offset + (first->rows - 1u) * first->pitch + first->bytes) return LIB_TRUE;
    if (tex.offset >= first->offset) return LIB_FALSE;
    /* Board ingress validated the full source. Chains are packed, but a
     * single level can have row padding and no padding after its last row. */
    const lib_u32 format = app_runos_board_sample_format(tex.xrgb);
    const lib_u32 levels = app_runos_board_sample_levels(tex.xrgb);
    const lib_u32 cube = app_runos_board_sample_cube(tex.xrgb);
    const lib_u32 depth = app_runos_board_sample_depth(tex.xrgb);
    const lib_u32 bytes = levels > 1 || cube || depth
        ? app_runos_board_texture_bytes(tex.width, tex.height, depth, cube, format, levels)
        : (app_runos_board_level_rows(tex.height, format) - 1u) * tex.pitch +
            app_runos_board_level_rows(tex.width, format) * app_runos_board_sample_bytes(format);
    return bytes <= first->offset - tex.offset;
}

/* Stack independent filters in a private target. A later source that
 * reads an earlier result must wait for its publication to VRAM. */
static void app_runos_machine_filters(app_runos_machine_gpu *gpu, app_runos_board_control *control,
    UINT *width, UINT *height)
{
    gpu->filter_count = 0;
    if (!control->offered || !control->render.linear) return;
    gpu->filters[gpu->filter_count++] = control->render;
    while (app_runos_board_display_follow(control)) {
        const app_runos_board_render *job = &control->render;
        if (*height + job->rows > APP_RUNOS_BOARD_STRETCH_LIMIT) break;
        lib_u32 i = 0;
        while (i < gpu->filter_count && app_runos_machine_source_clear(control, &gpu->filters[i])) ++i;
        if (i != gpu->filter_count) break;
        gpu->filters[gpu->filter_count++] = *job;
        if (*width < job->bytes / 4u) *width = job->bytes / 4u;
        *height += job->rows;
        app_runos_board_display_accept(control);
    }
    control->render = gpu->filters[0];
}

/* A later draw can reuse the forwarded view until another binding
 * replaces it. A different overlap waits for guest publication. */
static lib_bool app_runos_machine_pending_source(const app_runos_board_control *control,
    const app_runos_board_render *pending, const app_runos_machine_binding *resident)
{
    if (!pending || app_runos_machine_source_clear(control, pending)) return LIB_TRUE;
    const app_runos_board_texture tex = app_runos_machine_texture(control, 0);
    return resident->pending && !lib_memory_compare(&resident->texture, &tex, sizeof(tex));
}

static HRESULT app_runos_machine_gpu_submit(app_runos_machine_gpu *gpu, app_runos_board_display *display,
    lib_bool inherit, app_runos_machine_binding resident, const app_runos_board_render *pending)
{
    const app_runos_board_render *job = &display->control.render;
    if (!gpu->device) {
        HRESULT hr = app_runos_machine_gpu_create(gpu);
        if (FAILED(hr)) return hr;
    }
    const app_runos_board_stretch_clip *clip = &job->clip;
    UINT width = job->bytes / 4u, height = job->rows;
    app_runos_machine_filters(gpu, &display->control, &width, &height);
    HRESULT hr = app_runos_machine_gpu_target(gpu, clip->width ? clip->width : width,
        clip->height ? clip->height : height, job->linear);
    if (FAILED(hr)) return hr;
    /* The destination address already includes the visible region's origin. */
    D3D11_BOX box = {clip->x, clip->y, 0, clip->x + width, clip->y + height, 1};
    gpu->read_depth = LIB_FALSE;
    if (job->source_width || display->control.strip.count) {
        app_runos_board_control *control = &display->control;
        const lib_u8 *base = (const lib_u8 *)display->chip.pixels;
        hr = app_runos_machine_stretch(gpu, control, base, &box, &resident, LIB_NULL, inherit);
        if (hr == S_FALSE) return S_OK; /* Empty clip, nothing to collect. */
        if (FAILED(hr)) return hr;
        if (gpu->filter_count > 1) {
            for (UINT i = 1; i < gpu->filter_count; ++i) {
                box.top += job->rows;
                control->render = gpu->filters[i];
                hr = app_runos_machine_stretch(gpu, control, base, &box, &resident, LIB_NULL, LIB_FALSE);
                if (FAILED(hr)) return hr;
            }
            control->render = gpu->filters[0];
            box.top = 0;
        } else if (control->offered && control->strip.count && !control->strip.state.depth_func) {
            const app_runos_board_render first = *job;
            const UINT vertices = control->strip.count;
            while (app_runos_board_display_follow(control) && job->offset == first.offset &&
                job->pitch == first.pitch && job->bytes == first.bytes && job->rows == first.rows &&
                app_runos_machine_source_clear(control, &first) &&
                app_runos_machine_pending_source(control, pending, &resident)) {
                D3D11_BOX next;
                /* No draw issued on rejection. Retry that DMA at the head
                 * after the previous fence so faults keep their owner. */
                hr = app_runos_machine_stretch(gpu, control, base, &next, &resident, &box, inherit);
                if (hr != S_OK) break;
                box = next;
                app_runos_board_display_accept(control);
            }
            control->render = first;
            control->strip.count = vertices;
        }
    } else {
        float rgba[4];
        app_runos_machine_rgba(job->operand, rgba);
        ID3D11DeviceContext_ClearRenderTargetView(gpu->context, gpu->target.view, rgba);
    }
    gpu->front.read_x = box.left;
    gpu->front.read_y = box.top;
    gpu->front.read_width = box.right - box.left;
    gpu->front.read_rows = box.bottom - box.top;
    ID3D11DeviceContext_CopySubresourceRegion(gpu->context, (ID3D11Resource *)gpu->target.staging,
        0, 0, 0, 0, (ID3D11Resource *)gpu->target.surface, 0, &box);
    ID3D11DeviceContext_End(gpu->context, (ID3D11Asynchronous *)gpu->front.event);
    /* S28 traces bound cold stalls to gaps of at least one second. */
    if (app_runos_machine_gpu_cold(gpu))
        gpu->flush = CreateThread(LIB_NULL, 0, app_runos_machine_flush, gpu, 0, LIB_NULL);
    if (!gpu->flush) app_runos_machine_flush(gpu);
    gpu->submitted = LIB_TRUE;
    return S_FALSE;
}

static void app_runos_machine_collect_rows(const app_runos_machine_gpu *gpu,
    app_runos_board_display *display, const D3D11_MAPPED_SUBRESOURCE *map, lib_u32 offset,
    UINT pitch, UINT pixel_bytes, UINT origin)
{
    lib_u8 *dest = (lib_u8 *)display->chip.pixels + offset;
    app_runos_board_written(&display->control.damage, offset, pitch,
        gpu->front.read_width * pixel_bytes, gpu->front.read_rows);
    const lib_u8 *source = (const lib_u8 *)map->pData + origin;
    for (lib_u32 row = 0; row < gpu->front.read_rows; ++row)
        lib_memory_copy(dest + row * pitch, source + row * map->RowPitch, gpu->front.read_width * pixel_bytes);
}

static HRESULT app_runos_machine_gpu_collect(app_runos_machine_gpu *gpu, app_runos_board_display *display)
{
    BOOL ready = FALSE;
    HRESULT hr = ID3D11DeviceContext_GetData(gpu->context, (ID3D11Asynchronous *)gpu->front.event,
        &ready, sizeof(ready), D3D11_ASYNC_GETDATA_DONOTFLUSH);
    if (hr != S_OK) return hr;
    if (!ready) return S_FALSE;
    D3D11_MAPPED_SUBRESOURCE map, depth;
    hr = ID3D11DeviceContext_Map(gpu->context, (ID3D11Resource *)gpu->target.staging, 0,
        D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &map);
    if (hr == DXGI_ERROR_WAS_STILL_DRAWING) return S_FALSE;
    if (FAILED(hr)) return hr;
    const app_runos_board_strip *strip = &display->control.strip;
    const app_runos_board_render *job = &display->control.render;
    /* Map both outputs before publishing either. Only depth staging
     * covers the entire surface. Color staging starts at the clip. */
    if (gpu->read_depth) {
        hr = ID3D11DeviceContext_Map(gpu->context, (ID3D11Resource *)gpu->depth_staging, 0,
            D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &depth);
        if (FAILED(hr)) {
            ID3D11DeviceContext_Unmap(gpu->context, (ID3D11Resource *)gpu->target.staging, 0);
            return hr == DXGI_ERROR_WAS_STILL_DRAWING ? S_FALSE : hr;
        }
        const UINT pitch = strip->state.depth_pitch;
        const UINT left = gpu->front.read_x * gpu->depth_bytes;
        app_runos_machine_collect_rows(gpu, display, &depth,
            strip->state.depth_offset + gpu->front.read_y * pitch + left,
            pitch, gpu->depth_bytes, gpu->front.read_y * depth.RowPitch + left);
        ID3D11DeviceContext_Unmap(gpu->context, (ID3D11Resource *)gpu->depth_staging, 0);
    }
    if (gpu->filter_count) {
        UINT origin = 0;
        for (UINT i = 0; i < gpu->filter_count; ++i) {
            const app_runos_board_render *item = &gpu->filters[i];
            gpu->front.read_width = item->bytes / 4u;
            gpu->front.read_rows = item->rows;
            app_runos_machine_collect_rows(gpu, display, &map, item->offset, item->pitch, 4u, origin);
            origin += item->rows * map.RowPitch;
        }
    } else {
        UINT offset = strip->count ? gpu->front.read_y * job->pitch + gpu->front.read_x * 4u : 0;
        app_runos_machine_collect_rows(gpu, display, &map, job->offset + offset, job->pitch, 4u, 0);
    }
    ID3D11DeviceContext_Unmap(gpu->context, (ID3D11Resource *)gpu->target.staging, 0);
    gpu->submitted = LIB_FALSE;
    return S_OK;
}

static void app_runos_machine_exchange(app_runos_machine_gpu *gpu)
{
    app_runos_machine_target target = gpu->target;
    app_runos_machine_completion result = gpu->front;
    gpu->target = gpu->spare;
    gpu->spare = target;
    gpu->front = gpu->back;
    gpu->back = result;
}

static lib_bool app_runos_machine_forward(app_runos_machine_gpu *gpu,
    const app_runos_board_control *control, const app_runos_board_render *first,
    app_runos_machine_binding *resident)
{
    if (control->strip.state.depth_func || app_runos_machine_extended(control)) return LIB_FALSE;
    const app_runos_board_texture tex = app_runos_machine_texture(control, 0);
    if (tex.xrgb != APP_RUNOS_BOARD_ARGB || (tex.address_v & APP_RUNOS_BOARD_AUTOGEN) ||
        tex.offset != first->offset || tex.pitch != first->pitch ||
        tex.width != gpu->target.width || tex.height != gpu->target.height ||
        tex.width * 4u != first->bytes || tex.height != first->rows)
        return LIB_FALSE;
    resident->texture = tex;
    resident->pending = first;
    return LIB_TRUE;
}

/* Only an already issued, final colour pass can overlap another DMA.
 * Both staging resources and queries remain live through ordered ACK.
 * Pending colour is readable only through a proven GPU dependency. */
static void app_runos_machine_issue_second(app_runos_machine_gpu *gpu, app_runos_board_display *display)
{
    app_runos_board_control *control = &display->control;
    if (gpu->examined || !control->posted || control->accepted != control->offered ||
        !control->strip.count || control->strip.state.depth_func) return;
    gpu->examined = LIB_TRUE;
    const app_runos_board_render first = control->render;
    const UINT vertices = control->strip.count;
    if (app_runos_board_display_second(control)) {
        const app_runos_board_render *next = &control->render;
        const lib_bool same = first.offset == next->offset && first.pitch == next->pitch &&
            first.bytes == next->bytes && first.rows == next->rows;
        app_runos_machine_binding resident = {0};
        if ((same || next->offset >= first.offset + (first.rows - 1u) * first.pitch + first.bytes ||
            first.offset >= next->offset + (next->rows - 1u) * next->pitch + next->bytes) &&
            (app_runos_machine_source_clear(control, &first) ||
                (!same && app_runos_machine_forward(gpu, control, &first, &resident)))) {
            app_runos_machine_exchange(gpu);
            app_runos_board_display_accept(control);
            control->prepared_count = (lib_u16)control->offered;
            HRESULT hr = app_runos_machine_gpu_submit(gpu, display, same, resident, same ? LIB_NULL : &first);
            if (hr == S_FALSE) {
                control->prepared = *next;
                control->prepared_accepted = (lib_u16)control->accepted;
            }
            app_runos_machine_exchange(gpu);
        }
    }
    control->accepted = control->offered = 0;
    control->render = first;
    if (!control->prepared.bytes) control->strip.count = vertices;
}

/* Consume an already signalled wake before arming another VP slice.
 * Only the normal query and readback may publish a completion. */
void app_runos_machine_gpu_resume(app_runos_machine_engine *engine)
{
    app_runos_machine_gpu *gpu = &engine->gpu;
    if (gpu->submitted && gpu->ready &&
        lib_win32_wait_for_single_object(gpu->ready, 0) == LIB_WIN32_WAIT_OBJECT_0) {
        app_runos_machine_gpu_service(engine);
        engine->halted = LIB_FALSE;
    }
}

void app_runos_machine_gpu_service(app_runos_machine_engine *engine)
{
    app_runos_machine_gpu *gpu = &engine->gpu;
    app_runos_board_display *display = &engine->display;
    const app_runos_board_render *job = &display->control.render;
    if (gpu->submitted && !job->bytes && !display->control.prepared.bytes) app_runos_machine_gpu_destroy(gpu);
    if (!display->control.queued || !app_runos_machine_flush_join(gpu, 0)) return;
    if (!job->bytes) app_runos_board_display_service(display);
    if (job->bytes) {
        if (gpu->submitted) app_runos_machine_issue_second(gpu, display);
        HRESULT hr = gpu->submitted ? app_runos_machine_gpu_collect(gpu, display)
                                    : app_runos_machine_gpu_submit(gpu, display, LIB_FALSE, (app_runos_machine_binding){0}, LIB_NULL);
        if (hr == S_FALSE) return;
        if (hr == APP_RUNOS_MACHINE_BAD_DRAW) ID3D11DeviceContext_ClearState(gpu->context);
        else if (FAILED(hr)) app_runos_machine_gpu_destroy(gpu);
        gpu->examined = LIB_FALSE;
        if (hr == S_OK && display->control.prepared.bytes) {
            /* Promoting a cached colour target can change the extent
             * without allocating. Depth belongs to the old extent. */
            if (gpu->target.width != gpu->spare.width || gpu->target.height != gpu->spare.height)
                app_runos_machine_release_depth(gpu);
            app_runos_machine_exchange(gpu);
            gpu->submitted = LIB_TRUE;
        }
        app_runos_board_display_finish(display, hr == S_OK);
    }
    engine->halted = LIB_FALSE;
}
