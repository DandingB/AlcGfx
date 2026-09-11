#define PI 3.14159265359

TextureCube<float4> cube : register(t0);
RWTexture2DArray<float4> cubeMip : register(u1);
SamplerState textureSampler : register(s0);

cbuffer PrefilterParams : register(b0)
{
    uint MipSize; // Width/height of the output mip
    uint MipLevel; // Current output mip level
    uint NumSamples; // e.g. 64
    float roughness; // 0..1
};

float DistributionGGX(float3 N, float3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float nom = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / denom;
}


float RadicalInverse_VdC(uint bits)
{
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10; // / 0x100000000
}

float2 Hammersley(uint i, uint N)
{
    return float2(float(i) / float(N), RadicalInverse_VdC(i));
}

float3 ImportanceSampleGGX(float2 Xi, float3 N, float roughness)
{
    float a = roughness * roughness;
	
    float phi = 2.0 * PI * Xi.x;
    float cosTheta = sqrt((1.0 - Xi.y) / (1.0 + (a * a - 1.0) * Xi.y));
    float sinTheta = sqrt(1.0 - cosTheta * cosTheta);
	
    // from spherical coordinates to cartesian coordinates
    float3 H;
    H.x = cos(phi) * sinTheta;
    H.y = sin(phi) * sinTheta;
    H.z = cosTheta;
	
    // from tangent-space vector to world-space sample vector
    float3 up = abs(N.z) < 0.999 ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0);
    float3 tangent = normalize(cross(up, N));
    float3 bitangent = cross(N, tangent);
	
    float3 sampleVec = tangent * H.x + bitangent * H.y + N * H.z;
    return normalize(sampleVec);
}


float3 CubeFaceDirection(uint face, float2 uv)
{
    // Map [0,1] -> [-1,1]
    float2 p = uv * 2.0 - 1.0;

    float3 dir;

    switch (face)
    {
        case 0: // +X
            dir = float3(1.0, -p.y, -p.x);
            break;

        case 1: // -X
            dir = float3(-1.0, -p.y, p.x);
            break;

        case 2: // +Y
            dir = float3(p.x, 1.0, p.y);
            break;

        case 3: // -Y
            dir = float3(p.x, -1.0, -p.y);
            break;

        case 4: // +Z
            dir = float3(p.x, -p.y, 1.0);
            break;

        case 5: // -Z
            dir = float3(-p.x, -p.y, -1.0);
            break;

        default:
            dir = float3(0.0, 0.0, 1.0);
            break;
    }

    return normalize(dir);
}

[numthreads(8, 8, 1)]
void CSMain(uint3 DTid : SV_DispatchThreadID)
{
    uint2 pixel = DTid.xy;
    uint face = DTid.z;

    uint width, height, elements;
    cubeMip.GetDimensions(width, height, elements);

    
    // Output is 6 faces
    if (pixel.x >= width ||
        pixel.y >= height ||
        face >= 6)
    {
        return;
    }
    

    // Texel center -> [0,1]
    float2 uv = (float2(pixel) + 0.5) / float(width);

    // Reflection / normal direction for this cubemap texel
    float3 N = CubeFaceDirection(face, uv);
    float3 V = N;

    const uint SAMPLE_COUNT = NumSamples;
    float totalWeight = 0.0;
    float3 prefilteredColor = float3(0.0, 0.0, 0.0);
    for (uint i = 0u; i < SAMPLE_COUNT; ++i)
    {
        float2 Xi = Hammersley(i, SAMPLE_COUNT);
        float3 H = ImportanceSampleGGX(Xi, N, roughness);
        float3 L = normalize(2.0 * dot(V, H) * H - V);

        
        float NdotL = max(dot(N, L), 0.0);
        if (NdotL > 0.0)
        {
            // sample from the environment's mip level based on roughness/pdf
            float D = DistributionGGX(N, H, roughness);
            float NdotH = max(dot(N, H), 0.0);
            float HdotV = max(dot(H, V), 0.0);
            float pdf = D * NdotH / (4.0 * HdotV) + 0.0001;

            float resolution = 256.0; // resolution of source cubemap (per face)
            float saTexel = 4.0 * PI / (6.0 * resolution * resolution);
            float saSample = 1.0 / (float(SAMPLE_COUNT) * pdf + 0.0001);

            float mipLevel = roughness == 0.0 ? 0.0 : 0.5 * log2(saSample / saTexel);
            
            prefilteredColor += cube.SampleLevel(textureSampler, L, 0.0).rgb * NdotL;
            totalWeight += NdotL;
        }
    }
    prefilteredColor = prefilteredColor / totalWeight;

    cubeMip[uint3(pixel, face)] = float4(prefilteredColor, 1.0);
}