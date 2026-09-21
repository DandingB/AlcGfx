#include "AtmosphericScattering.hlsli"

struct VertexOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};


float3 GetRayDir(float2 ndc, float4x4 invView, float4x4 invProj)
{
    ndc.y = -ndc.y;

    // Go from NDC to view space (camera at origin)
    float4 viewPos = mul(invProj, float4(ndc, 1.0f, 1.0f));
    viewPos /= viewPos.w;

    // View-space direction from camera
    float3 dirView = normalize(viewPos.xyz);

    // Rotate into world space using invView's rotation (ignore translation)
    float3x3 rotWorld = (float3x3) invView;
    float3 raydir = normalize(mul(rotWorld, dirView));
    
    //raydir.z = -raydir.z; // Flip Z to match right-handed coordinate system

    return raydir;
}


cbuffer data : register(b0)
{
    float4 cameraPosition;
    float4 lightDirection;
    float4x4 invView;
    float4x4 invProj;
};



float4 PSMain(VertexOutput input) : SV_TARGET
{
    float3 lightDir = lightDirection.xyz;
    
    float3 raydir = GetRayDir(input.texcoord * 2.0 - 1.0, invView, invProj);
    float3 L = normalize(-lightDir);
    
    float3 color = float3(0.0, 0.0, 0.0); // background color (black)
    
    float3 lightColor = float3(1.0, 1.0, 1.0) * 100.0;
    //color = DrawSunDisc(color, raydir, L, 1000000000.0);

    color = calculate_scattering(
       cameraPosition.xyz, // the position of the camera
       raydir, // the camera vector (ray direction of this pixel)
       1000000000.0, // max dist, essentially the scene depth
       color, // scene color, the color of the current pixel being rendered
       L, // light direction
       lightColor * 1.5, // light intensity, 40 looks nice
       PLANET_POS, // position of the planet
       PLANET_RADIUS, // radius of the planet in meters
       ATMOS_RADIUS, // radius of the atmosphere in meters
       RAY_BETA, // Rayleigh scattering coefficient
       MIE_BETA, // Mie scattering coefficient
       AMBIENT_BETA, // ambient scattering, turned off for now
       MIE_DIR, // Mie preferred scattering direction
       HEIGHT_RAY, // Ra                           yleigh scale height
       HEIGHT_MIE, // Mie scale height
       PRIMARY_STEPS, // steps in the ray direction
       LIGHT_STEPS // steps in the light direction
    );
    

    
    if (raydir.y < 0)
    {
        float3 groundNormal = float3(0, 1, 0);
        float NDotL = dot(groundNormal, L);
        color = float3(0.5, 0.5, 0.5) * NDotL;
    }
    

    return float4(color, 1.0f);
}