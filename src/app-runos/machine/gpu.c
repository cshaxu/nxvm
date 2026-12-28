#include "driver_interface.h"
#include "lib/types/memory_interface.h"
#include <d3d11_2.h>
#include <initguid.h>
#include <d3d11_3.h>
#include <d3dcompiler.h>

/* A single outstanding render owns the target and readback surface.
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

static void app_runos_machine_release_target(app_runos_machine_gpu *gpu)
{
    app_runos_machine_release_depth(gpu);
    if (gpu->srgb_view) ID3D11RenderTargetView_Release(gpu->srgb_view);
    if (gpu->view) ID3D11RenderTargetView_Release(gpu->view);
    if (gpu->staging) ID3D11Texture2D_Release(gpu->staging);
    if (gpu->surface) ID3D11Texture2D_Release(gpu->surface);
    gpu->view = gpu->srgb_view = LIB_NULL;
    gpu->staging = gpu->surface = LIB_NULL;
    gpu->width = gpu->height = 0;
}

static void app_runos_machine_release_input(app_runos_machine_gpu *gpu, unsigned unit)
{
    if (!unit) {
        lib_release(gpu->source_pixels);
        gpu->source_pixels = LIB_NULL;
    }
    if (gpu->input[unit]) ID3D11ShaderResourceView_Release(gpu->input[unit]);
    gpu->input[unit] = LIB_NULL;
    gpu->input_width[unit] = gpu->input_height[unit] = 0;
}

void app_runos_machine_gpu_destroy(app_runos_machine_gpu *gpu)
{
    app_runos_machine_release_target(gpu);
    if (gpu->parameters) ID3D11Buffer_Release(gpu->parameters);
    if (gpu->strip_vertex) ID3D11VertexShader_Release(gpu->strip_vertex);
    if (gpu->depth_pixel) ID3D11PixelShader_Release(gpu->depth_pixel);
    if (gpu->strip_pixel) ID3D11PixelShader_Release(gpu->strip_pixel);
    for (unsigned i = 0; i < APP_RUNOS_BOARD_SAMPLERS; ++i)
        app_runos_machine_release_input(gpu, i);
    if (gpu->vertex) ID3D11VertexShader_Release(gpu->vertex);
    if (gpu->pixel) ID3D11PixelShader_Release(gpu->pixel);
    if (gpu->linear_pixel) ID3D11PixelShader_Release(gpu->linear_pixel);
    if (gpu->event) ID3D11Query_Release(gpu->event);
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
    return ID3D11Device_CreateQuery(gpu->device, &desc, &gpu->event);
}

static HRESULT app_runos_machine_gpu_target(app_runos_machine_gpu *gpu, UINT width, UINT height)
{
    if (gpu->width == width && gpu->height == height) return S_OK;
    app_runos_machine_release_target(gpu);
    D3D11_TEXTURE2D_DESC desc = {width, height, 1, 1, DXGI_FORMAT_B8G8R8A8_TYPELESS,
        {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
    HRESULT hr = ID3D11Device_CreateTexture2D(gpu->device, &desc, LIB_NULL, &gpu->surface);
    if (FAILED(hr)) return hr;
    D3D11_RENDER_TARGET_VIEW_DESC view = {0};
    view.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
    view.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    hr = ID3D11Device_CreateRenderTargetView(gpu->device, (ID3D11Resource *)gpu->surface,
        &view, &gpu->view);
    if (FAILED(hr)) return hr;
    view.Format = DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    hr = ID3D11Device_CreateRenderTargetView(gpu->device, (ID3D11Resource *)gpu->surface,
        &view, &gpu->srgb_view);
    if (FAILED(hr)) return hr;
    desc.BindFlags = 0;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    hr = ID3D11Device_CreateTexture2D(gpu->device, &desc, LIB_NULL, &gpu->staging);
    if (FAILED(hr)) return hr;
    gpu->width = width;
    gpu->height = height;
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
    D3D11_TEXTURE2D_DESC desc = {gpu->width, gpu->height, 1, 1,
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

static HRESULT app_runos_machine_compile_pixel(ID3D11Device *device, const char *program, SIZE_T bytes,
    const char *entry, ID3D11PixelShader **pixel)
{
    ID3DBlob *code;
    HRESULT hr = D3DCompile(program, bytes, LIB_NULL, LIB_NULL, LIB_NULL,
        entry, "ps_4_0", 0, 0, &code, LIB_NULL);
    if (FAILED(hr)) return hr;
    hr = ID3D11Device_CreatePixelShader(device, code->lpVtbl->GetBufferPointer(code),
        code->lpVtbl->GetBufferSize(code), LIB_NULL, pixel);
    code->lpVtbl->Release(code);
    return hr;
}

static HRESULT app_runos_machine_compile(ID3D11Device *device, const char *program, SIZE_T bytes,
    ID3D11VertexShader **vertex, ID3D11PixelShader **pixel)
{
    ID3DBlob *code;
    HRESULT hr = D3DCompile(program, bytes, LIB_NULL, LIB_NULL, LIB_NULL,
        "vs", "vs_4_0", 0, 0, &code, LIB_NULL);
    if (FAILED(hr)) return hr;
    hr = ID3D11Device_CreateVertexShader(device, code->lpVtbl->GetBufferPointer(code),
        code->lpVtbl->GetBufferSize(code), LIB_NULL, vertex);
    code->lpVtbl->Release(code);
    if (FAILED(hr)) return hr;
    return app_runos_machine_compile_pixel(device, program, bytes, "ps", pixel);
}

/* Shader model 4 requires literal sampler and resource indices. */
/* The GPU interprets a bounded vector program. Source selection and
 * opcodes use integer fields only. No guest bytes enter D3DCompile. */
