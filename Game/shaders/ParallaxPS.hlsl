struct VertexOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float4 normal : NORMAL;
    float4 tangent : TANGENT;
    float4 worldpos : TEXCOORD1;
};

struct PS_OUTPUT
{
    float4 color : SV_Target0;
    float4 normal : SV_Target1;
    float4 world : SV_Target2;
};

Texture2D<float4> colorTexture : register(t0);
Texture2D<float4> normalTexture : register(t1);
Texture2D<float4> mapsTexture : register(t2);
SamplerState textureSampler : register(s0);

cbuffer camera : register(b0)
{
    float3 cameraPosition;
};



float2 ParallaxMapping(float2 texCoords, float3 viewDir)
{
    const float heightScale = 0.02;

    const float minLayers = 8.0;
    const float maxLayers = 32.0;

    float ndotv = saturate(abs(viewDir.z));
    float numLayers = lerp(maxLayers, minLayers, ndotv);

    float layerDepth = 1.0 / numLayers;
    float currentLayerDepth = 0.0;

    // Avoid instability at grazing angles
    float viewZ = max(abs(viewDir.z), 0.05);

    float2 P = viewDir.xy / viewZ * heightScale;
    float2 deltaTexCoords = P / numLayers;

    float2 currentTexCoords = texCoords;

    float currentDepthMapValue =
        mapsTexture.Sample(textureSampler, currentTexCoords).z;

    while (currentLayerDepth < currentDepthMapValue)
    {
        currentTexCoords -= deltaTexCoords;

        currentDepthMapValue =
            mapsTexture.Sample(textureSampler, currentTexCoords).z;

        currentLayerDepth += layerDepth;
    }

    // Coordinate before collision
    float2 prevTexCoords = currentTexCoords + deltaTexCoords;

    float afterDepth =
        currentDepthMapValue - currentLayerDepth;

    float beforeDepth =
        mapsTexture.Sample(textureSampler, prevTexCoords).z
        - currentLayerDepth
        + layerDepth;

    float weight = afterDepth / (afterDepth - beforeDepth);

    return lerp(currentTexCoords, prevTexCoords, weight);
}

PS_OUTPUT PSMain(VertexOutput input)
{
    // Build orthonormal basis.
    float3 N = input.normal.xyz;
    float3 T = normalize(input.tangent.xyz - dot(input.tangent.xyz, N) * N);
    float3 B = cross(N, T);

    float3x3 TBN = float3x3(T, B, N);

    // World-space -> tangent-space view direction
    float3 viewDirW = normalize(cameraPosition - input.worldpos.xyz);
    float3 viewDirT = normalize(mul(viewDirW, TBN));

    float2 texCoords = input.texcoord;
    texCoords = ParallaxMapping(input.texcoord, viewDirT);
    //if (texCoords.x > 1.0 || texCoords.y > 1.0 || texCoords.x < 0.0 || texCoords.y < 0.0)
    //    discard;
    
    float4 colorSample = colorTexture.Sample(textureSampler, input.texcoord * 10.0);
    float4 normalSample = normalTexture.Sample(textureSampler, input.texcoord * 10.0);
    float4 mapsSample = mapsTexture.Sample(textureSampler, input.texcoord * 10.0);
    
    float3 normalT = 2.0f * normalSample.xyz - 1.0f;

    // Transform from tangent space to world space.
    float3 bumpedNormalW = lerp(normalize(mul(normalT, TBN)), input.normal.xyz, 0.5);

    PS_OUTPUT output;
    output.color = colorSample;
    output.normal = float4(bumpedNormalW, mapsSample.x);
    output.world = float4(input.worldpos.xyz, mapsSample.y);
    return output;
}