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
Texture2D<float4> subsurface : register(t3);
Texture2DArray<float> shadowMap : register(t4);
TextureCube<float4> cubeTexture : register(t5);
TextureCube<float4> cubeTextureIrr : register(t6);
Texture2D<float> depth : register(t7);
Texture2D<float4> brdfLUT : register(t8);

StructuredBuffer<SHCoefficients> shCoefficients : register(t9);
Texture2D<float4> giTexture : register(t10); // Half resolution, rgb: bounced light, a: sky visibility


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
    float4x4 lightView[3];
    float4x4 lightProj[3];
    float4 exposure;
    float4 ss;
    float4 giParams; // x: enabled, y: bounce intensity, z: specular occlusion, w: unused
};

struct PSOutput
{
    float4 color : SV_Target0;
    float4 radiance : SV_Target1; // Diffuse surface radiance, read by next frame's GI trace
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


float PCSS(float2 uv, float receiverDepth, float2 texelSize, Texture2DArray<float> shadowmap, uint slice)
{
    const float blockerSearchRadius = 32;
    const float lightRadius = 50.0f;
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

        float depth = shadowmap.SampleLevel(
            textureSampler,
            float3(uv + offset, slice),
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

        visibility += shadowmap.SampleCmpLevelZero(
            ShadowSampler,
            float3(uv + offset, slice),
            receiverDepth
        );
    }

    return visibility / FILTER_SAMPLES;
}

float3 ACESFilm(float3 x)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;

    return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}

float3 ProjectCoord(float3 position, float4x4 view, float4x4 proj)
{
    // Calculate the position from the lights perspective
    float4 lightViewPosition = float4(position, 1.0);
    lightViewPosition = mul(view, lightViewPosition);
    lightViewPosition = mul(proj, lightViewPosition);
    
    // Normalize the depth
    lightViewPosition.z = lightViewPosition.z / lightViewPosition.w;
    
    // Calculate the texture coordinates for the shadow map
    float2 projectTexCoord;
    projectTexCoord.x = lightViewPosition.x / lightViewPosition.w / 2.0f + 0.5f;
    projectTexCoord.y = -lightViewPosition.y / lightViewPosition.w / 2.0f + 0.5f;
    
    return float3(projectTexCoord.xy, lightViewPosition.z);
    
}

float GetShadow(float3 position, float3 N, float3 L, float4x4 lightView[3], float4x4 lightProj[3], Texture2DArray<float> shadowmap, SamplerState textureSampler, SamplerComparisonState cmpSampler)
{
    //float cascadeWidth = 2.0 / lightProj[0][0];
    //float cascadeHeight = 2.0 / lightProj[1][1];
    
    uint width, height, size, mipLevels;
    shadowmap.GetDimensions(0, width, height, size, mipLevels);
    
    float2 texelSize = 1.0f / float2(width, height);
    
    //float2 worldTexelSize =
    //float2(cascadeWidth / width,
    //       cascadeHeight / height);

    
    
    float ndotl = max(dot(N, L), 0.0);
    
    float visibility = 0.0;
    float bias = 0.0005f;
    float bias1 = 0.001f;
    
    //float minBias = 0.0000001f;
    //float maxBias = 0.00025f;

    //float bias = max(minBias * (1.0 - ndotl), maxBias * (1.0 - ndotl));

    float3 projectTexCoord1 = ProjectCoord(position, lightView[0], lightProj[0]);
    float3 projectTexCoord2 = ProjectCoord(position, lightView[1], lightProj[1]);
    float3 projectTexCoord3 = ProjectCoord(position, lightView[2], lightProj[2]);
    
    // Check if the texture coords are inside the texture. If not, we are outside of the shadow map
    if ((saturate(projectTexCoord1.x) == projectTexCoord1.x) && (saturate(projectTexCoord1.y) == projectTexCoord1.y))
    {

        // Calculate the depth from the position to the light.
        float lightDepthValue = projectTexCoord1.z;
        
        return PCSS(
            projectTexCoord1.xy,
            lightDepthValue - bias,
            texelSize,
            shadowMap,
            0
        );
       
        //return shadowmap.SampleCmpLevelZero(
        //            cmpSampler,
        //            float3(projectTexCoord1.xy, 0),
        //            lightDepthValue - bias
        //        );
    }
    else
    {
        if ((saturate(projectTexCoord2.x) == projectTexCoord2.x) && (saturate(projectTexCoord2.y) == projectTexCoord2.y))
        {
        // Calculate the depth from the position to the light.
            float lightDepthValue = projectTexCoord2.z;
            
            return PCSS(
                projectTexCoord2.xy,
                lightDepthValue - bias,
                texelSize,
                shadowmap,
                1
            );
       
            //return shadowmap.SampleCmpLevelZero(
            //        cmpSampler,
            //        float3(projectTexCoord2.xy, 1),
            //        lightDepthValue - bias1
            //    );
        }
        else
        {
            if ((saturate(projectTexCoord3.x) == projectTexCoord3.x) && (saturate(projectTexCoord3.y) == projectTexCoord3.y))
            {
                float lightDepthValue = projectTexCoord3.z;
            
                return PCSS(
                    projectTexCoord3.xy,
                    lightDepthValue - bias,
                    texelSize,
                    shadowmap,
                    2
                );
                
                       
                //return shadowmap.SampleCmpLevelZero(
                //    cmpSampler,
                //    float3(projectTexCoord3.xy, 2),
                //    lightDepthValue - bias1
                //);
            }
            else
            {
                return 1.0;
            }
        }
    }

    //return 1.0;
    return 1.0;
}

