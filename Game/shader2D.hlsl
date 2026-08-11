#define GAMMA 2.2f
#define PI 3.14159265359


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


// Vertex shader -------------------------------------------------------

VertexOutput VSMain(VertexInput input)
{
    VertexOutput output;

    output.position = float4(input.position, 0.0, 1.0);
    output.texcoord = input.texcoord;

    return output;
}

// Pixel shader --------------------------------------------------------




// first, lets define some constants to use (planet radius, position, and scattering coefficients)
#define PLANET_POS         float3(0.0, -3389e3, 0.0)
#define PLANET_RADIUS      3389e3
#define ATMOS_RADIUS       3485e3   // ~96km
// scattering coeffs
#define RAY_BETA float3(2.2e-6, 3.5e-6, 4.6e-6) /* rayleigh, affects the color of the sky */
#define MIE_BETA float3(3.2e-5, 2.8e-5, 2.2e-5) /* mie, affects the color of the blob around the sun */
#define AMBIENT_BETA float3(0.0,0.0,0.0) /* ambient, affects the scattering color when there is no lighting from the sun */
#define ABSORPTION_BETA float3(4.2e-5, 2.4e-5, 0.9e-5) /* what color gets absorbed by the atmosphere (Due to things like ozone) */
#define MIE_DIR 0.9 /* mie scattering direction, or how big the blob around the sun is */
// and the heights (how far to go up before the scattering has no effect)
#define HEIGHT_RAY 9e3 /* rayleigh height */
#define HEIGHT_MIE 4e3 /* and mie */
#define HEIGHT_ABSORPTION 17e3 /* at what height the absorption is at it's maximum */
#define ABSORPTION_FALLOFF 5e3 /* how much the absorption decreases the further away it gets from the maximum height */
// and the steps (more looks better, but is slower)
// the primary step has the most effect on looks
#define PRIMARY_STEPS 32 /* primary steps, affects quality the most */
#define LIGHT_STEPS 16 /* light steps, how much steps in the light direction are taken */



