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

Texture2D<float4> colorTexture : register(t0);
SamplerState textureSampler : register(s0);

float4 PSMain(VertexOutput input) : SV_TARGET
{
    //return float4(1.0, 0.0, 0.0, 1.0);
    float4 colorSample = colorTexture.Sample(textureSampler, input.texcoord);
    return colorSample;
}