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
    output.normal.xyz = normalize(mul((float3x3)modelMatrix, input.normal.xyz));
    output.tangent.xyz = normalize(mul((float3x3)modelMatrix, input.tangent.xyz));
    
    //output.normal = output.normal * 0.5f + 0.5f; // map -1..1 -> 0..1 (Because UNORM is only 0..1)


    return output;
}

// Pixel shader --------------------------------------------------------

Texture2D<float4> colorTexture : register(t0);
Texture2D<float4> normalTexture : register(t1);
Texture2D<float4> mapsTexture : register(t2);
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
    return output;
}