#ifndef GI_COMMON_HLSLI
#define GI_COMMON_HLSLI

// Shared by the screen space global illumination passes (trace, temporal, denoise).
//
// The GI buffers run at half resolution. Every GI texel represents the full
// resolution G-buffer pixel at (texel * 2), so all passes read the G-buffer with Load()
// and never need a sampler (Metal compute pipelines have no static samplers).

cbuffer GIConstants : register(b0)
{
    float4x4 viewProj;
    float4x4 prevViewProj;
    float4   cameraPosition; // xyz: camera position, w: frame index
    float4   resolution;     // xy: full resolution, zw: GI resolution
    float4   traceParams;    // x: rays per pixel, y: max ray distance, z: thickness, w: scene radiance valid
    float4   filterParams;   // x: history valid, y: max history length, z: a-trous step size, w: unused
};

static const float GI_PI = 3.14159265359;

int2 GIToFullRes(int2 giPixel)
{
    return min(giPixel * 2, int2(resolution.xy) - 1);
}

// The G-buffer is cleared to zero, so sky pixels have a world position of exactly zero.
bool IsSky(float3 worldPos)
{
    return all(worldPos == 0.0);
}

// Distance along the camera's forward axis (clip.w for a perspective projection).
float LinearDepth(float4x4 vp, float3 worldPos)
{
    return mul(vp, float4(worldPos, 1.0)).w;
}

// Returns false if the point is behind the camera or outside the screen.
bool ProjectToUV(float4x4 vp, float3 worldPos, out float2 uv, out float depth)
{
    float4 clip = mul(vp, float4(worldPos, 1.0));
    depth = clip.w;
    uv = float2(-1.0, -1.0);

    if (clip.w <= 1e-4)
        return false;

    float2 ndc = clip.xy / clip.w;
    uv = float2(ndc.x * 0.5 + 0.5, -ndc.y * 0.5 + 0.5);

    return all(uv >= 0.0) && all(uv < 1.0);
}

float Luminance(float3 color)
{
    return dot(color, float3(0.2126, 0.7152, 0.0722));
}

uint PcgHash(uint v)
{
    uint state = v * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

// Uniform float in [0, 1)
float Random(inout uint state)
{
    state = PcgHash(state);
    return float(state >> 8) * (1.0 / 16777216.0);
}

float2 OctWrap(float2 v)
{
    return (1.0 - abs(v.yx)) * float2(v.x >= 0.0 ? 1.0 : -1.0, v.y >= 0.0 ? 1.0 : -1.0);
}

float2 OctEncode(float3 n)
{
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    n.xy = n.z >= 0.0 ? n.xy : OctWrap(n.xy);
    return n.xy;
}

float3 OctDecode(float2 e)
{
    float3 n = float3(e.x, e.y, 1.0 - abs(e.x) - abs(e.y));
    float t = saturate(-n.z);
    n.x += n.x >= 0.0 ? -t : t;
    n.y += n.y >= 0.0 ? -t : t;
    return normalize(n);
}

#endif