static const char app_runos_machine_fetch_source[] =
    "cbuffer Params { uint4 vsCode[256];uint4 psCode[96];"
    "float4 vc[256];float4 pc[32];float4 inputs[8];float4 extra[56];"
    "uint2 len2;float2 adjust;uint flags,fog;float2 zBias;uint volumes;};"
    "Texture2D image[16]:register(t0);TextureCube cubeTex[16]:register(t16);"
    "Texture3D volumeTex[16]:register(t32);SamplerState smp[16]:register(s0);"
    "\n#define T(n) case n:if(volumes&(1u<<n))return volumeTex[n].SampleBias(smp[n],uv,bias);"
    "if(flags&(65536u<<n))return cubeTex[n].SampleBias(smp[n],uv,bias);"
    "return image[n].SampleBias(smp[n],uv.xy,bias);\n"
    "float4 fetch(uint unit,float3 uv,float bias){switch(unit){"
    "T(0) T(1) T(2) T(3) T(4) T(5) T(6) T(7)"
    "T(8) T(9) T(10) T(11) T(12) T(13) T(14) T(15)"
    "}return 0;}";

static const char app_runos_machine_strip_source[] =
    /* TEXCOORD0..7 carry oT0..7. The last two carry saturated oD0..1. */
    "struct V {float4 pos:SV_Position;float4 link[10]:TEXCOORD0;float f:TEXCOORD10;};"
    "float4 readArg(uint s,float4 value){"
    "uint4 q=(s>>uint4(8,10,12,14))&3;"
    "float4 v=float4(value[q.x],value[q.y],value[q.z],value[q.w]);"
    "return (s&65536)?-v:v;}"
    "V run(bool px,uint id,V input,out float dz){dz=input.pos.z;"
    "float4 r[12]=(float4[12])0;int4 a0=0;V result=(V)0;result.f=1;"
    "int4 frames[4]=(int4[4])0;uint depth=0,back=0;int aL=0;"
    "float4 ch[10];"
    "[unroll] for(uint n=0;n<10;n++)ch[n]=input.link[n];"
    "[loop] for(uint i=0;i<(px?len2.y:len2.x);i++){"
    "uint4 t=px?psCode[i]:vsCode[i];uint op=t.x&255;"
    "uint dest=(t.x>>8)&255;uint mask=t.x>>16;"
    "if(!px && op==25){back=i+1;i=dest-1;continue;}"
    "if(!px && op==28){if(!back)break;i=back-1;back=0;continue;}"
    /* The for increment advances past the header on a back edge. REP
     * preserves the enclosing aL and LOOP restores it on the way out. */
    "if(!px && op==27){uint count=mask&255;"
    "if(!count){i+=dest+1;continue;}"
    "bool indexed=(t.y&256)!=0;"
    "frames[depth]=int4(i,count,indexed?((int)(t.y<<24)>>24):0,aL);"
    "depth++;if(indexed)aL=int(mask>>8);continue;}"
    "if(!px && op==29){int4 f=frames[depth-1];f.y--;"
    "if(f.y){frames[depth-1]=f;aL+=f.z;i=uint(f.x);}"
    "else{depth--;aL=f.w;}continue;}"
    "if(px && op==65){"
    "if(dest<12)clip(r[dest].xyz);else clip(ch[dest-12].xyz);continue;}"
    "float4 arg[3];"
    "[unroll] for(uint j=0;j<3;j++){uint s=t[j+1];uint k=(s&255)|((s>>16)&256);"
    "float4 v;"
    "if(k<12)v=r[k];"
    "else if(k>=272)v=px?ch[k-271]:extra[id*14+k-272];"
    "else if(k<16)v=px?ch[0]:inputs[id*2+k-12];"
    "else {uint n=k-16,rel=s>>25;"
    "if(!px && rel)n+=rel==5?aL:a0[(rel-1)&3];"
    "v=px?pc[k-16]:(n<256?vc[n&255]:0);}"
    "arg[j]=readArg(s,v);}"
    "float4 x=arg[0],y=arg[1],z=arg[2],v=x;"
    /* Larger offsets cannot address any constant. Keep them out of range. */
    "if(!px && op==46){int4 index=(int4)clamp(round(x),-256,256);"
    "a0=(mask&uint4(1,2,4,8))?index:a0;continue;}"
    "const float largest=asfloat(0x7f7fffff);"
    "if(op==2)v=x+y;else if(op==3)v=x-y;else if(op==4)v=x*y+z;"
    "else if(op==5)v=x*y;"
    "else if(op==6)v=x.x==0?largest:1.0/x.x;"
    "else if(op==7)v=x.x==0?largest:rsqrt(abs(x.x));"
    "else if(op==8)v=dot(x.xyz,y.xyz);else if(op==9)v=dot(x,y);"
    "else if(op==10)v=min(x,y);else if(op==11)v=max(x,y);"
    "else if(op==12)v=(x<y)?1.0:0.0;else if(op==13)v=(x>=y)?1.0:0.0;"
    "else if(op==14)v=exp2(x.x);else if(op==15)v=x.x==0?-largest:log2(abs(x.x));"
    /* VS LIT clamps the exponent to the signed 8.8 range. */
    "else if(!px && op==16){"
    "float power=clamp(x.w,-127.99609375,127.99609375);"
    "float spec=x.x>0 && x.y>0?pow(abs(x.y),power):0;"
    "v=float4(1,max(x.x,0),spec,1);}"
    "else if(!px && op==17)v=float4(1,x.y*y.y,x.z,y.w);"
    "else if(op==18)v=lerp(z,y,x);else if(op==19)v=frac(x);"
    "else if(op==32)v=y.x==0?1:pow(abs(x.x),y.x);"
    "else if(op==33)v=float4(cross(x.xyz,y.xyz),0);"
    "else if(!px && op==34)v=sign(x);"
    "else if(op==35)v=abs(x);"
    "else if(op==36){float len=dot(x.xyz,x.xyz);v=x*(len==0?largest:rsqrt(len));}"
    "else if(op==37)v=float4(cos(x.x),sin(x.x),0,0);"
    "else if(px && op==66){uint mode=t.z&255,unit=(t.z>>8)&255;"
    "float3 uv=mode==1?x.xyz/x.w:x.xyz;"
    "v=fetch(unit,uv,mode==2?x.w:0);if(flags&(1u<<unit))v=float4(v.rrr,1);}"
    "else if(px && op==88)v=(x>=0)?y:z;"
    "else if(px && op==90)v=dot(x.xy,y.xy)+z.x;"
    "if(t.x>>24)v=saturate(v);"
    "bool4 write=(mask&uint4(1,2,4,8))!=0;"
    "if(dest<12)r[dest]=write?v:r[dest];"
    "else if(dest==48)result.pos=write?v:result.pos;"
    /* oFog is separate from oD1.a. Point size remains fixed at one pixel. */
    "else if(dest==60)result.f=saturate(v.x);"
    "else if(dest==62)dz=saturate(v.x);"
    "else if(dest<60){uint n=dest==49?0:dest-50;ch[n]=write?v:ch[n];}"
    "}[unroll] for(uint m=0;m<10;m++)result.link[m]=ch[m];return result;}"
    "V vs(uint id:SV_VertexID){float d;V v=run(false,id,(V)0,d);"
    /* FOGANDSPECULARALPHA with programmable vertices exposes zero in
     * PS v1.w even when the vertex shader writes oD1.w. */
    "v.link[8]=saturate(v.link[8]);v.link[9]=float4(saturate(v.link[9].rgb),0);"
    "v.pos.xy+=adjust*v.pos.w;return v;}"
    "float4 shade(V v,out float d){float4 c=run(true,0,v,d).pos;"
    "if(fog)c.rgb=lerp(((fog>>uint3(16,8,0))&255)/255.,c.rgb,v.f);return c;}"
    "float4 ps(V v):SV_Target{float d;return shade(v,d);}"
    "float4 psDepth(V v,out float d:SV_Depth):SV_Target{"
    "float z=v.pos.z; float slope=max(abs(ddx(z)),abs(ddy(z)));"
    "v.pos.z=saturate(z+zBias.x+zBias.y*slope);return shade(v,d);}";

