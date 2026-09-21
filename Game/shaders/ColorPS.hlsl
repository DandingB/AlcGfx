
struct VertexOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float4 normal : NORMAL;
    float4 tangent : TANGENT;
    float4 worldpos : TEXCOORD1;
};


// Pixel shader --------------------------------------------------------

SamplerState textureSampler : register(s0); // Set to point/nearest in your sampler state

cbuffer MaterialProperties : register(b0)
{
    float4 baseColor;
    float roughness;
    float metallic;
    float unused1;
    float unused2;
};

struct PS_OUTPUT
{
    float4 color : SV_Target0;
    float4 normal : SV_Target1;
    float4 world : SV_Target2;
    float4 subsurface : SV_Target3;
};

PS_OUTPUT PSMain(VertexOutput input)
{
    PS_OUTPUT output;
    output.color = baseColor;
    output.normal = float4(normalize(input.normal.xyz), roughness);
    output.world = float4(input.worldpos.xyz, metallic);
    output.subsurface = float4(0.8, 0.5, 0.5, 1.0);
    return output;
}