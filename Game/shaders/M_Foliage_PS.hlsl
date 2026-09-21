
struct VertexOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float4 normal : NORMAL;
    float4 tangent : TANGENT;
    float4 worldpos : TEXCOORD1;
    bool   isFront : SV_IsFrontFace;
};

Texture2D<float4> albedoTexture : register(t0);
Texture2D<float4> normalTexture : register(t1);
SamplerState textureSampler : register(s0);

struct PS_OUTPUT
{
    float4 color : SV_Target0;
    float4 normal : SV_Target1;
    float4 world : SV_Target2;
    float4 subsurface : SV_Target3;
};

PS_OUTPUT PSMain(VertexOutput input)
{
    float4 colorSample = albedoTexture.Sample(textureSampler, input.texcoord);
    
    if (colorSample.a < 1.0)
        discard;
    
    float4 normalSample = normalTexture.Sample(textureSampler, input.texcoord);
    
    float3 normalT = 2.0f * normalSample.xyz - 1.0f;
    // Build orthonormal basis.
    float3 N = input.normal.xyz;
    float3 T = normalize(input.tangent.xyz - dot(input.tangent.xyz, N) * N);
    float3 B = cross(N, T);

    float3x3 TBN = float3x3(T, B, N);

    // Transform from tangent space to world space.
    float3 bumpedNormalW = lerp(normalize(mul(normalT, TBN)), input.normal.xyz, 0.0);
    
    if (!input.isFront)
        bumpedNormalW = -bumpedNormalW;
    
    PS_OUTPUT output;
    output.color = colorSample;
    output.normal = float4(bumpedNormalW, 0.5);

    output.world = float4(input.worldpos.xyz, 0.0);
    output.subsurface = colorSample * float4(0.45, 0.5, 0.1, 1.0);
   
    return output;
}