static HRESULT app_runos_machine_compile_strip(app_runos_machine_gpu *gpu, lib_bool depth)
{
    const size_t prefix = sizeof(app_runos_machine_fetch_source) - 1;
    char program[sizeof(app_runos_machine_fetch_source) - 1 + sizeof(app_runos_machine_strip_source)];
    lib_memory_copy(program, app_runos_machine_fetch_source, prefix);
    lib_memory_copy(program + prefix, app_runos_machine_strip_source, sizeof(app_runos_machine_strip_source));
    if (depth)
        return app_runos_machine_compile_pixel(gpu->device, program, sizeof(program) - 1,
            "psDepth", &gpu->depth_pixel);
    return app_runos_machine_compile(gpu->device, program, sizeof(program) - 1,
        &gpu->strip_vertex, &gpu->strip_pixel);
}

typedef struct app_runos_machine_parameters {
    app_runos_board_instruction vs[APP_RUNOS_BOARD_VERTEX_OPS], ps[APP_RUNOS_BOARD_PIXEL_OPS];
    lib_u32 vc[256][4], pc[32][4], inputs[4][2][4], extra[4][14][4];
    lib_u32 lengths[2];
    float adjust[2];
    lib_u32 sample_flags, fog;
    float depth_bias, slope_bias;
    lib_u32 volumes, padding[3];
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
        if ((slot > (pixel ? 12u : 13u) && slot < 16) || slot >= 16u + constants) return LIB_FALSE;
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
    lib_bool extended)
{
    D3D11_BLEND_DESC desc = {0};
    D3D11_RENDER_TARGET_BLEND_DESC *target = desc.RenderTarget;
    const app_runos_board_draw_state *s = &strip->state;
    const lib_bool separate = (s->blend & APP_RUNOS_BOARD_SEPARATE_ALPHA) != 0;
    if ((s->blend & ~(APP_RUNOS_BOARD_BLEND | APP_RUNOS_BOARD_SEPARATE_ALPHA | APP_RUNOS_BOARD_MASK_SAMPLE)) ||
        !app_runos_machine_factors(s->source, separate, extended) ||
        !app_runos_machine_factors(s->destination, separate, extended) ||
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
    ID3D11BlendState *state;
    HRESULT hr = ID3D11Device_CreateBlendState(gpu->device, &desc, &state);
    if (FAILED(hr)) return hr;
    const UINT mask = s->blend & APP_RUNOS_BOARD_MASK_SAMPLE ? 0 : LIB_UINT32_MAX;
    float factor[4];
    app_runos_machine_rgba(extended ? strip->blend_factor : LIB_UINT32_MAX, factor);
    ID3D11DeviceContext_OMSetBlendState(gpu->context, state, factor, mask);
    ID3D11BlendState_Release(state);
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
    ID3D11RasterizerState *state;
    HRESULT hr = ID3D11Device_CreateRasterizerState(gpu->device, &desc, &state);
    if (FAILED(hr)) return hr;
    ID3D11DeviceContext_RSSetState(gpu->context, state);
    ID3D11RasterizerState_Release(state);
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
    return control->packets >= 1 + APP_RUNOS_BOARD_EXTENDED_BYTES / sizeof(app_runos_board_packet);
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
    ID3D11SamplerState *state;
    HRESULT hr = ID3D11Device_CreateSamplerState(gpu->device, &desc, &state);
    if (FAILED(hr)) return hr;
    ID3D11DeviceContext_PSSetSamplers(gpu->context, unit, 1, &state);
    ID3D11SamplerState_Release(state);
    return S_OK;
}

static HRESULT app_runos_machine_strip_bind(app_runos_machine_gpu *gpu,
    const app_runos_board_control *control, lib_bool extended, lib_u32 *sampled)
{
    const app_runos_board_strip *strip = &control->strip;
    const lib_u32 packets = control->packets;
    const lib_bool full = packets == 1 + sizeof(*strip) / sizeof(app_runos_board_packet);
    const lib_bool wide = full || packets == 1 + APP_RUNOS_BOARD_WIDE_BYTES / sizeof(app_runos_board_packet);
    if (!strip->state.width || strip->state.width > gpu->width || strip->state.x > gpu->width - strip->state.width ||
        !strip->state.height || strip->state.height > gpu->height || strip->state.y > gpu->height - strip->state.height ||
        !(strip->state.near_z >= 0 && strip->state.near_z <= strip->state.far_z && strip->state.far_z <= 1)) return APP_RUNOS_MACHINE_BAD_DRAW;
    if (!app_runos_machine_program_valid(strip, LIB_FALSE, sampled, extended, wide ? 285u : 0u) ||
        !app_runos_machine_program_valid(strip, LIB_TRUE, sampled, extended, 280u) ||
        (!full && *sampled > 1)) return APP_RUNOS_MACHINE_BAD_DRAW;
    HRESULT state = app_runos_machine_blend(gpu, strip, extended);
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
        HRESULT hr = app_runos_machine_compile_strip(gpu, LIB_FALSE);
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
    static const char program[] =
        "Texture2D image : register(t0);"
        "SamplerState scaling : register(s0);"
        "struct V { float4 pos:SV_Position; float2 uv:TEXCOORD0; };"
        "V vs(uint id:SV_VertexID) { V v;"
        "v.uv=float2((id<<1)&2,id&2);"
        "v.pos=float4(v.uv*float2(2,-2)+float2(-1,1),0,1); return v; }"
        "float4 ps(V v):SV_Target { uint w,h; image.GetDimensions(w,h);"
        "return image.Load(int3(v.uv*float2(w,h),0)); }"
        "float4 psLinear(V v):SV_Target { return image.SampleLevel(scaling,v.uv,0); }";
    if (!gpu->pixel) {
        HRESULT hr = app_runos_machine_compile(gpu->device, program, sizeof(program) - 1, &gpu->vertex, &gpu->pixel);
        if (FAILED(hr)) return hr;
    }
    if (linear) {
        /* D3D11's null sampler is linear clamp. Discard any earlier draw sampler. */
        ID3D11SamplerState *sampler = LIB_NULL;
        ID3D11DeviceContext_PSSetSamplers(gpu->context, 0, 1, &sampler);
        if (!gpu->linear_pixel)
            return app_runos_machine_compile_pixel(gpu->device, program, sizeof(program) - 1,
                "psLinear", &gpu->linear_pixel);
    }
    return S_OK;
}

static HRESULT app_runos_machine_texture_view(app_runos_machine_gpu *gpu, unsigned unit,
    const app_runos_board_texture *tex)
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
    if (gpu->input_width[unit] == tex->width && gpu->input_height[unit] == tex->height &&
        gpu->input_format[unit] == key) return S_FALSE; /* Existing view and contents. */
    const UINT levels = app_runos_machine_texture_levels(tex);
    const UINT depth = app_runos_board_sample_depth(tex->xrgb);
    const UINT code = app_runos_board_sample_format(tex->xrgb);
    const DXGI_FORMAT format = formats[code][srgb];
    if (format == DXGI_FORMAT_UNKNOWN) return APP_RUNOS_MACHINE_BAD_DRAW;
    app_runos_machine_release_input(gpu, unit);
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
        cube.ViewDimension ? &cube : LIB_NULL, &gpu->input[unit]);
    ID3D11Resource_Release(resource);
    if (FAILED(hr)) return hr;
    gpu->input_width[unit] = tex->width;
    gpu->input_height[unit] = tex->height;
    gpu->input_format[unit] = key;
    return S_OK;
}

