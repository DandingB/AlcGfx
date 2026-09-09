#define PI 3.14159265359

TextureCube<float4> cubeTexture : register(t0);
RWTexture2DArray<float4> irrTexture : register(u0);
SamplerState textureSampler : register(s0);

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

[numthreads(1, 1, 1)]
void CSMain(uint3 DTid : SV_DispatchThreadID)
{
    uint2 pixel = DTid.xy;
    uint face = DTid.z;
    
    uint width, height, elements;
    irrTexture.GetDimensions(width, height, elements);

    // Texel center -> [0,1]
    float2 uv = (float2(pixel) + 0.5) / float(width);

    // Reflection / normal direction for this cubemap texel
    float3 N = CubeFaceDirection(face, uv);
    float3 V = N;
    
    float3 irradiance = float3(0.0, 0.0, 0.0);
    
    float3 up = float3(0.0, 1.0, 0.0);
    float3 right = normalize(cross(up, N));
    up = normalize(cross(N, right));
    
    float sampleDelta = 0.025;
    float nrSamples = 0.0;
    for (float phi = 0.0; phi < 2.0 * PI; phi += sampleDelta)
    {
        for (float theta = 0.0; theta < 0.5 * PI; theta += sampleDelta)
        {
            // spherical to cartesian (in tangent space)
            float3 tangentSample = float3(sin(theta) * cos(phi), sin(theta) * sin(phi), cos(theta));
            // tangent space to world
            float3 sampleVec = tangentSample.x * right + tangentSample.y * up + tangentSample.z * N;

            irradiance += cubeTexture.SampleLevel(textureSampler, sampleVec, 0.0).rgb * cos(theta) * sin(theta);
            nrSamples++;
        }
    }
    irradiance = PI * irradiance * (1.0 / float(nrSamples));

    irrTexture[uint3(pixel, face)] = float4(irradiance, 1.0);
}