// Depth and normal aware upsample of the half resolution GI buffer.
float4 SampleGI(float2 fragCoord, float3 P, float3 N)
{
    uint width, height;
    giTexture.GetDimensions(width, height);
    int2 maxTexel = int2(width, height) - 1;

    // GI texel p is centered on full resolution pixel 2p
    float2 giPos = (fragCoord - 0.5) * 0.5;
    int2 base = int2(floor(giPos));
    float2 f = giPos - float2(base);

    float planeScale = 1.0 / (0.05 + 0.01 * distance(cameraPosition.xyz, P));

    float4 sum = float4(0.0, 0.0, 0.0, 0.0);
    float weightSum = 0.0;

    [unroll]
    for (int i = 0; i < 4; ++i)
    {
        int2 offset = int2(i & 1, i >> 1);
        int2 texel = clamp(base + offset, int2(0, 0), maxTexel);

        float3 Pt = world.Load(int3(texel * 2, 0)).xyz;
        float3 Nt = normal.Load(int3(texel * 2, 0)).xyz;

        float bilinear = (offset.x ? f.x : 1.0 - f.x) * (offset.y ? f.y : 1.0 - f.y);
        float w = (bilinear + 1e-3) * pow(saturate(dot(N, Nt)), 8.0) * exp(-abs(dot(N, Pt - P)) * planeScale);

        sum += giTexture.Load(int3(texel, 0)) * w;
        weightSum += w;
    }

    if (weightSum < 1e-4)
        return giTexture.Load(int3(clamp(int2(round(giPos)), int2(0, 0), maxTexel), 0));

    return sum / weightSum;
}