/* The first view often supplies the same desktop image to many draws.
 * Its lifetime fixes size and format. Compare the pixels themselves:
 * guest stores and DMA do not have to pass through this renderer. */
static lib_bool app_runos_machine_same_source(app_runos_machine_gpu *gpu,
    const app_runos_board_texture *tex, const lib_u8 *base)
{
    const UINT pitch = tex->width * 4u;
    const UINT bytes = pitch * tex->height;
    const lib_u8 *pixels = base + tex->offset;
    if (tex->xrgb > APP_RUNOS_BOARD_XRGB) return LIB_FALSE;
    if (tex->pitch != pitch) {
        lib_release(gpu->source_pixels);
        gpu->source_pixels = LIB_NULL;
        return LIB_FALSE;
    }
    if (!gpu->source_pixels) {
        gpu->source_pixels = lib_allocate(bytes);
        if (!gpu->source_pixels) return LIB_FALSE;
    } else if (!lib_memory_compare(gpu->source_pixels, pixels, bytes)) return LIB_TRUE;
    lib_memory_copy(gpu->source_pixels, pixels, bytes);
    return LIB_FALSE;
}

/* Upload every guest level on each use. Only the top level has a guest-selected pitch. */
static void app_runos_machine_upload(ID3D11DeviceContext *ctx, ID3D11Resource *source,
    ID3D11ShaderResourceView *view, const app_runos_board_texture *tex, const lib_u8 *base)
{
    const UINT format = app_runos_board_sample_format(tex->xrgb);
    const UINT levels = app_runos_board_sample_levels(tex->xrgb);
    const UINT host_levels = app_runos_machine_texture_levels(tex);
    const UINT faces = app_runos_board_sample_cube(tex->xrgb) ? APP_RUNOS_BOARD_CUBE_FACES : 1;
    UINT width = tex->width, height = tex->height, pitch = tex->pitch;
    UINT depth = app_runos_board_sample_depth(tex->xrgb);
    const UINT stride = faces > 1 ? app_runos_board_chain_bytes(width, height, format, levels) : 0;
    const lib_u8 *data = base + tex->offset;
    for (UINT level = 0; ; ++level) {
        const UINT slice = pitch * app_runos_board_level_rows(height, format);
        for (UINT face = 0; face < faces; ++face)
            ID3D11DeviceContext_UpdateSubresource(ctx, source, face * host_levels + level,
                LIB_NULL, data + face * stride, pitch, slice);
        if (level + 1 == levels) break;
        data += slice * (depth ? depth : 1);
        if (depth > 1) depth >>= 1;
        if (width > 1) width >>= 1;
        if (height > 1) height >>= 1;
        pitch = app_runos_board_level_pitch(width, format);
    }
    if (host_levels > levels) ID3D11DeviceContext_GenerateMips(ctx, view);
}