float3 calculate_scattering(
    float3 start, // the start of the ray (the camera position)
    float3 dir, // the direction of the ray (the camera vector)
    float max_dist, // the maximum distance the ray can travel (because something is in the way, like an object)
    float3 scene_color, // the color of the scene
    float3 light_dir, // the direction of the light
    float3 light_intensity, // how bright the light is, affects the brightness of the atmosphere
    float3 planet_position, // the position of the planet
    float planet_radius, // the radius of the planet
    float atmo_radius, // the radius of the atmosphere
    float3 beta_ray, // the amount rayleigh scattering scatters the colors (for earth: causes the blue atmosphere)
    float3 beta_mie, // the amount mie scattering scatters colors
    float3 beta_ambient, // the amount of scattering that always occurs, cna help make the back side of the atmosphere a bit brighter
    float g, // the direction mie scatters the light in (like a cone). closer to -1 means more towards a single direction
    float height_ray, // how high do you have to go before there is no rayleigh scattering?
    float height_mie, // the same, but for mie
    int steps_i, // the amount of steps along the 'primary' ray, more looks better but slower
    int steps_l // the amount of steps along the light ray, more looks better but slower
)
{
    // add an offset to the camera position, so that the atmosphere is in the correct position
    start -= planet_position;
    // calculate the start and end position of the ray, as a distance along the ray
    // we do this with a ray sphere intersect
    float a = dot(dir, dir);
    float b = 2.0 * dot(dir, start);
    float c = dot(start, start) - (atmo_radius * atmo_radius);
    float d = (b * b) - 4.0 * a * c;

    // stop early if there is no intersect
    if (d < 0.0)
        return scene_color;

    // calculate the ray length
    float2 ray_length = float2(
        max((-b - sqrt(d)) / (2.0 * a), 0.0),
        min((-b + sqrt(d)) / (2.0 * a), max_dist)
    );

    // if the ray did not hit the atmosphere, return a black color
    if (ray_length.x > ray_length.y)
        return scene_color;
    // prevent the mie glow from appearing if there's an object in front of the camera
    bool allow_mie = max_dist > ray_length.y;
    // make sure the ray is no longer than allowed
    ray_length.y = min(ray_length.y, max_dist);
    ray_length.x = max(ray_length.x, 0.0);
    // get the step size of the ray
    float step_size_i = (ray_length.y - ray_length.x) / float(steps_i);

    // next, set how far we are along the ray, so we can calculate the position of the sample
    // if the camera is outside the atmosphere, the ray should start at the edge of the atmosphere
    // if it's inside, it should start at the position of the camera
    // the min statement makes sure of that
    float ray_pos_i = ray_length.x;

    // these are the values we use to gather all the scattered light
    float3 total_ray = float3(0.0, 0.0, 0.0); // for rayleigh
    float3 total_mie = float3(0.0, 0.0, 0.0); // for mie

    // initialize the optical depth. This is used to calculate how much air was in the ray
    float2 opt_i = float2(0.0, 0.0);

    // also init the scale height, avoids some vec2's later on
    float2 scale_height = float2(height_ray, height_mie);

    // Calculate the Rayleigh and Mie phases.
    // This is the color that will be scattered for this ray
    // mu, mumu and gg are used quite a lot in the calculation, so to speed it up, precalculate them
    float mu = dot(dir, light_dir);
    float mumu = mu * mu;
    float gg = g * g;
    float phase_ray = 3.0 / (50.2654824574 /* (16 * pi) */) * (1.0 + mumu);
    float phase_mie = allow_mie ? 3.0 / (25.1327412287 /* (8 * pi) */) * ((1.0 - gg) * (mumu + 1.0)) / (pow(1.0 + gg - 2.0 * mu * g, 1.5) * (2.0 + gg)) : 0.0;

    // now we need to sample the 'primary' ray. this ray gathers the light that gets scattered onto it
    for (int i = 0; i < steps_i; ++i)
    {

        // calculate where we are along this ray
        float3 pos_i = start + dir * (ray_pos_i + step_size_i * 0.5);

        // and how high we are above the surface
        float height_i = length(pos_i) - planet_radius;

        // now calculate the density of the particles (both for rayleigh and mie)
        float2 density = exp(-height_i / scale_height) * step_size_i;

        // Add these densities to the optical depth, so that we know how many particles are on this ray.
        opt_i += density;

        // Calculate the step size of the light ray.
        // again with a ray sphere intersect
        // a, b, c and d are already defined
        a = dot(light_dir, light_dir);
        b = 2.0 * dot(light_dir, pos_i);
        c = dot(pos_i, pos_i) - (atmo_radius * atmo_radius);
        d = (b * b) - 4.0 * a * c;

        // no early stopping, this one should always be inside the atmosphere
        // calculate the ray length
        float step_size_l = (-b + sqrt(d)) / (2.0 * a * float(steps_l));

        // and the position along this ray
        // this time we are sure the ray is in the atmosphere, so set it to 0
        float ray_pos_l = 0.0;

        // and the optical depth of this ray
        float2 opt_l = float2(0.0, 0.0);

        // now sample the light ray
        // this is similar to what we did before
        for (int l = 0; l < steps_l; ++l)
        {

            // calculate where we are along this ray
            float3 pos_l = pos_i + light_dir * (ray_pos_l + step_size_l * 0.5);

            // the heigth of the position
            float height_l = length(pos_l) - planet_radius;

            // calculate the particle density, and add it
            opt_l += exp(-height_l / scale_height) * step_size_l;

            // and increment where we are along the light ray.
            ray_pos_l += step_size_l;

        }

        // Now we need to calculate the attenuation
        // this is essentially how much light reaches the current sample point due to scattering
        float3 attn = exp(-((beta_mie * (opt_i.y + opt_l.y)) + (beta_ray * (opt_i.x + opt_l.x))));

        // accumulate the scattered light (how much will be scattered towards the camera)
        total_ray += density.x * attn;
        total_mie += density.y * attn;

        // and increment the position on this ray
        ray_pos_i += step_size_i;

    }

    // calculate how much light can pass through the atmosphere
    float3 opacity = exp(-((beta_mie * opt_i.y) + (beta_ray * opt_i.x)));

    // calculate and return the final color
    return (
        phase_ray * beta_ray * total_ray // rayleigh color
        + phase_mie * beta_mie * total_mie // mie
        + opt_i.x * beta_ambient // and ambient
        ) * light_intensity + scene_color * opacity; // now make sure the background is rendered correctly
}

