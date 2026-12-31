/* The GPU interprets a bounded vector program. Source selection and
 * opcodes use integer fields only. All entry points are compiled offline. */
cbuffer Params {
    uint4 vsCode[256];
    uint4 psCode[96];
    float4 vc[256];
    float4 pc[32];
    float4 inputs[8];
    float4 extra[56];
    uint2 len2;
    float2 adjust;
    uint flags, fog;
    float2 zBias;
    uint volumes, vectorWidth, points;
    float4 batch[1728];
};
Texture2D image[16] : register(t0);
TextureCube cubeTex[16] : register(t16);
Texture3D volumeTex[16] : register(t32);
SamplerState smp[16] : register(s0);

#define T(n) \
    case n: \
        if (volumes & (1u << n)) return volumeTex[n].SampleBias(smp[n], uv, bias); \
        if (flags & (65536u << n)) return cubeTex[n].SampleBias(smp[n], uv, bias); \
        return image[n].SampleBias(smp[n], uv.xy, bias);

float4 fetch(uint unit, float3 uv, float bias) {
    switch (unit) {
        T(0) T(1) T(2) T(3) T(4) T(5) T(6) T(7) T(8) T(9) T(10) T(11) T(12) T(13) T(14) T(15)
        default: return 0;
    }
}

/* TEXCOORD0..7 carry oT0..7. The last two carry saturated oD0..1. */
struct V {
    float4 pos : SV_Position;
    float4 link[10] : TEXCOORD0;
    float f : TEXCOORD10;
};
float4 readArg(uint s, float4 value) {
    uint4 q = (s >> uint4(8, 10, 12, 14)) & 3;
    float4 v = float4(value[q.x], value[q.y], value[q.z], value[q.w]);
    return (s & 65536) ? -v : v;
}
V run(bool px, uint id, V input, out float dz) {
    dz = input.pos.z;
    float4 r[12] = (float4[12])0;
    int4 a0 = 0;
    V result = (V)0;
    result.f = 1;
    int4 frames[4] = (int4[4])0;
    uint depth = 0, back = 0;
    int aL = 0;
    float4 ch[10];
    [unroll] for (uint n = 0; n < 10; n++) ch[n] = input.link[n];
    [loop] for (uint i = 0; i < (px ? len2.y : len2.x); i++) {
        uint4 t = px ? psCode[i] : vsCode[i];
        uint op = t.x & 255;
        uint dest = (t.x >> 8) & 255;
        uint mask = t.x >> 16;
        if (!px && op == 25) {
            back = i + 1;
            i = dest - 1;
            continue;
        }
        if (!px && op == 28) {
            if (!back) break;
            i = back - 1;
            back = 0;
            continue;
        }
        /* The for increment advances past the header on a back edge. REP
         * preserves the enclosing aL and LOOP restores it on the way out. */
        if (!px && op == 27) {
            uint count = mask & 255;
            if (!count) {
                i += dest + 1;
                continue;
            }
            bool indexed = (t.y & 256) != 0;
            frames[depth] = int4(i, count, indexed ? ((int)(t.y << 24) >> 24) : 0, aL);
            depth++;
            if (indexed) aL = int(mask >> 8);
            continue;
        }
        if (!px && op == 29) {
            int4 f = frames[depth - 1];
            f.y--;
            if (f.y) {
                frames[depth - 1] = f;
                aL += f.z;
                i = uint(f.x);
            } else {
                depth--;
                aL = f.w;
            }
            continue;
        }
        if (px && op == 65) {
            if (dest < 12)
                clip(r[dest].xyz);
            else
                clip(ch[dest - 12].xyz);
            continue;
        }
        float4 arg[3];
        [unroll] for (uint j = 0; j < 3; j++) {
            uint s = t[j + 1];
            uint k = (s & 255) | ((s >> 16) & 256);
            float4 v;
            if (k < 12)
                v = r[k];
            else if (!px && vectorWidth && (k == 12 || k == 13 || k >= 272))
                v = batch[id * vectorWidth + (k >= 272 ? k - 270 : k - 12)];
            else if (k >= 272)
                v = px ? ch[k - 271] : extra[id * 14 + k - 272];
            else if (k < 16)
                v = px ? ch[0] : inputs[id * 2 + k - 12];
            else {
                uint n = k - 16, rel = s >> 25;
                if (!px && rel) n += rel == 5 ? aL : a0[(rel - 1) & 3];
                v = px ? pc[k - 16] : (n < 256 ? vc[n & 255] : 0);
            }
            arg[j] = readArg(s, v);
        }
        float4 x = arg[0], y = arg[1], z = arg[2], v = x;
        /* Larger offsets cannot address any constant. Keep them out of range. */
        if (!px && op == 46) {
            int4 index = (int4)clamp(round(x), -256, 256);
            a0 = (mask & uint4(1, 2, 4, 8)) ? index : a0;
            continue;
        }
        const float largest = asfloat(0x7f7fffff);
        if (op == 2)
            v = x + y;
        else if (op == 3)
            v = x - y;
        else if (op == 4)
            v = x * y + z;
        else if (op == 5)
            v = x * y;
        else if (op == 6)
            v = x.x == 0 ? largest : 1.0 / x.x;
        else if (op == 7)
            v = x.x == 0 ? largest : rsqrt(abs(x.x));
        else if (op == 8)
            v = dot(x.xyz, y.xyz);
        else if (op == 9)
            v = dot(x, y);
        else if (op == 10)
            v = min(x, y);
        else if (op == 11)
            v = max(x, y);
        else if (op == 12)
            v = (x < y) ? 1.0 : 0.0;
        else if (op == 13)
            v = (x >= y) ? 1.0 : 0.0;
        else if (op == 14)
            v = exp2(x.x);
        else if (op == 15)
            v = x.x == 0 ? -largest : log2(abs(x.x));
        /* VS LIT clamps the exponent to the signed 8.8 range. */
        else if (!px && op == 16) {
            float power = clamp(x.w, -127.99609375, 127.99609375);
            float spec = x.x > 0 && x.y > 0 ? pow(abs(x.y), power) : 0;
            v = float4(1, max(x.x, 0), spec, 1);
        } else if (!px && op == 17)
            v = float4(1, x.y * y.y, x.z, y.w);
        else if (op == 18)
            v = lerp(z, y, x);
        else if (op == 19)
            v = frac(x);
        else if (op == 32)
            v = y.x == 0 ? 1 : pow(abs(x.x), y.x);
        else if (op == 33)
            v = float4(cross(x.xyz, y.xyz), 0);
        else if (!px && op == 34)
            v = sign(x);
        else if (op == 35)
            v = abs(x);
        else if (op == 36) {
            float len = dot(x.xyz, x.xyz);
            v = x * (len == 0 ? largest : rsqrt(len));
        } else if (op == 37)
            v = float4(cos(x.x), sin(x.x), 0, 0);
        else if (px && op == 66) {
            uint mode = t.z & 255, unit = (t.z >> 8) & 255;
            float3 uv = mode == 1 ? x.xyz / x.w : x.xyz;
            v = fetch(unit, uv, mode == 2 ? x.w : 0);
            if (flags & (1u << unit)) v = float4(v.rrr, 1);
        } else if (px && op == 88)
            v = (x >= 0) ? y : z;
        else if (px && op == 90)
            v = dot(x.xy, y.xy) + z.x;
        if (t.x >> 24) v = saturate(v);
        bool4 write = (mask & uint4(1, 2, 4, 8)) != 0;
        if (dest < 12)
            r[dest] = write ? v : r[dest];
        else if (dest == 48)
            result.pos = write ? v : result.pos;
        /* oFog is separate from oD1.a. Point size remains fixed at one pixel. */
        else if (dest == 60)
            result.f = saturate(v.x);
        else if (dest == 62)
            dz = saturate(v.x);
        else if (dest < 60) {
            uint n = dest == 49 ? 0 : dest - 50;
            ch[n] = write ? v : ch[n];
        }
    }
    [unroll] for (uint m = 0; m < 10; m++) result.link[m] = ch[m];
    return result;
}
V vs(uint id : SV_VertexID, uint instance : SV_InstanceID) {
    float d;
    V v = run(false, id + instance * points, (V)0, d);
    /* FOGANDSPECULARALPHA with programmable vertices exposes zero in
     * PS v1.w even when the vertex shader writes oD1.w. */
    v.link[8] = saturate(v.link[8]);
    v.link[9] = float4(saturate(v.link[9].rgb), 0);
    v.pos.xy += adjust * v.pos.w;
    return v;
}
float4 shade(V v, out float d) {
    float4 c = run(true, 0, v, d).pos;
    if (fog) c.rgb = lerp(((fog >> uint3(16, 8, 0)) & 255) / 255., c.rgb, v.f);
    return c;
}
float4 ps(V v) : SV_Target {
    float d;
    return shade(v, d);
}
/* Full-mask TEXLD, optional modulation or alpha replacement, then MOV. */
float4 psImage(V v) : SV_Target {
    if ((psCode[0].y & 255) == 12) {
        float4 diffuse = image[0].SampleBias(smp[0], v.link[0].xy, 0) * v.link[8];
        if (len2.y == 3) return diffuse;
        return diffuse * (psCode[2].z >> 24 ? v.link[1] : pc[0].wwww);
    }
    float4 c = image[0].SampleBias(smp[0], v.link[1].xy, 0);
    if (len2.y == 2) return c;
    return (psCode[1].x & 255) == 1 ? float4(c.rgb, pc[0].x) : c * v.link[2];
}
/* Each pair contains the positive and negative coordinates of a tap.
 * Accumulate in program order, including its optional colour transform. */