static HRESULT app_runos_machine_inputs(app_runos_machine_gpu *gpu, const app_runos_board_control *control,
    const lib_u8 *base, lib_u32 sampled)
{
    /* A sampler can change dimension across draws. Clear unused banks too. */
    ID3D11ShaderResourceView *views[3 * APP_RUNOS_BOARD_SAMPLERS] = {0};
    for (unsigned i = 0; i < APP_RUNOS_BOARD_SAMPLERS; ++i) {
        if (!(sampled & (1u << i))) {
            if (i && gpu->input[i]) app_runos_machine_release_input(gpu, i);
            continue;
        }
        const app_runos_board_texture tex = app_runos_machine_texture(control, i);
        HRESULT hr = app_runos_machine_texture_view(gpu, i, &tex);
        if (FAILED(hr)) return hr;
        ID3D11Resource *source;
        const unsigned bank = app_runos_board_sample_depth(tex.xrgb) ? 2 : (app_runos_board_sample_cube(tex.xrgb) ? 1 : 0);
        views[i + bank * APP_RUNOS_BOARD_SAMPLERS] = gpu->input[i];
        /* Do not allocate a snapshot for a one-shot view. */
        if (!i && hr == S_FALSE && app_runos_machine_same_source(gpu, &tex, base)) continue;
        ID3D11ShaderResourceView_GetResource(gpu->input[i], &source);
        app_runos_machine_upload(gpu->context, source, gpu->input[i], &tex, base);
        ID3D11Resource_Release(source);
    }
    ID3D11DeviceContext_PSSetShaderResources(gpu->context, 0, 3 * APP_RUNOS_BOARD_SAMPLERS, views);
    return S_OK;
}

