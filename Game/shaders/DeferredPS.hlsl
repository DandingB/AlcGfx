#include "AtmosphericScattering.hlsli"
#include "SSR.hlsli"
#include "SH.hlsli"
#include "PBR.hlsli"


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

    return raydir;
}





Texture2D<float4> albedo : register(t0);
Texture2D<float4> normal : register(t1);
Texture2D<float4> world : register(t2);
Texture2D<float> shadowMap : register(t3);
TextureCube<float4> cubeTexture : register(t4);
TextureCube<float4> cubeTextureIrr : register(t5);
Texture2D<float> depth : register(t6);
Texture2D<float4> brdfLUT : register(t7);

StructuredBuffer<SHCoefficients> shCoefficients : register(t8);


SamplerState textureSampler : register(s0);
SamplerComparisonState ShadowSampler : register(s1);

cbuffer data : register(b0)
{
    float4 cameraPosition;
    float4 lightDirection;
    float4x4 view;
    float4x4 proj;
    float4x4 invView;
    float4x4 invProj;
    float4x4 lightView;
    float4x4 lightProj;
    float4 exposure;
};



static const float2 PoissonDisk[16] =
{
    float2(-0.942, -0.399),
    float2(0.945, -0.769),
    float2(-0.094, -0.929),
    float2(0.345, 0.294),
    float2(-0.915, 0.457),
    float2(-0.815, -0.879),
    float2(-0.382, 0.276),
    float2(0.974, 0.756),
    float2(0.443, -0.975),
    float2(0.537, -0.473),
    float2(-0.264, -0.419),
    float2(0.792, 0.191),
    float2(-0.106, 0.851),
    float2(-0.295, 0.879),
    float2(0.776, -0.615),
    float2(0.396, 0.068)
};


float PCSS(
    float2 uv,
    float receiverDepth,
    float2 texelSize)
{
    const float blockerSearchRadius = 32;
    const float lightRadius = 2800.0f;
    const float maxFilterRadius = 128.0f;


    // --------------------------------------------------
    // 1. Blocker search
    // --------------------------------------------------

    float blockerCount = 0.0f;
    float blockerDepth = 0.0f;

    const int BLOCKER_SAMPLES = 16;

    for (int i = 0; i < BLOCKER_SAMPLES; ++i)
    {
        float2 offset =
            PoissonDisk[i] *
            blockerSearchRadius *
            texelSize;

        float depth = shadowMap.SampleLevel(
            textureSampler,
            uv + offset,
            0
        );

        if (depth < receiverDepth)
        {
            blockerDepth += depth;
            blockerCount += 1.0f;
        }
    }

    // No blockers -> completely lit
    if (blockerCount == 0.0f)
        return 1.0f;

    blockerDepth /= blockerCount;

    // --------------------------------------------------
    // 2. Penumbra estimation
    // --------------------------------------------------

    float penumbra =
        (receiverDepth - blockerDepth)
        / blockerDepth
        * lightRadius;

    penumbra = clamp(
        penumbra,
        1.0f,
        maxFilterRadius
    );

    // --------------------------------------------------
    // 3. Variable-radius PCF
    // --------------------------------------------------

    float goldenAngle = 2.39996323;
 
    float visibility = 0.0f;

    const int FILTER_SAMPLES = 32;
    
    for (int i = 0; i < FILTER_SAMPLES; ++i)
    {
        float r = sqrt((i + 0.5f) / FILTER_SAMPLES);
        float a = i * goldenAngle;
        float2 p = float2(cos(a), sin(a)) * r;
        
        float2 offset =
            p *
            penumbra *
            texelSize;

        visibility += shadowMap.SampleCmpLevelZero(
            ShadowSampler,
            uv + offset,
            receiverDepth
        );
    }

    return visibility / FILTER_SAMPLES;
}


