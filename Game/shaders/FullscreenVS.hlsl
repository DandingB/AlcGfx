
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


VertexOutput VSMain(uint vertexID : SV_VertexID)
{
    VertexOutput output;
    
    float2 pos[3] =
    {
        float2(-1.0, -1.0),
        float2(3.0, -1.0),
        float2(-1.0, 3.0),
        
    };

    float2 uv[3] =
    {
        float2(0.0, 1.0),
        float2(2.0, 1.0),
        float2(0.0, -1.0),
        
    };

    output.position = float4(pos[vertexID], 0.0, 1.0);
    output.texcoord = uv[vertexID];

    return output;
}
