struct VertexInput
{
    float4 position : POSITION;
    float2 texcoord : TEXCOORD;
    float4 normal : NORMAL;
    float4 tangent : TANGENT;
    int4   bones : BONEINDEX;
    float4 weights : BONEWEIGHTS;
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

cbuffer BoneBuffer : register(b1)
{
    float4x4 Bone[128];
};

// Vertex shader -------------------------------------------------------

VertexOutput VSMain(VertexInput input)
{
    VertexOutput output;
    
    input.position.w = 1;
    input.normal.w = 0;
    input.tangent.w = 0;
    
    float4x4 bone = 0;
    bone += Bone[input.bones[0]] * input.weights[0];
    bone += Bone[input.bones[1]] * input.weights[1];
    bone += Bone[input.bones[2]] * input.weights[2];
    bone += Bone[input.bones[3]] * input.weights[3];

    //output.position = mul(input.position, bone);
    //output.normal = mul(input.normal, bone);
    //output.tangent = mul(input.tangent, bone);
    
    output.position = mul(bone, input.position);
    output.normal = mul(bone, input.normal);
    output.tangent = mul(bone, input.tangent);

    output.position = mul(modelMatrix, output.position);
    output.worldpos = output.position;
    output.position = mul(viewMatrix, output.position);
    output.position = mul(perspectiveMatrix, output.position);
    
    output.texcoord = input.texcoord;
    output.normal = normalize(mul(modelMatrix, output.normal));
    output.tangent = normalize(mul(modelMatrix, output.tangent));
    
    //output.normal = output.normal * 0.5f + 0.5f; // map -1..1 -> 0..1 (Because UNORM is only 0..1)

    return output;
}

// Pixel shader --------------------------------------------------------

Texture2D<float4> colorTexture : register(t0);
Texture2D<float4> computeTexture : register(t1);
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
    float4 computeSample = computeTexture.Sample(textureSampler, input.texcoord);

    PS_OUTPUT output;
    output.color = colorSample;
    output.normal = float4(input.normal.xyz, 1.0);
    output.world = float4(input.worldpos.xyz, 1.0);
    return output;
}