float GetShadow(float3 position, float3 N, float3 L, float4x4 lightView, float4x4 lightProj, Texture2D<float> shadowmap, SamplerState textureSampler, SamplerComparisonState cmpSampler)
{
    uint width, height;
    shadowmap.GetDimensions(width, height);
    
    float2 texelSize = 1.0f / float2(width, height);

    // Calculate the position from the lights perspective
    float4 lightViewPosition = float4(position, 1.0);
    lightViewPosition = mul(lightView, lightViewPosition);
    lightViewPosition = mul(lightProj, lightViewPosition);
    
    // Normalize the depth
    lightViewPosition.z = lightViewPosition.z / lightViewPosition.w;
    
    // Calculate the texture coordinates for the shadow map
    float2 projectTexCoord;
    projectTexCoord.x = lightViewPosition.x / lightViewPosition.w / 2.0f + 0.5f;
    projectTexCoord.y = -lightViewPosition.y / lightViewPosition.w / 2.0f + 0.5f;
    
    float ndotl = max(dot(N, L), 0.0);
    
    float visibility = 0.0;
    float bias = 0.00001f;
    
    //float minBias = 0.0000001f;
    //float maxBias = 0.00025f;

    //float bias = max(minBias * (1.0 - ndotl), maxBias * (1.0 - ndotl));

    
    // Check if the texture coords are inside the texture. If not, we are outside of the shadow map
    if ((saturate(projectTexCoord.x) == projectTexCoord.x) && (saturate(projectTexCoord.y) == projectTexCoord.y))
    {
        // Calculate the depth from the position to the light.
        float lightDepthValue = lightViewPosition.z;
        
        float shadow = PCSS(
            projectTexCoord,
            lightDepthValue - bias,
            texelSize
        );
        
        return shadow;
       

        //float ran = random(projectTexCoord * timeofday);
        
        //float depthValue = shadowmap.Sample(textureSampler, projectTexCoord);
        //if (lightDepthValue > depthValue.r + bias)
        //{
        //    return 0.0;
        //}
        
        //float depthValue = shadowmap.SampleLevel(textureSampler, projectTexCoord, 0);
        
        //float distance = lightDepthValue - depthValue;

        //int numSamples = 8;
        //float filterWidth = 0.005;
        //float stepSize = 1.0 - filterWidth / (float) numSamples;
        
        // Sample the shadow map in offsets. Shadow edges now appear blured
        //for (int y = -1; y <= 2; ++y)
        //{
        //    for (int x = -1; x <= 2; ++x)
        //    {
        //        float2 offset = float2(x, y) * texelSize * distance * 10;
                
        //        visibility += shadowmap.SampleCmpLevelZero(
        //            cmpSampler,
        //            projectTexCoord + offset,
        //            lightDepthValue - bias
        //        );
        //    }
        //}
        

        
        //for (int i = 0; i < numSamples; i++)
        //{
        //    for (int j = 0; j < numSamples; j++)
        //    {
        //        float3 depthValue = shadowmap.Sample(textureSampler, projectTexCoord + float2(i * stepSize, j * stepSize));
        //        if (lightDepthValue > depthValue.r + bias)
        //        {
        //            visibility -= 1.0 / (float) numSamples / (float) numSamples;
        //        }
        //    }
        //}
    }
    else
    {
        return 1.0f;
    }

    //return 1.0;
    return visibility / 16.0;
}


