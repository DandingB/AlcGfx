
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
    float4 subsurface : SV_Target3;
};

Texture2D<float4> colorTexture : register(t0);
Texture2D<float4> normalTexture : register(t1);
Texture2D<float4> mapsTexture : register(t2);
SamplerState textureSampler : register(s0);


PS_OUTPUT PSMain(VertexOutput input)
{
    float4 colorSample = colorTexture.Sample(textureSampler, input.texcoord);
    float4 normalSample = normalTexture.Sample(textureSampler, input.texcoord);
    float4 mapsSample = mapsTexture.Sample(textureSampler, input.texcoord);
    
    float3 normalT = 2.0f * normalSample.xyz - 1.0f;
    // Build orthonormal basis.
    float3 N = input.normal.xyz;
    float3 T = normalize(input.tangent.xyz - dot(input.tangent.xyz, N) * N);
    float3 B = cross(N, T);

    float3x3 TBN = float3x3(T, B, N);

    // Transform from tangent space to world space.
    float3 bumpedNormalW = lerp(normalize(mul(normalT, TBN)), input.normal.xyz, 0.5);
    
    
    PS_OUTPUT output;
    output.color = colorSample;
    output.normal = float4(bumpedNormalW, mapsSample.x);
    output.world = float4(input.worldpos.xyz, mapsSample.y);
    output.subsurface = float4(0.0, 0.0, 0.0, 0.0);
    return output;
}