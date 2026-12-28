Texture2D image : register(t0);
SamplerState scaling : register(s0);
struct V {
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
};
V vs(uint id : SV_VertexID) {
    V v;
    v.uv = float2((id << 1) & 2, id & 2);
    v.pos = float4(v.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return v;
}
float4 ps(V v) : SV_Target {
    uint w, h;
    image.GetDimensions(w, h);
    return image.Load(int3(v.uv * float2(w, h), 0));
}
float4 psLinear(V v) : SV_Target {
    return image.SampleLevel(scaling, v.uv, 0);
}