float4 psFilter(V v) : SV_Target {
    if (len2.y == 21) {
        float3 sum = image[0].SampleBias(smp[0], v.link[0].xy, 0).rgb * pc[1].x;
        [unroll] for (uint j = 1; j < 8; ++j)
            sum = image[0].SampleBias(smp[0], v.link[j].xy, 0).rgb * pc[1 + j / 4][j % 4] + sum;
        return float4(sum, pc[0].x) * (pc[0].x - pc[3].w) + pc[3];
    }
    float2 uv[8] = {v.link[1].zw, v.link[1].xy, v.link[2].xy, v.link[2].zw,
                    v.link[3].xy, v.link[3].zw, v.link[4].xy, v.link[4].zw};
    float3 c = image[0].SampleBias(smp[0], uv[0], 0).rgb * pc[1].rgb;
    [unroll] for (uint i = 1; i < 8; ++i)
        c = pc[i + 1].rgb * image[0].SampleBias(smp[0], uv[i], 0).rgb + c;
    if (len2.y == 26) return float4(c, pc[0].x);
    float luminance = c.g * pc[0].x;
    luminance = c.r * pc[0].y + luminance;
    luminance = c.b * pc[0].z + luminance;
    return float4((luminance * pc[10].rgb + c * pc[9].x) + pc[11].rgb, pc[0].w);
}
float4 psDepth(V v, out float d : SV_Depth) : SV_Target {
    float z = v.pos.z;
    float slope = max(abs(ddx(z)), abs(ddy(z)));
    v.pos.z = saturate(z + zBias.x + zBias.y * slope);
    return shade(v, d);
}
