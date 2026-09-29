#include "GI_Common.hlsli"

// Accumulates the noisy GI trace over time. The previous frame's result is fetched by
// reprojecting the surface, and each bilinear tap is only trusted if the depth and normal
// stored with it match the surface (disocclusion rejection).

Texture2D<float4> traceInput  : register(t0);
Texture2D<float4> historyPrev : register(t1);
Texture2D<float4> metaPrev    : register(t2); // x: history length, y: linear depth, zw: octahedral normal
Texture2D<float4> gNormal     : register(t3);
Texture2D<float4> gWorldPos   : register(t4);
RWTexture2D<float4> historyOut : register(u5);
RWTexture2D<float4> metaOut    : register(u6);


[numthreads(8, 8, 1)]
void CSMain(uint3 DTid : SV_DispatchThreadID)
{
    int2 giPixel = int2(DTid.xy);
    if (any(giPixel >= int2(resolution.zw)))
        return;

    int2 pixel = GIToFullRes(giPixel);

    float3 P = gWorldPos.Load(int3(pixel, 0)).xyz;
    if (IsSky(P))
    {
        historyOut[giPixel] = float4(0.0, 0.0, 0.0, 1.0);
        metaOut[giPixel] = float4(0.0, 0.0, 0.0, 0.0);
        return;
    }

    float3 N = normalize(gNormal.Load(int3(pixel, 0)).xyz);
    float4 current = traceInput.Load(int3(giPixel, 0));

    float4 history = float4(0.0, 0.0, 0.0, 0.0);
    float historyLength = 0.0;

    float2 prevUV;
    float prevDepth;
    if (filterParams.x > 0.5 && ProjectToUV(prevViewProj, P, prevUV, prevDepth))
    {
        int2 maxTexel = int2(resolution.zw) - 1;

        // GI texel p is centered on full resolution pixel 2p
        float2 prevPos = (prevUV * resolution.xy - 0.5) * 0.5;
        int2 base = int2(floor(prevPos));
        float2 f = prevPos - float2(base);

        float totalWeight = 0.0;

        [unroll]
        for (int i = 0; i < 4; ++i)
        {
            int2 offset = int2(i & 1, i >> 1);
            int2 texel = base + offset;

            if (any(texel < 0) || any(texel > maxTexel))
                continue;

            float4 meta = metaPrev.Load(int3(texel, 0));
            if (meta.x <= 0.0)
                continue;

            bool depthMatches = abs(meta.y - prevDepth) < 0.05 * prevDepth + 0.05;
            bool normalMatches = dot(OctDecode(meta.zw), N) > 0.8;
            if (!depthMatches || !normalMatches)
                continue;

            float w = (offset.x ? f.x : 1.0 - f.x) * (offset.y ? f.y : 1.0 - f.y);

            history += historyPrev.Load(int3(texel, 0)) * w;
            historyLength += meta.x * w;
            totalWeight += w;
        }

        if (totalWeight > 1e-3)
        {
            history /= totalWeight;
            historyLength /= totalWeight;
        }
        else
        {
            history = float4(0.0, 0.0, 0.0, 0.0);
            historyLength = 0.0;
        }
    }

    historyLength = min(historyLength + 1.0, max(filterParams.y, 1.0));

    historyOut[giPixel] = lerp(history, current, 1.0 / historyLength);
    metaOut[giPixel] = float4(historyLength, LinearDepth(viewProj, P), OctEncode(N));
}