/* Only the clipped viewport can change. Keep guest writes elsewhere intact
 * while the command is running, including other pixels on the same row. */
static lib_bool app_runos_machine_draw_box(const app_runos_board_strip *strip, D3D11_BOX *box)
{
    lib_i32 left = (lib_i32)strip->state.x, top = (lib_i32)strip->state.y;
    lib_i32 right = left + (lib_i32)strip->state.width, bottom = top + (lib_i32)strip->state.height;
    if (strip->state.clip) {
        if (strip->state.scissor[0] > left) left = strip->state.scissor[0];
        if (strip->state.scissor[1] > top) top = strip->state.scissor[1];
        if (strip->state.scissor[2] < right) right = strip->state.scissor[2];
        if (strip->state.scissor[3] < bottom) bottom = strip->state.scissor[3];
    }
    if (left >= right || top >= bottom) return LIB_FALSE;
    *box = (D3D11_BOX){(UINT)left, (UINT)top, 0, (UINT)right, (UINT)bottom, 1};
    return LIB_TRUE;
}

static HRESULT app_runos_machine_stretch(app_runos_machine_gpu *gpu,
    const app_runos_board_control *control, const lib_u8 *base, D3D11_BOX *box)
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
    if (count) {
        const lib_bool extended = app_runos_machine_extended(control);
        HRESULT hr = app_runos_machine_strip_bind(gpu, control, extended, &sampled);
        if (FAILED(hr)) return hr;
        if (!app_runos_machine_draw_box(strip, box)) return S_FALSE;
        if (strip->state.depth_func) {
            static const app_runos_board_stencil plain = {0};
            hr = app_runos_machine_depth_bind(gpu, &strip->state, extended ? &strip->stencil : &plain, base);
            if (FAILED(hr)) return hr;
            if (!gpu->depth_pixel) {
                hr = app_runos_machine_compile_strip(gpu, LIB_TRUE);
                if (FAILED(hr)) return hr;
            }
            depth = gpu->depth_view;
        }
        ID3D11DeviceContext_UpdateSubresource(ctx, (ID3D11Resource *)gpu->surface, 0,
            box, base + job->offset + box->top * job->pitch + box->left * 4u, job->pitch, 0);
        viewport = (D3D11_VIEWPORT){(float)strip->state.x, (float)strip->state.y,
            (float)strip->state.width, (float)strip->state.height, strip->state.near_z, strip->state.far_z};
        vertex = gpu->strip_vertex;
        pixel = depth ? gpu->depth_pixel : gpu->strip_pixel;
    } else {
        HRESULT hr = app_runos_machine_stretch_program(gpu, job->linear);
        if (FAILED(hr)) return hr;
        ID3D11DeviceContext_RSSetState(ctx, LIB_NULL);
        ID3D11DeviceContext_OMSetBlendState(ctx, LIB_NULL, LIB_NULL, LIB_UINT32_MAX);
        viewport = (D3D11_VIEWPORT){0, 0, (float)gpu->width, (float)gpu->height, 0, 1};
        vertex = gpu->vertex;
        pixel = job->linear ? gpu->linear_pixel : gpu->pixel;
        count = 3;
        sampled = 1;
    }
    HRESULT inputs = app_runos_machine_inputs(gpu, control, base, sampled);
    if (FAILED(inputs)) return inputs;
    ID3D11DeviceContext_RSSetViewports(ctx, 1, &viewport);
    ID3D11RenderTargetView *view = strip->count && (strip->state.write_mask & APP_RUNOS_BOARD_SRGB_WRITE)
        ? gpu->srgb_view : gpu->view;
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 1, &view, depth);
    ID3D11DeviceContext_IASetPrimitiveTopology(ctx, count == 1 ? D3D11_PRIMITIVE_TOPOLOGY_POINTLIST :
        count == 2 ? D3D11_PRIMITIVE_TOPOLOGY_LINELIST : D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D11DeviceContext_VSSetShader(ctx, vertex, LIB_NULL, 0);
    ID3D11DeviceContext_PSSetShader(ctx, pixel, LIB_NULL, 0);
    ID3D11DeviceContext_Draw(ctx, count, 0);
    ID3D11DeviceContext_OMSetRenderTargets(ctx, 0, LIB_NULL, LIB_NULL);
    if (gpu->read_depth)
        ID3D11DeviceContext_CopyResource(ctx, (ID3D11Resource *)gpu->depth_staging,
            (ID3D11Resource *)gpu->depth);
    return S_OK;
}

