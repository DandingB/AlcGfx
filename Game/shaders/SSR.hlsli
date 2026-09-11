
float3 WorldToScreen(float3 worldPos, float4x4 view, float4x4 proj)
{
    float4 clip = mul(proj, mul(view, float4(worldPos, 1.0)));

    float3 ndc = clip.xyz / clip.w;

    // NDC [-1,1] -> UV [0,1]
    float2 uv;
    uv.x = ndc.x * 0.5 + 0.5;
    uv.y = -ndc.y * 0.5 + 0.5;

    return float3(uv, ndc.z);
}

float4 SSR(float2 uv, float3 back, float3 cameraPosition, float4x4 view, float4x4 proj,
    Texture2D<float4> world, Texture2D<float4> normal, Texture2D<float> depth, Texture2D<float4> reflected,
    SamplerState textureSampler)
{
    float3 worldPos = world.SampleLevel(textureSampler, uv, 0).xyz;

    float3 N = normalize(normal.SampleLevel(textureSampler, uv, 0).xyz);
    N = normalize(N);

    // Direction from surface toward camera
    float3 V = normalize(cameraPosition.xyz - worldPos);

    // Reflection ray
    float3 R = normalize(reflect(-V, N));

    // Small offset to avoid immediately hitting the surface itself
    float3 rayPos = worldPos + R * 0.05;

    // SSR parameters
    const int MAX_STEPS = 64;
    const float STEP_SIZE = 0.15;
    const float THICKNESS = 0.02;

    [loop]
    for (int i = 0; i < MAX_STEPS; ++i)
    {
        rayPos += R * STEP_SIZE;

        float3 screen = WorldToScreen(rayPos, view, proj);
        float2 hitUV = screen.xy;

        // Ray left the screen
        if (hitUV.x < 0.0 || hitUV.x > 1.0 ||
            hitUV.y < 0.0 || hitUV.y > 1.0)
        {
            break;
        }

        // Scene depth at this screen position
        float sceneDepth = depth.SampleLevel(textureSampler, hitUV, 0);

        // Projected ray depth
        float rayDepth = screen.z;

        // If the ray is behind scene geometry, we've hit something
        if (rayDepth > sceneDepth &&
            rayDepth - sceneDepth < THICKNESS)
        {
            float4 reflectedColor =
                reflected.SampleLevel(textureSampler, hitUV, 0);

            // Optional edge fade
            float2 edge = abs(hitUV * 2.0 - 1.0);
            float edgeFade = 1.0 - max(edge.x, edge.y);

            return float4(reflectedColor.rgb, edgeFade);
        }
    }

    // No SSR hit
    return float4(back, 1.0);
}


