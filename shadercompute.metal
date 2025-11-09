#include <metal_stdlib>
using namespace metal;

kernel void addOneToBuffer(device float* data [[buffer(0)]], uint gid [[thread_position_in_grid]])
{
    // Assumes you dispatch exactly as many threads as elements in 'data'
    data[gid] = data[gid] + 1.0;
}

kernel void generateImage( texture2d<float, access::write> colorTexture [[texture(0)]], device float* data [[buffer(0)]], uint2 gid [[thread_position_in_grid]])
{
    uint width = colorTexture.get_width();
    uint height = colorTexture.get_height();

    float2 uv = float2(gid) / float2(width, height);

    float2 p  = uv * 2.0 - 1.0;

    float t = data[0];

    float v = 0.0;
    v += sin(10.0 * p.x + t * 1.3);
    v += sin(10.0 * p.y + t * 1.7);
    v += sin(10.0 * (p.x + p.y) + t * 0.7);
    v += sin(10.0 * length(p + float2(sin(t), cos(t))) );

    v = v * 0.25 + 0.5;

    float3 col = 0.5 + 0.5 * cos(6.28318 * (v + float3(0.0, 0.33, 0.67)));

    float4 color = float4(col, 1.0);

    colorTexture.write(color, gid);
}