static HRESULT app_runos_machine_gpu_submit(app_runos_machine_gpu *gpu, const app_runos_board_display *display)
{
    const app_runos_board_render *job = &display->control.render;
    if (!gpu->device) {
        HRESULT hr = app_runos_machine_gpu_create(gpu);
        if (FAILED(hr)) return hr;
    }
    const app_runos_board_stretch_clip *clip = &job->clip;
    const UINT width = job->bytes / 4u;
    HRESULT hr = app_runos_machine_gpu_target(gpu, clip->width ? clip->width : width,
        clip->height ? clip->height : job->rows);
    if (FAILED(hr)) return hr;
    /* The destination address already includes the visible region's origin. */
    D3D11_BOX box = {clip->x, clip->y, 0, clip->x + width, clip->y + job->rows, 1};
    gpu->read_depth = LIB_FALSE;
    if (job->source_width || display->control.strip.count) {
        hr = app_runos_machine_stretch(gpu, &display->control, (const lib_u8 *)display->chip.pixels, &box);
        if (hr == S_FALSE) return S_OK; /* Empty clip, nothing to collect. */
        if (FAILED(hr)) return hr;
    } else {
        float rgba[4];
        app_runos_machine_rgba(job->operand, rgba);
        ID3D11DeviceContext_ClearRenderTargetView(gpu->context, gpu->view, rgba);
    }
    gpu->read_x = box.left;
    gpu->read_y = box.top;
    gpu->read_width = box.right - box.left;
    gpu->read_rows = box.bottom - box.top;
    ID3D11DeviceContext_CopySubresourceRegion(gpu->context, (ID3D11Resource *)gpu->staging,
        0, 0, 0, 0, (ID3D11Resource *)gpu->surface, 0, &box);
    ID3D11DeviceContext_End(gpu->context, (ID3D11Asynchronous *)gpu->event);
    if (gpu->notifier)
        ID3D11DeviceContext3_Flush1(gpu->notifier, D3D11_CONTEXT_TYPE_ALL, gpu->ready);
    else ID3D11DeviceContext_Flush(gpu->context);
    gpu->submitted = LIB_TRUE;
    return S_FALSE;
}

