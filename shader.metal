#include <metal_stdlib>
using namespace metal;

struct VertexInput 
{
    float3 position [[attribute(0)]];
    float2 texcoord [[attribute(1)]];
};

struct VertexOutput 
{
    float4 position [[position]];
    float2 texcoord;
};

struct TransformationData {
    float4x4 modelMatrix;
    float4x4 viewMatrix;
    float4x4 perspectiveMatrix;
};




//VertexOutput vertex VSMain( VertexInput input [[stage_in]], constant float4x4& transform [[buffer(1)]]) 

VertexOutput vertex VSMain( VertexInput input [[stage_in]], constant TransformationData& transformationData [[buffer(1)]]) 
{
    VertexOutput payload;
    //payload.position = float4(float4x4(transform) * float4(input.position, 1.0));
    payload.position = transformationData.perspectiveMatrix * transformationData.viewMatrix * transformationData.modelMatrix * float4(input.position, 1.0);
    payload.texcoord = input.texcoord;
    return payload;
}

// struct MatArgs {
//     texture2d<float> color [[id(0)]];
// };

// float4 fragment PSMain(VertexOutput frag [[stage_in]], constant MatArgs& argss [[buffer(0)]]) 
float4 fragment PSMain(VertexOutput frag [[stage_in]], texture2d<float> colorTexture [[texture(0)]], sampler samp [[sampler(0)]]) 
{
    constexpr sampler textureSampler (mag_filter::nearest, min_filter::nearest);

    const float4 colorSample = colorTexture.sample(textureSampler, frag.texcoord);
    return colorSample;

}


kernel void addOneToBuffer(device float* data [[buffer(0)]], uint gid [[thread_position_in_grid]])
{
    // Assumes you dispatch exactly as many threads as elements in 'data'
    data[gid] = data[gid] + 1.0;
}
