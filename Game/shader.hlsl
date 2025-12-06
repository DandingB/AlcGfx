struct VertexInput
{
    float4 position : POSITION;
    float2 texcoord : TEXCOORD;
    float4 normal : NORMAL;
    float4 tangent : TANGENT;
};

struct VertexOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float4 normal : NORMAL;
    float4 tangent : TANGENT;
    float4 worldpos : TEXCOORD1;
};

// Constant buffer with transformation matrices ------------------------

cbuffer TransformationData : register(b0)
{
    float4x4 modelMatrix;
    float4x4 viewMatrix;
    float4x4 perspectiveMatrix;
};


// Vertex shader -------------------------------------------------------

VertexOutput VSMain(VertexInput input)
{
    VertexOutput output;

    //float4 worldPos = mul(modelMatrix, float4(input.position, 1.0));
    //float4 viewPos  = mul(viewMatrix, worldPos);
    //float4 clipPos  = mul(perspectiveMatrix, viewPos);

    output.position = input.position;
    output.position = mul(modelMatrix, output.position);
    output.worldpos = output.position;
    output.position = mul(viewMatrix, output.position);
    output.position = mul(perspectiveMatrix, output.position);
    

    
    output.texcoord = input.texcoord;
    output.normal = normalize(mul(input.normal, modelMatrix));
    output.tangent = normalize(mul(input.tangent, modelMatrix));
    
    //output.normal = output.normal * 0.5f + 0.5f; // map -1..1 -> 0..1 (Because UNORM is only 0..1)


    return output;
}

// Pixel shader --------------------------------------------------------

Texture2D<float4> colorTexture : register(t0);
SamplerState textureSampler : register(s0); // Set to point/nearest in your sampler state

struct PS_OUTPUT
{
    float4 color : SV_Target0;
    float4 normal : SV_Target1;
    float4 world : SV_Target2;
};

PS_OUTPUT PSMain(VertexOutput input)
{
    float4 colorSample = colorTexture.Sample(textureSampler, input.texcoord);
    
    PS_OUTPUT output;
    output.color = colorSample;
    output.normal = float4(input.normal.xyz, 1.0);
    output.world = float4(input.worldpos.xyz, 1.0);
    return output;
}