static void app_runos_machine_collect_rows(const app_runos_machine_gpu *gpu,
    const D3D11_MAPPED_SUBRESOURCE *map, lib_u8 *dest, UINT pitch, UINT pixel_bytes, UINT origin)
{
    const lib_u8 *source = (const lib_u8 *)map->pData + origin;
    for (lib_u32 row = 0; row < gpu->read_rows; ++row)
        lib_memory_copy(dest + row * pitch, source + row * map->RowPitch, gpu->read_width * pixel_bytes);
}

static HRESULT app_runos_machine_gpu_collect(app_runos_machine_gpu *gpu, app_runos_board_display *display)
{
    BOOL ready = FALSE;
    HRESULT hr = ID3D11DeviceContext_GetData(gpu->context, (ID3D11Asynchronous *)gpu->event,
        &ready, sizeof(ready), D3D11_ASYNC_GETDATA_DONOTFLUSH);
    if (hr != S_OK) return hr;
    if (!ready) return S_FALSE;
    D3D11_MAPPED_SUBRESOURCE map, depth;
    hr = ID3D11DeviceContext_Map(gpu->context, (ID3D11Resource *)gpu->staging, 0,
        D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &map);
    if (hr == DXGI_ERROR_WAS_STILL_DRAWING) return S_FALSE;
    if (FAILED(hr)) return hr;
    const app_runos_board_strip *strip = &display->control.strip;
    const app_runos_board_render *job = &display->control.render;
    lib_u8 *base = (lib_u8 *)display->chip.pixels;
    /* Map both outputs before publishing either. Only depth staging
     * covers the entire surface. Color staging starts at the clip. */
    if (gpu->read_depth) {
        hr = ID3D11DeviceContext_Map(gpu->context, (ID3D11Resource *)gpu->depth_staging, 0,
            D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &depth);
        if (FAILED(hr)) {
            ID3D11DeviceContext_Unmap(gpu->context, (ID3D11Resource *)gpu->staging, 0);
            return hr == DXGI_ERROR_WAS_STILL_DRAWING ? S_FALSE : hr;
        }
        const UINT pitch = strip->state.depth_pitch;
        const UINT left = gpu->read_x * gpu->depth_bytes;
        app_runos_machine_collect_rows(gpu, &depth,
            base + strip->state.depth_offset + gpu->read_y * pitch + left,
            pitch, gpu->depth_bytes, gpu->read_y * depth.RowPitch + left);
        ID3D11DeviceContext_Unmap(gpu->context, (ID3D11Resource *)gpu->depth_staging, 0);
    }
    UINT offset = strip->count ? gpu->read_y * job->pitch + gpu->read_x * 4u : 0;
    app_runos_machine_collect_rows(gpu, &map, base + job->offset + offset, job->pitch, 4u, 0);
    ID3D11DeviceContext_Unmap(gpu->context, (ID3D11Resource *)gpu->staging, 0);
    gpu->submitted = LIB_FALSE;
    return S_OK;
}

void app_runos_machine_gpu_service(app_runos_machine_engine *engine)
{
    app_runos_machine_gpu *gpu = &engine->gpu;
    app_runos_board_display *display = &engine->display;
    const app_runos_board_render *job = &display->control.render;
    if (gpu->submitted && !job->bytes) app_runos_machine_gpu_destroy(gpu);
    if (!display->control.queued) return;
    if (!job->bytes) app_runos_board_display_service(display);
    if (job->bytes) {
        HRESULT hr = gpu->submitted ? app_runos_machine_gpu_collect(gpu, display)
                                    : app_runos_machine_gpu_submit(gpu, display);
        if (hr == S_FALSE) return;
        if (hr == APP_RUNOS_MACHINE_BAD_DRAW) ID3D11DeviceContext_ClearState(gpu->context);
        else if (FAILED(hr)) app_runos_machine_gpu_destroy(gpu);
        app_runos_board_display_finish(display, hr == S_OK);
    }
    engine->halted = LIB_FALSE;
}
