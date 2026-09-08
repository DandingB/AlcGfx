#define GAMMA 2.2f
#define PI 3.14159265359

struct VertexOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};


// Vertex shader -------------------------------------------------------

VertexOutput VSMain(uint vertexID : SV_VertexID)
{
    VertexOutput output;
    
    float2 pos[3] =
    {
        float2(-1.0, -1.0),
        float2(3.0, -1.0),
        float2(-1.0, 3.0),
        
    };

    float2 uv[3] =
    {
        float2(0.0, 1.0),
        float2(2.0, 1.0),
        float2(0.0, -1.0),
        
    };

    output.position = float4(pos[vertexID], 0.0, 1.0);
    output.texcoord = uv[vertexID];
    
    // Flip the x-coordinate of the texture coordinate to correct for the cubemap orientation. 
    // DirectX uses a left-handed coordinate system, while the cubemap is typically defined in a right-handed coordinate system.
    output.texcoord.x = 1.0 - output.texcoord.x;

    return output;
}


float3 GetRayDir(float2 ndc, float4x4 invView, float4x4 invProj)
{
    ndc.y = -ndc.y;

    // Go from NDC to view space (camera at origin)
    float4 viewPos = mul(invProj, float4(ndc, 1.0f, 1.0f));
    viewPos /= viewPos.w;

    // View-space direction from camera
    float3 dirView = normalize(viewPos.xyz);

    // Rotate into world space using invView's rotation (ignore translation)
    float3x3 rotWorld = (float3x3) invView;
    float3 raydir = normalize(mul(rotWorld, dirView));

    return raydir;
}

TextureCube<float4> cubeTexture : register(t0);
SamplerState textureSampler : register(s0);

// Pixel shader --------------------------------------------------------

cbuffer data : register(b0)
{
    float4x4 invView;
    float4x4 invProj;
};


float4 PSMain(VertexOutput input) : SV_TARGET
{
    float3 N = GetRayDir(input.texcoord * 2.0f - 1.0f, invView, invProj);
    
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

            irradiance += cubeTexture.Sample(textureSampler, sampleVec).rgb * cos(theta) * sin(theta);
            nrSamples++;
        }
    }
    irradiance = PI * irradiance * (1.0 / float(nrSamples));
    
    return float4(irradiance, 1.0);
}