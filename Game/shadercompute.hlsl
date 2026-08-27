
RWStructuredBuffer<float> data1 : register(u0);

[numthreads(1, 1, 1)]
void addOneToBuffer(uint3 DTid : SV_DispatchThreadID)
{
    uint gid = DTid.x;

    data1[gid] = data1[gid] + 1.0;
}

struct SHCoefficients
{
    float4 l00, l1m1, l10, l11, l2m2, l2m1, l20, l21, l22;
};


RWTexture2D<float4>                colorTexture : register(u0);
RWStructuredBuffer<SHCoefficients> shCoefficients : register(u1);

cbuffer data : register(b0)
{
    float time;
}

[numthreads(1, 1, 1)]
void generateImage(uint3 DTid : SV_DispatchThreadID)
{
    uint2 gid = DTid.xy;

    uint width, height;
    colorTexture.GetDimensions(width, height);

    float2 uv = (float2)gid / float2(width, height);
    float2 p  = uv * 2.0 - 1.0;

    float t = time;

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
    
    
    shCoefficients[0].l00 = float4(0.7953949, 0.4405923, 0.5459412, 0);
    shCoefficients[0].l1m1 = float4(0.3981450, 0.3526911, 0.6097158, 0);
    shCoefficients[0].l10 = float4(-0.3424573, -0.1838151, -0.2715583, 0);
    shCoefficients[0].l11 = float4(-0.2944621, -0.0560606, 0.0095193, 0);
    shCoefficients[0].l2m2 = float4(-0.1123051, -0.0513088, -0.1232869, 0);
    shCoefficients[0].l2m1 = float4(-0.2645007, -0.2257996, -0.4785847, 0);
    shCoefficients[0].l20 = float4(-0.1569444, -0.0954703, -0.1485053, 0);
    shCoefficients[0].l21 = float4(0.5646247, 0.2161586, 0.1402643, 0);
    shCoefficients[0].l22 = float4(0.2137442, -0.0547578, -0.3061700, 0);

}
