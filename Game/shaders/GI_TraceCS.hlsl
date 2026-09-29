#include "GI_Common.hlsli"

// Screen space diffuse GI: trace cosine distributed rays against the G-buffer.
//
// Output rgb: average radiance of rays that hit geometry (misses contribute zero)
// Output a:   fraction of rays that escaped, used to weight the sky irradiance

Texture2D<float4> gNormal       : register(t0);
Texture2D<float4> gWorldPos     : register(t1);
Texture2D<float4> sceneRadiance : register(t2); // Previous frame's diffuse surface radiance
RWTexture2D<float4> traceOutput : register(u3);

static const int   MAX_STEPS = 16;
static const float MAX_SAMPLE_LUMINANCE = 64.0;


float3 CosineSampleHemisphere(float3 N, float2 u)
{
    // Branchless orthonormal basis (Duff et al. 2017)
    float s = N.z >= 0.0 ? 1.0 : -1.0;
    float a = -1.0 / (s + N.z);
    float b = N.x * N.y * a;
    float3 T = float3(1.0 + s * N.x * N.x * a, s * b, -s * N.x);
    float3 B = float3(b, s + N.y * N.y * a, -N.y);

    float r = sqrt(u.x);
    float phi = 2.0 * GI_PI * u.y;

    return normalize(T * (r * cos(phi)) + B * (r * sin(phi)) + N * sqrt(max(0.0, 1.0 - u.x)));
}

// Radiance the hit surface emitted last frame. Reprojecting gives multiple bounces over time.
float3 FetchHitRadiance(float3 hitPos, int2 hitPixel)
{
    int2 pixel = hitPixel;

    float2 prevUV;
    float prevDepth;
    if (ProjectToUV(prevViewProj, hitPos, prevUV, prevDepth))
        pixel = int2(prevUV * resolution.xy);

    float3 L = sceneRadiance.Load(int3(pixel, 0)).rgb;

    if (any(isnan(L)) || any(isinf(L)))
        return float3(0.0, 0.0, 0.0);

    // Clamp fireflies, a single bright sample would otherwise take many frames to converge.
    float lum = Luminance(L);
    if (lum > MAX_SAMPLE_LUMINANCE)
        L *= MAX_SAMPLE_LUMINANCE / lum;

    return L;
}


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
        traceOutput[giPixel] = float4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    float3 N = normalize(gNormal.Load(int3(pixel, 0)).xyz);

    const uint  rayCount = clamp(uint(traceParams.x), 1u, 8u);
    const float maxDistance = traceParams.y;
    const float thickness = traceParams.z;
    const bool  radianceValid = traceParams.w > 0.5;

    // Push the origin off the surface to avoid self intersection, more so far from the camera
    // where the G-buffer is less precise.
    float viewDepth = LinearDepth(viewProj, P);
    float3 origin = P + N * (0.02 + 0.002 * viewDepth);
    float minDistance = 0.05 + 0.002 * viewDepth;

    uint rng = PcgHash(uint(giPixel.x) + PcgHash(uint(giPixel.y) + PcgHash(uint(cameraPosition.w))));

    float3 radiance = float3(0.0, 0.0, 0.0);
    float visibility = 0.0;

    for (uint ray = 0; ray < rayCount; ++ray)
    {
        float3 dir = CosineSampleHemisphere(N, float2(Random(rng), Random(rng)));
        float jitter = Random(rng);

        bool hit = false;
        float3 hitRadiance = float3(0.0, 0.0, 0.0);

        [loop]
        for (int s = 0; s < MAX_STEPS; ++s)
        {
            // Quadratic step distribution: dense near the origin where contact detail matters.
            float f = (float(s) + jitter) / MAX_STEPS;
            float t = minDistance + (maxDistance - minDistance) * f * f;
            float stepLength = (maxDistance - minDistance) * (2.0 * f) / MAX_STEPS;

            float2 uv;
            float rayDepth;
            if (!ProjectToUV(viewProj, origin + dir * t, uv, rayDepth))
                break;

            int2 samplePixel = int2(uv * resolution.xy);
            float3 S = gWorldPos.Load(int3(samplePixel, 0)).xyz;

            if (IsSky(S))
                continue;

            float delta = rayDepth - LinearDepth(viewProj, S);

            if (delta > 0.0 && delta < thickness + stepLength)
            {
                hit = true;

                // Surfaces facing away from the ray block light but we don't know what they emit.
                float3 hitNormal = gNormal.Load(int3(samplePixel, 0)).xyz;
                if (radianceValid && dot(hitNormal, dir) < 0.0)
                    hitRadiance = FetchHitRadiance(S, samplePixel);

                break;
            }
        }

        radiance += hitRadiance;
        visibility += hit ? 0.0 : 1.0;
    }

    traceOutput[giPixel] = float4(radiance, visibility) / float(rayCount);
}