float3 DrawSunDisc(float3 color, float3 raydir, float3 lightDir, float depth)
{
    float3 rayDir = normalize(raydir);
    float3 sunDir = normalize(lightDir);

    // Convert degrees to cos(angle) so we avoid acos
    float sunRadiusRad = radians(0.8);
    float edgeSoftnessRad = radians(0.1);

    float cosInner = cos(sunRadiusRad); // full intensity inside this
    float cosOuter = cos(sunRadiusRad + edgeSoftnessRad); // fades out to 0 here

    // Alignment between view direction and sun direction
    float d = dot(rayDir, sunDir); // 1 = same direction, -1 = opposite

    // Convert [cosOuter, cosInner] range into [0,1] using smoothstep
    float sunMask = smoothstep(cosOuter, cosInner, d);
    
    color += float3(50, 50, 50) * sunMask;
    
    return color;
}

float3 GetRayDir(float2 ndc, float4x4 invView, float4x4 invProj)
{
    ndc.y = -ndc.y;
    
    // Go from NDC to view space (camera at origin)
    float4 viewPos = mul(float4(ndc, 1.0f, 1.0f), invProj);
    viewPos /= viewPos.w;

    // View-space direction from camera
    float3 dirView = normalize(viewPos.xyz);

    // Rotate into world space using invView's rotation (ignore translation)
    float3x3 rotWorld = (float3x3) invView;
    float3 raydir = normalize(mul(dirView, rotWorld));
    
    return raydir;
}

float SampleFogDensity(float3 posWS)
{
    float FogStartHeight = 0.0;
    float FogBaseDensity = 0.001;
    float FogHeightFalloff = 0.2;
    
    float height = posWS.y - FogStartHeight;
    // Positive falloff makes density drop with height
    float density = FogBaseDensity * exp(-height * FogHeightFalloff);
    // Clamp to avoid negatives or crazy high values
    return max(density, 0.0);
}

float PhaseHG(float mu, float g)
{
    float g2 = g * g;
    float denom = 1.0f + g2 - 2.0f * g * mu;
    return (1.0f - g2) / (4.0f * PI * pow(denom, 1.5f));
}

struct FogResult
{
    float3 fogColor;
    float transmittance;
};

FogResult ComputeFog(float3 rayOrigin, float3 rayDir, float maxDist, float3 lightDir, float3 DirLightColor, float3 FogAlbedo)
{
    const int NumSteps = 64; // tune for quality/perf
    float stepSize = maxDist / NumSteps;

    float3 L = 0.0f; // accumulated in-scattered light
    float T = 1.0f; // transmittance from camera to sample

    // Start at center of first segment (can jitter per-pixel/frame to reduce banding)
    float t = stepSize * 0.5f;

    [loop]
    for (int i = 0; i < NumSteps; ++i)
    {
        float3 samplePos = rayOrigin + rayDir * t;

        // Height-based density
        float density = SampleFogDensity(samplePos);
        if (density > 0.0f)
        {
            // Extinction over this segment
            float sigma_t = density; // extinction coefficient
            float extinction = sigma_t * stepSize; // optical depth

            // Numerical safety
            extinction = max(extinction, 0.0f);

            float dT = exp(-extinction); // segment transmittance

            // Lighting

            // In a real impl, you'd check light visibility via shadow map here.
            float lightVisibility = 1.0f;

            // Radiance from directional light at this point
            float3 lightRadiance = DirLightColor * lightVisibility;

            // Scattering coefficient (proportional to density * albedo)
            float3 sigma_s = density * FogAlbedo;

            // Phase function: angle between view direction and light direction
            float mu = dot(normalize(rayDir), normalize(lightDir));
            float phase = PhaseHG(mu, 0.4);

            // In-scattered radiance from this segment
            float3 scatter = sigma_s * lightRadiance * phase * stepSize;

            // Apply current transmittance (how much reaches the camera)
            L += T * scatter;

            // Update transmittance after this segment
            T *= dT;

            // Early exit if almost fully opaque
            if (T < 1e-3f)
            {
                T = 0.0f;
                break;
            }
        }

        t += stepSize;
    }

    FogResult result;
    result.fogColor = L;
    result.transmittance = T;
    return result;
}