float4 PSMain(VertexOutput input) : SV_TARGET
{
    float3 tex       = albedo.Sample(textureSampler, input.texcoord).xyz;
    float3 norm      = normal.Sample(textureSampler, input.texcoord).xyz;
    float3 worldpos  = world.Sample(textureSampler, input.texcoord).xyz;      
    float  roughness = clamp(normal.Sample(textureSampler, input.texcoord).w, 0.01, 0.99);
    float  metallic  = world.Sample(textureSampler, input.texcoord).w;  
    
    float3 raydir = GetRayDir(input.texcoord * 2.0f - 1.0f, invView, invProj);

    float3 lightDir = lightDirection.xyz;
    float3 lightColor = float3(1.0, 1.0, 1.0) * 100.0;
    
    float3 L = normalize(-lightDir);

    float3 N = norm;
    float3 V = normalize(cameraPosition.xyz - worldpos);
    float3 R = reflect(-V, N);
        
    // calculate reflectance at normal incidence; if dia-electric (like plastic) use F0 
    // of 0.04 and if it's a metal, use the albedo color as F0 (metallic workflow)    
    float3 F0 = float3(1, 1, 1) * exposure.y;
    F0 = lerp(F0, tex.xyz, metallic);

    // reflectance equation
    float3 Lo = float3(0, 0, 0);
    
    {
        float3 L = normalize(-lightDir);
        float3 H = normalize(V + L);

        float3 receivedLight = calculate_light_attenuation(
            worldpos,
            L,
            lightColor,
            PLANET_POS,
            PLANET_RADIUS,
            ATMOS_RADIUS,
            RAY_BETA,
            MIE_BETA,
            HEIGHT_RAY,
            HEIGHT_MIE,
            PRIMARY_STEPS
        );   

        float3 radiance = receivedLight * GetShadow(worldpos, N, L, lightView, lightProj, shadowMap, textureSampler, ShadowSampler);

        // Cook-Torrance BRDF
        float NDF = DistributionGGX(N, H, roughness);
        float G = GeometrySmith(N, V, L, roughness);
        float3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
           
        float3 numerator = NDF * G * F;
        float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001; // + 0.0001 to prevent divide by zero
        float3 specular = numerator / denominator;
        
        // kS is equal to Fresnel
        float3 kS = F;
        // for energy conservation, the diffuse and specular light can't
        // be above 1.0 (unless the surface emits light); to preserve this
        // relationship the diffuse component (kD) should equal 1.0 - kS.
        float3 kD = float3(1, 1, 1) - kS;
        // multiply kD by the inverse metalness such that only non-metals 
        // have diffuse lighting, or a linear blend if partly metal (pure metals
        // have no diffuse light).
        kD *= 1.0 - metallic;

        // scale light by NdotL
        float NdotL = max(dot(N, L), 0.0);

        // add to outgoing radiance Lo
        Lo += (kD * tex.xyz / PI + specular) * radiance * NdotL; // note that we already multiplied the BRDF by the Fresnel (kS) so we won't multiply by kS again
    }
    
    
    // ambient lighting (we now use IBL as the ambient term)
    float3 F = fresnelSchlickRoughness(max(dot(N, V), 0.0), F0, roughness);
    
    float3 kS = F;
    float3 kD = 1.0 - kS;
    kD *= 1.0 - metallic;
    
    //SHCoefficients grace = shCoefficients[0];
    //float3 irradiance = calcIrradiance(grace, N) * NDotL;
    
    float3 irradiance = cubeTextureIrr.Sample(textureSampler, N).rgb;
    float3 diffuse = irradiance * tex.xyz;
    
    // sample both the pre-filter map and the BRDF lut and combine them together as per the Split-Sum approximation to get the IBL specular part.
    const float MAX_REFLECTION_LOD = 6.0;
    float3 prefilteredColor = cubeTexture.SampleLevel(textureSampler, R, roughness * MAX_REFLECTION_LOD).rgb;
    
    //float3 reflection = 
    //    SSR(input.texcoord, prefilteredColor, cameraPosition.xyz, 
    //        view, proj, world, normal, depth, albedo, textureSampler).rgb;

    float2 envBRDF = brdfLUT.Sample(textureSampler, float2(max(dot(N, V), 0.0), 1.0 - roughness)).rg;
    float3 specular = prefilteredColor * (F * envBRDF.x + envBRDF.y);
    float3 ambient = (kD * diffuse + specular);
    float3 color = ambient + Lo;
    
    
    
    //float3 finalSubsurface;

    //float3 subColor = float3(0.0f, 0.3f, 0.4f);

    //float distortion = 0.6f;
    //float power = 0.9f;
    //float scale = 0.6;
    //float attenuation = 1.9;
    //float subAmbient = 0.3;

    //float thickness = 0.5;

    //float3 H = normalize(L + N * distortion);
    //float VdotH = pow(saturate(dot(V, -H)), power) * scale;
    //float3 I = attenuation * (VdotH + subAmbient) * thickness;


    //finalSubsurface = subColor * I;
    //finalSubsurface = pow(finalSubsurface, 2.2);

    //color = color + finalSubsurface;
    
    
    float dist = distance(cameraPosition.xyz, worldpos);
    
    if (worldpos.x == 0.0 && worldpos.y == 0.0 && worldpos.z == 0.0)
    {
        dist = 1000000000.0;
        color = DrawSunDisc(diffuse, raydir, L, dist);
    }
    
    color = calculate_scattering(
       cameraPosition.xyz, // the position of the camera
       raydir, // the camera vector (ray direction of this pixel)
       dist, // max dist, essentially the scene depth
       color, // scene color, the color of the current pixel being rendered
       L, // light direction
       lightColor, // light intensity, 40 looks nice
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

    //color = cubeTexture.SampleLevel(textureSampler, raydir, 0.0).rgb;

    
    //// R10G10B10A2
    //color *= exp2(exposure.x);
    //color = color / (color + 1.0);
    //color *= 1000.0;
    //color = LinearToPQ(color);
    //return float4(color, 1.0);
    
    color *= exp2(exposure.x);
    color = color / (color + 1.0);
    color = pow(color, float3(1.0 / 2.2, 1.0 / 2.2, 1.0 / 2.2));
    return float4(color, 1.0f);
}