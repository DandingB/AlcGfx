#include "GI_Common.hlsli"

// One iteration of an edge-aware a-trous wavelet filter. Run several times with a growing
// step size (1, 2, 4, ...) to get a wide blur that stops at geometric edges.

Texture2D<float4> filterInput : register(t0);
Texture2D<float4> gNormal     : register(t1);
Texture2D<float4> gWorldPos   : register(t2);
RWTexture2D<float4> filterOutput : register(u3);

// B3 spline kernel, indexed by |offset|
static const float KERNEL[3] = { 3.0 / 8.0, 1.0 / 4.0, 1.0 / 16.0 };


[numthreads(8, 8, 1)]
void CSMain(uint3 DTid : SV_DispatchThreadID)
{
    int2 giPixel = int2(DTid.xy);
    if (any(giPixel >= int2(resolution.zw)))
        return;

    float4 center = filterInput.Load(int3(giPixel, 0));

    float3 P = gWorldPos.Load(int3(GIToFullRes(giPixel), 0)).xyz;
    if (IsSky(P))
    {
        filterOutput[giPixel] = center;
        return;
    }

    float3 N = normalize(gNormal.Load(int3(GIToFullRes(giPixel), 0)).xyz);

    int stepSize = max(int(filterParams.z), 1);
    int2 maxTexel = int2(resolution.zw) - 1;

    // Allowed distance from the center pixel's tangent plane, grows with depth and filter radius
    float planeTolerance = (0.02 + 0.01 * LinearDepth(viewProj, P)) * stepSize;

    float4 sum = float4(0.0, 0.0, 0.0, 0.0);
    float weightSum = 0.0;

    [unroll]
    for (int y = -2; y <= 2; ++y)
    {
        [unroll]
        for (int x = -2; x <= 2; ++x)
        {
            int2 texel = giPixel + int2(x, y) * stepSize;

            if (any(texel < 0) || any(texel > maxTexel))
                continue;

            int2 fullResTexel = GIToFullRes(texel);
            float3 Pt = gWorldPos.Load(int3(fullResTexel, 0)).xyz;

            if (IsSky(Pt))
                continue;

            float3 Nt = gNormal.Load(int3(fullResTexel, 0)).xyz;

            float w = KERNEL[abs(x)] * KERNEL[abs(y)];
            w *= pow(saturate(dot(N, Nt)), 16.0);
            w *= exp(-abs(dot(N, Pt - P)) / planeTolerance);

            sum += filterInput.Load(int3(texel, 0)) * w;
            weightSum += w;
        }
    }

    filterOutput[giPixel] = weightSum > 1e-5 ? sum / weightSum : center;
}