float DistributionGGX(float3 N, float3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float nom = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / denom;
}
// ----------------------------------------------------------------------------
float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0);
    float k = (r * r) / 8.0;

    float nom = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return nom / denom;
}
// ----------------------------------------------------------------------------
float GeometrySmith(float3 N, float3 V, float3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}
// ----------------------------------------------------------------------------
float3 fresnelSchlick(float cosTheta, float3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float3 fresnelSchlickRoughness(float cosTheta, float3 F0, float roughness)
{
    return F0 + (max(float3(1.0 - roughness, 1.0 - roughness, 1.0 - roughness), F0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}



Texture2D<float4> albedo : register(t0);
Texture2D<float4> normal : register(t1);
Texture2D<float4> world : register(t2);
Texture2D<float> shadowMap : register(t3);

SamplerState textureSampler : register(s0);

cbuffer data : register(b0)
{
    float3 cameraPosition;
    float timeofday;
    float4x4 invView;
    float4x4 invProj;
    float4x4 lightView;
    float4x4 lightProj;
};


float GetShadow(float3 position)
{
    // Calculate the position from the lights perspective
    float4 lightViewPosition = float4(position, 1.0);
    lightViewPosition = mul(lightViewPosition, lightView);
    lightViewPosition = mul(lightViewPosition, lightProj);
    
    // Normalize the depth
    lightViewPosition.z = lightViewPosition.z / lightViewPosition.w;
    
    // Calculate the texture coordinates for the shadow map
    float2 projectTexCoord;
    projectTexCoord.x = lightViewPosition.x / lightViewPosition.w / 2.0f + 0.5f;
    projectTexCoord.y = -lightViewPosition.y / lightViewPosition.w / 2.0f + 0.5f;
    
    float visibility = 1.0;
    float bias = 0.00001f;
    
    // Check if the texture coords are inside the texture. If not, we are outside of the shadow map
    if ((saturate(projectTexCoord.x) == projectTexCoord.x) && (saturate(projectTexCoord.y) == projectTexCoord.y))
    {
        // Calculate the depth from the position to the light.
        float lightDepthValue = (lightViewPosition.z / lightViewPosition.w);
        
        float3 depthValue = shadowMap.Sample(textureSampler, projectTexCoord);
        if (lightDepthValue > depthValue.r + bias)
        {
            return 0.0;
        }

        //int numSamples = 8;
        //float filterWidth = 0.005;
        //float stepSize = 1.0 - filterWidth / (float) numSamples;
        
        //// Sample the shadow map in offsets. Shadow edges now appear blured
        //for (int i = 0; i < numSamples; i++)
        //{
        //    for (int j = 0; j < numSamples; j++)
        //    {
        //        float3 depthValue = t4.Sample(s1, projectTexCoord + float2(i * stepSize, j * stepSize));
        //        if (lightDepthValue > depthValue.r)
        //        {
        //            visibility -= 1.0 / (float) numSamples / (float) numSamples;
        //        }
        //    }
        //}
    }

    //return 1.0;
    return visibility;
}


float4 PSMain(VertexOutput input) : SV_TARGET
{
    float3 lightDir = float3(cos(timeofday), sin(timeofday), 0);
    float3 lightColor = float3(2.0, 2.0, 2.0);

    float3 tex = albedo.Sample(textureSampler, input.texcoord).xyz;
    float3 norm = normal.Sample(textureSampler, input.texcoord).xyz;
    float3 worldpos = world.Sample(textureSampler, input.texcoord).xyz;
        
    float roughness = normal.Sample(textureSampler, input.texcoord).w;
    float metallic = world.Sample(textureSampler, input.texcoord).w;
    
    
    float3 L = normalize(-lightDir);
    
    float3 raydir = GetRayDir(input.texcoord * 2.0f - 1.0f, invView, invProj);

    float3 groundNormal = float3(0, 0.05, 0);
    float NDotL = dot(groundNormal, -lightDir);

    float3 N = norm;
    float3 V = normalize(cameraPosition - worldpos);
    float3 R = reflect(-V, N);
    
    // calculate reflectance at normal incidence; if dia-electric (like plastic) use F0 
    // of 0.04 and if it's a metal, use the albedo color as F0 (metallic workflow)    
    float3 F0 = float3(0.04, 0.04, 0.04);
    F0 = lerp(F0, tex.xyz, metallic);

    // reflectance equation
    float3 Lo = float3(0, 0, 0);
    
    {
        float3 L = normalize(-lightDir);
        float3 H = normalize(V + L);

        float attenuation = 1.0;
        
        float3 radiance = lightColor * attenuation * GetShadow(worldpos);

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
    
    //float3 irradiance = cube.Sample(s1, N).rgb;
    float3 irradiance = float3(0.05, 0.05, 0.05) * NDotL;
    float3 diffuse = irradiance * tex.xyz;
    
    // sample both the pre-filter map and the BRDF lut and combine them together as per the Split-Sum approximation to get the IBL specular part.
    //const float MAX_REFLECTION_LOD = 4.0;
    //float3 prefilteredColor = textureLod(prefilterMap, R, roughness * MAX_REFLECTION_LOD).rgb;
    //float2 brdf = texture(brdfLUT, vec2(max(dot(N, V), 0.0), roughness)).rg;
    //float3 specular = prefilteredColor * (F * brdf.x + brdf.y);

    float3 ambient = (kD * diffuse);
    float3 color = ambient + Lo;

    
    
    
    float dist = distance(cameraPosition, worldpos);
    
    if (worldpos.x == 0.0 && worldpos.y == 0.0 && worldpos.z == 0.0)
    {
        dist = 1000000000.0;
        
        color = DrawSunDisc(diffuse, raydir, L, dist);
    }
    

    
    
    color = calculate_scattering(
        cameraPosition, // the position of the camera
        raydir, // the camera vector (ray direction of this pixel)
        dist, // max dist, essentially the scene depth
        color, // scene color, the color of the current pixel being rendered
        L, // light direction
        float3(40.0, 40.0, 40.0), // light intensity, 40 looks nice
        PLANET_POS, // position of the planet
        PLANET_RADIUS, // radius of the planet in meters
        ATMOS_RADIUS, // radius of the atmosphere in meters
        RAY_BETA, // Rayleigh scattering coefficient
        MIE_BETA, // Mie scattering coefficient
        AMBIENT_BETA, // ambient scattering, turned off for now
        MIE_DIR, // Mie preferred scattering direction
        HEIGHT_RAY, // Rayleigh scale height
        HEIGHT_MIE, // Mie scale height
        PRIMARY_STEPS, // steps in the ray direction
        LIGHT_STEPS // steps in the light direction
    );
    
        
    
    //FogResult fog = ComputeFog(cameraPosition, raydir, min(1000, dist), L, float3(100, 100, 100), float3(0.678, 0.333, 0.224));

    //// Combine:
    //// scene attenuated by fog transmittance + in-scattered fog light
    //color = color * fog.transmittance + fog.fogColor;

    
    color *= exp2(2.0);

    //HDR tonemapping
    color = color / (color + float3(1, 1, 1));
    // gamma correct
    color = pow(color, float3(1.0 / 2.2, 1.0 / 2.2, 1.0 / 2.2));

    return float4(color, 1.0f);
}