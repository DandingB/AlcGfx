
RWStructuredBuffer<float> data1 : register(u0);

[numthreads(1, 1, 1)]
void addOneToBuffer(uint3 DTid : SV_DispatchThreadID)
{
    uint gid = DTid.x;

    data1[gid] = data1[gid] + 1.0;
}


RWTexture2D<float4>   colorTexture : register(u0);
StructuredBuffer<float> data2       : register(t0);

[numthreads(1, 1, 1)]
void generateImage(uint3 DTid : SV_DispatchThreadID)
{
    uint2 gid = DTid.xy;

    uint width, height;
    colorTexture.GetDimensions(width, height);

    float2 uv = (float2)gid / float2(width, height);
    float2 p  = uv * 2.0 - 1.0;

    float t = data2[0];

    float v = 0.0;
    v += sin(10.0 * p.x + t * 1.3);
    v += sin(10.0 * p.y + t * 1.7);
    v += sin(10.0 * (p.x + p.y) + t * 0.7);
    v += sin(10.0 * length(p + float2(sin(t), cos(t))));

    v = v * 0.25 + 0.5;

    float3 col = 0.5 + 0.5 * cos(6.28318 * (v + float3(0.0, 0.33, 0.67)));

    float4 color = float4(col, 1.0);

    // RWTexture2D write
    colorTexture[gid] = color;
}
