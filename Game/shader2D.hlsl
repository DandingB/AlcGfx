struct VertexInput
{
    float2 position : POSITION;
    float2 texcoord : TEXCOORD0;
};

struct VertexOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};


// Vertex shader -------------------------------------------------------

VertexOutput VSMain(VertexInput input)
{
    VertexOutput output;

    output.position = float4(input.position, 0.0, 1.0);
    output.texcoord = input.texcoord;

    return output;
}

// Pixel shader --------------------------------------------------------

Texture2D<float4> albedo : register(t0);
Texture2D<float4> normal : register(t1);

SamplerState textureSampler : register(s0);

float4 PSMain(VertexOutput input) : SV_TARGET
{
    float3 lightDir = normalize(float3(-1.0, -1.0, 0.0));
    float3 lightColor = float3(1.0, 1.0, 1.0);

    float3 tex = albedo.Sample(textureSampler, input.texcoord).xyz;
    float3 norm = normal.Sample(textureSampler, input.texcoord).xyz;


    float3 N = normalize(norm); // * 2.0f - 1.0f); // decode back to -1..1 
    float3 L = normalize(-lightDir); 

    float NdotL = saturate(dot(N, L));
    float3 diffuse = lightColor * tex * NdotL;
    diffuse += float3(0.1, 0.1, 0.1) * tex;

    return float4(diffuse, 1.0f);
}