PSOutput PSMain(VertexOutput input)
{
    float3 tex       = albedo.Sample(textureSampler, input.texcoord).xyz;
    float3 norm      = normal.Sample(textureSampler, input.texcoord).xyz;
    float3 worldpos  = world.Sample(textureSampler, input.texcoord).xyz;      
    float  roughness = clamp(normal.Sample(textureSampler, input.texcoord).w, 0.01, 0.99);
    float  metallic = world.Sample(textureSampler, input.texcoord).w;
    float4 subsurfaceBuffer = subsurface.Sample(textureSampler, input.texcoord);

    
    float3 raydir = GetRayDir(input.texcoord * 2.0f - 1.0f, invView, invProj);

    float3 lightDir = lightDirection.xyz;
    float3 lightColor = float3(1.0, 1.0, 1.0) * 100.0;
    

    float3 N = norm;
    float3 V = normalize(cameraPosition.xyz - worldpos);
    float3 R = reflect(-V, N);
    
    float3 L = normalize(-lightDir);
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

        
    // calculate reflectance at normal incidence; if dia-electric (like plastic) use F0 
    // of 0.04 and if it's a metal, use the albedo color as F0 (metallic workflow)    
    float3 F0 = float3(1, 1, 1) * exposure.y;
    F0 = lerp(F0, tex.xyz, metallic);

    // reflectance equation
    float3 Lo = float3(0, 0, 0);
    float3 directDiffuse = float3(0, 0, 0);

    {
        float3 L = normalize(-lightDir);
        float3 H = normalize(V + L);



        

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
        directDiffuse = kD * tex.xyz / PI * radiance * NdotL;
    }
    
    
    // ambient lighting (we now use IBL as the ambient term)
    float3 F = fresnelSchlickRoughness(max(dot(N, V), 0.0), F0, roughness);
    
    float3 kS = F;
    float3 kD = 1.0 - kS;
    kD *= 1.0 - metallic;
    
    //SHCoefficients grace = shCoefficients[0];
    //float3 irradiance = calcIrradiance(grace, N) * NDotL;
    
    float3 irradiance = cubeTextureIrr.Sample(textureSampler, N).rgb;
    float3 indirectDiffuse = irradiance;
    float specularOcclusion = 1.0;

    if (giParams.x > 0.5)
    {
        // Screen space rays that hit geometry return its bounced light, rays that escape see the sky.
        float4 gi = SampleGI(input.position.xy, worldpos, N);
        indirectDiffuse = gi.rgb * giParams.y + gi.a * irradiance;

        // Specular occlusion from the sky visibility (Lagarde & de Rousiers 2014)
        float NdotV = max(dot(N, V), 0.0);
        float so = saturate(pow(NdotV + gi.a, exp2(-16.0 * roughness - 1.0)) - 1.0 + gi.a);
        specularOcclusion = lerp(1.0, so, giParams.z);
    }

    float3 diffuse = indirectDiffuse * tex.xyz;
    
    // sample both the pre-filter map and the BRDF lut and combine them together as per the Split-Sum approximation to get the IBL specular part.
    const float MAX_REFLECTION_LOD = 6.0;
    float3 prefilteredColor = cubeTexture.SampleLevel(textureSampler, R, roughness * MAX_REFLECTION_LOD).rgb;
    
    //float3 reflection = 
    //    SSR(input.texcoord, prefilteredColor, cameraPosition.xyz, 
    //        view, proj, world, normal, depth, albedo, textureSampler).rgb;

    float2 envBRDF = brdfLUT.Sample(textureSampler, float2(max(dot(N, V), 0.0), 1.0 - roughness)).rg;
    float3 specular = prefilteredColor * (F * envBRDF.x + envBRDF.y) * specularOcclusion;
    float3 ambient = (kD * diffuse + specular);
    float3 color = ambient + Lo;
    
    
    
    
    float3 finalSubsurface;

    float3 subColor = subsurfaceBuffer.xyz;

    float distortion = 0.6f;
    float power = 0.9f;
    float scale = ss.y;
    float attenuation = length(radiance + indirectDiffuse * ss.x);
    float subAmbient = ss.z;

    float thickness = ss.w;

    float3 H = normalize(L + N * distortion);
    float VdotH = pow(saturate(dot(V, -H)), power) * scale;
    float3 I = attenuation * (VdotH + subAmbient) * thickness;


    finalSubsurface = subColor * I;
    finalSubsurface = pow(finalSubsurface, 2.2);

    color = color + finalSubsurface * subsurfaceBuffer.w;

    // View independent light leaving the surface, bounced by next frame's GI
    float3 surfaceRadiance = directDiffuse + kD * diffuse + finalSubsurface * subsurfaceBuffer.w;





    float dist = distance(cameraPosition.xyz, worldpos);

    if (worldpos.x == 0.0 && worldpos.y == 0.0 && worldpos.z == 0.0)
    {
        dist = 1000000000.0;
        color = DrawSunDisc(diffuse, raydir, L, dist);
        surfaceRadiance = float3(0, 0, 0);
    }
    
    color = calculate_scattering(
       cameraPosition.xyz, // the position of the camera
       raydir, // the camera vector (ray direction of this pixel)
       dist, // max dist, essentially the scene depth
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
    
    //color *= exp2(exposure.x);
    //color = ACESFilm(color);
    //color = pow(color, 1.0 / 2.2);

    PSOutput output;
    output.color = float4(color, 1.0f);
    output.radiance = float4(surfaceRadiance, 1.0f);
    return output;
}