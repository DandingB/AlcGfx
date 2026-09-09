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

    //output.position = float4(input.position, 0.0, 1.0);
    //output.texcoord = input.texcoord;
    
    output.position = float4(pos[vertexID], 0.0, 1.0);
    output.texcoord = uv[vertexID];


    return output;
}

// Pixel shader --------------------------------------------------------




// first, lets define some constants to use (planet radius, position, and scattering coefficients)
#define PLANET_POS         float3(0.0, -3389e3, 0.0)
#define PLANET_RADIUS      3389e3
#define ATMOS_RADIUS       3485e3   // ~96km
// scattering coeffs
#define RAY_BETA float3(5.5e-6, 13.0e-6, 22.4e-6) /* rayleigh, affects the color of the sky */
#define MIE_BETA float3(21e-6,21e-6,21e-6) /* mie, affects the color of the blob around the sun */
#define AMBIENT_BETA float3(0.0,0.0,0.0) /* ambient, affects the scattering color when there is no lighting from the sun */
#define ABSORPTION_BETA float3(2.04e-5, 4.97e-5, 1.95e-6) /* what color gets absorbed by the atmosphere (Due to things like ozone) */
#define MIE_DIR 0.7 /* mie scattering direction, or how big the blob around the sun is */
// and the heights (how far to go up before the scattering has no effect)
#define HEIGHT_RAY 8e3 /* rayleigh height */
#define HEIGHT_MIE 1.2e3 /* and mie */
#define HEIGHT_ABSORPTION 30e3 /* at what height the absorption is at it's maximum */
#define ABSORPTION_FALLOFF 4e3 /* how much the absorption decreases the further away it gets from the maximum height */
// and the steps (more looks better, but is slower)
// the primary step has the most effect on looks
#define PRIMARY_STEPS 16 /* primary steps, affects quality the most */
#define LIGHT_STEPS 8 /* light steps, how much steps in the light direction are taken */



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

float3 calculate_light_attenuation(
    float3 position, // world-space position where we want the received light
    float3 lightDir, // direction from position towards the sun
    float3 sunLight, // incoming sunlight color/intensity
    float3 planet_position, // center of the planet
    float planet_radius, // planet radius
    float atmo_radius, // atmosphere radius
    float3 beta_ray, // Rayleigh extinction coefficient
    float3 beta_mie, // Mie extinction coefficient
    float height_ray, // Rayleigh scale height
    float height_mie, // Mie scale height
    int steps // number of samples along the light ray
)
{
    // Move into planet-local coordinates.
    position -= planet_position;

    // Normalize for safety.
    lightDir = normalize(lightDir);

    // ------------------------------------------------------------------
    // If the point is below the planet surface, there is no sunlight.
    // ------------------------------------------------------------------
    float positionHeight = length(position);

    if (positionHeight < planet_radius)
        return float3(0.0, 0.0, 0.0);

    // ------------------------------------------------------------------
    // Find where the sunlight ray exits the atmosphere.
    //
    // We start at "position" and travel in lightDir.
    // ------------------------------------------------------------------
    float a = dot(lightDir, lightDir);
    float b = 2.0 * dot(lightDir, position);
    float c = dot(position, position) - atmo_radius * atmo_radius;

    float discriminant = b * b - 4.0 * a * c;

    if (discriminant < 0.0)
        return float3(0.0, 0.0, 0.0);

    float sqrtD = sqrt(discriminant);

    float t0 = (-b - sqrtD) / (2.0 * a);
    float t1 = (-b + sqrtD) / (2.0 * a);

    // We want the forward intersection.
    float rayLength = t1;

    if (rayLength <= 0.0)
        return float3(0.0, 0.0, 0.0);

    // ------------------------------------------------------------------
    // Check whether the planet itself blocks the sunlight.
    //
    // If the light ray intersects the planet before leaving the
    // atmosphere, this point is in the planet's shadow.
    // ------------------------------------------------------------------
    c = dot(position, position) - planet_radius * planet_radius;

    discriminant = b * b - 4.0 * a * c;

    if (discriminant >= 0.0)
    {
        sqrtD = sqrt(discriminant);

        float planetT0 = (-b - sqrtD) / (2.0 * a);
        float planetT1 = (-b + sqrtD) / (2.0 * a);

        // Any positive intersection means the planet is between
        // this point and the sun.
        if (planetT1 > 0.0)
        {
            // If the nearest planet intersection is in front of us,
            // the sunlight is blocked.
            if (planetT0 > 0.0)
                return float3(0.0, 0.0, 0.0);
        }
    }

    // ------------------------------------------------------------------
    // Integrate atmospheric density along the sunlight ray.
    // ------------------------------------------------------------------

    float stepSize = rayLength / float(steps);

    float opticalDepthRay = 0.0;
    float opticalDepthMie = 0.0;

    for (int i = 0; i < steps; ++i)
    {
        // Midpoint sampling.
        float t = (float(i) + 0.5) * stepSize;

        float3 samplePos = position + lightDir * t;

        float height = length(samplePos) - planet_radius;

        // Outside atmosphere / numerical safety.
        if (height < 0.0)
            continue;

        // Exponential density falloff.
        float densityRay = exp(-height / height_ray);
        float densityMie = exp(-height / height_mie);

        opticalDepthRay += densityRay * stepSize;
        opticalDepthMie += densityMie * stepSize;
    }

    // ------------------------------------------------------------------
    // Beer-Lambert attenuation.
    //
    // Rayleigh is wavelength-dependent, so a long path preferentially
    // removes blue light.
    // ------------------------------------------------------------------

    float3 opticalDepth =
        beta_ray * opticalDepthRay +
        beta_mie * opticalDepthMie;

    float3 transmittance = exp(-opticalDepth);

    // ------------------------------------------------------------------
    // Return the light that actually reaches this position.
    // ------------------------------------------------------------------

    return sunLight * transmittance;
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
    
    color += float3(40.0, 40.0, 40.0) * sunMask;
    
    return color;
}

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

struct SHCoefficients
{
    float4 l00, l1m1, l10, l11, l2m2, l2m1, l20, l21, l22;
};

float3 calcIrradiance(SHCoefficients sh, float3 nor)
{
    const SHCoefficients c = sh;
    const float c1 = 0.429043;
    const float c2 = 0.511664;
    const float c3 = 0.743125;
    const float c4 = 0.886227;
    const float c5 = 0.247708;
    return (float3)
    (
        c1 * c.l22 * (nor.x * nor.x - nor.y * nor.y) +
        c3 * c.l20 * nor.z * nor.z +
        c4 * c.l00 -
        c5 * c.l20 +
        2.0 * c1 * c.l2m2 * nor.x * nor.y +
        2.0 * c1 * c.l21 * nor.x * nor.z +
        2.0 * c1 * c.l2m1 * nor.y * nor.z +
        2.0 * c2 * c.l11 * nor.x +
        2.0 * c2 * c.l1m1 * nor.y +
        2.0 * c2 * c.l10 * nor.z
    );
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

float random(float2 seed)
{
    float dot_product = dot(seed, float2(12.9898, 78.233));
    return frac(sin(dot_product) * 43758.5453);
}

Texture2D<float4> albedo : register(t0);
Texture2D<float4> normal : register(t1);
Texture2D<float4> world : register(t2);
Texture2D<float> shadowMap : register(t3);
TextureCube<float4> cubeTexture : register(t4);
TextureCube<float4> cubeTextureIrr : register(t5);
Texture2D<float> depth : register(t6);
Texture2D<float4> brdfLUT : register(t7);

SamplerState textureSampler : register(s0);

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


StructuredBuffer<SHCoefficients> shCoefficients : register(t8);

//cbuffer h : register(b1)
//{
//    SHCoefficients coef;
//};



float GetShadow(float3 position, float3 N, float3 L)
{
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
    
    float visibility = 1.0;
    //float bias = 0.00001f;
    
    float minBias = 0.0000001f;
    float maxBias = 0.00025f;

    float bias = max(minBias * (1.0 - ndotl), maxBias * (1.0 - ndotl));

    
    // Check if the texture coords are inside the texture. If not, we are outside of the shadow map
    if ((saturate(projectTexCoord.x) == projectTexCoord.x) && (saturate(projectTexCoord.y) == projectTexCoord.y))
    {
        // Calculate the depth from the position to the light.
        float lightDepthValue = lightViewPosition.z;
        
        //float ran = random(projectTexCoord * timeofday);
        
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
        //        float3 depthValue = shadowMap.Sample(textureSampler, projectTexCoord + float2(i * stepSize, j * stepSize));
        //        if (lightDepthValue > depthValue.r + bias)
        //        {
        //            visibility -= 1.0 / (float) numSamples / (float) numSamples;
        //        }
        //    }
        //}
    }

    //return 1.0;
    return visibility;
}

float3 WorldToScreen(float3 worldPos)
{
    
    float4 clip = mul(proj, mul(view, float4(worldPos, 1.0)));

    float3 ndc = clip.xyz / clip.w;

    // NDC [-1,1] -> UV [0,1]
    float2 uv;
    uv.x = ndc.x * 0.5 + 0.5;
    uv.y = -ndc.y * 0.5 + 0.5;

    return float3(uv, ndc.z);
}

float4 SSR(float2 uv, float3 back)
{
    float3 worldPos = world.SampleLevel(textureSampler, uv, 0).xyz;

    float3 N = normalize(normal.SampleLevel(textureSampler, uv, 0).xyz);
    N = normalize(N);

    // Direction from surface toward camera
    float3 V = normalize(cameraPosition.xyz - worldPos);

    // Reflection ray
    float3 R = normalize(reflect(-V, N));

    // Small offset to avoid immediately hitting the surface itself
    float3 rayPos = worldPos + R * 0.05;

    // SSR parameters
    const int MAX_STEPS = 64;
    const float STEP_SIZE = 0.15;
    const float THICKNESS = 0.02;

    [loop]
    for (int i = 0; i < MAX_STEPS; ++i)
    {
        rayPos += R * STEP_SIZE;

        float3 screen = WorldToScreen(rayPos);
        float2 hitUV = screen.xy;

        // Ray left the screen
        if (hitUV.x < 0.0 || hitUV.x > 1.0 ||
            hitUV.y < 0.0 || hitUV.y > 1.0)
        {
            break;
        }

        // Scene depth at this screen position
        float sceneDepth = depth.SampleLevel(textureSampler, hitUV, 0);

        // Projected ray depth
        float rayDepth = screen.z;

        // If the ray is behind scene geometry, we've hit something
        if (rayDepth > sceneDepth &&
            rayDepth - sceneDepth < THICKNESS)
        {
            float4 reflectedColor =
                albedo.SampleLevel(textureSampler, hitUV, 0);

            // Optional edge fade
            float2 edge = abs(hitUV * 2.0 - 1.0);
            float edgeFade = 1.0 - max(edge.x, edge.y);

            return float4(reflectedColor.rgb, edgeFade);
        }
    }

    // No SSR hit
    return float4(back, 1.0);
}


float RadicalInverse_VdC(uint bits)
{
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return float(bits) * 2.3283064365386963e-10; // / 0x100000000
}
// ----------------------------------------------------------------------------
float2 Hammersley(uint i, uint N)
{
    return float2(float(i) / float(N), RadicalInverse_VdC(i));
}

float3 ImportanceSampleGGX(float2 Xi, float3 N, float roughness)
{
    float a = roughness * roughness;
	
    float phi = 2.0 * PI * Xi.x;
    float cosTheta = sqrt((1.0 - Xi.y) / (1.0 + (a * a - 1.0) * Xi.y));
    float sinTheta = sqrt(1.0 - cosTheta * cosTheta);
	
    // from spherical coordinates to cartesian coordinates
    float3 H;
    H.x = cos(phi) * sinTheta;
    H.y = sin(phi) * sinTheta;
    H.z = cosTheta;
	
    // from tangent-space vector to world-space sample vector
    float3 up = abs(N.z) < 0.999 ? float3(0.0, 0.0, 1.0) : float3(1.0, 0.0, 0.0);
    float3 tangent = normalize(cross(up, N));
    float3 bitangent = cross(N, tangent);
	
    float3 sampleVec = tangent * H.x + bitangent * H.y + N * H.z;
    return normalize(sampleVec);
}


float4 PSMain(VertexOutput input) : SV_TARGET
{
    float3 lightDir = lightDirection.xyz;
    float3 lightColor = float3(1.0, 1.0, 1.0) * 100.0;

    float3 tex = albedo.Sample(textureSampler, input.texcoord).xyz;
    float3 norm = normal.Sample(textureSampler, input.texcoord).xyz;
    float3 worldpos = world.Sample(textureSampler, input.texcoord).xyz;
        
    float roughness = normal.Sample(textureSampler, input.texcoord).w;
    float metallic = world.Sample(textureSampler, input.texcoord).w;
    
    float depthZ = depth.Sample(textureSampler, input.texcoord).x;
    
    float3 L = normalize(-lightDir);
    
    float3 raydir = GetRayDir(input.texcoord * 2.0f - 1.0f, invView, invProj);


    float3 N = norm;
    float3 V = normalize(cameraPosition.xyz - worldpos);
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
        

        float3 radiance = lightColor * GetShadow(worldpos, N, L);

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
    
   
    
    float3 irradiance = cubeTextureIrr.Sample(textureSampler, N).rgb;
    //SHCoefficients grace = shCoefficients[0];
    //float3 irradiance = calcIrradiance(grace, N) * NDotL;
    //float3 irradiance = float3(0.2, 0.2, 0.2) * NDotL;
    float3 diffuse = irradiance * tex.xyz;
    
    // sample both the pre-filter map and the BRDF lut and combine them together as per the Split-Sum approximation to get the IBL specular part.
    //const float MAX_REFLECTION_LOD = 4.0;
    //float3 prefilteredColor = textureLod(prefilterMap, R, roughness * MAX_REFLECTION_LOD).rgb;
    
    
    

    
    float3 prefilteredColor = cubeTexture.SampleLevel(textureSampler, R, roughness * 5.0).rgb;
    //if (exposure.z != 0.0)
    //{
        //const uint SAMPLE_COUNT = 1024u;
        //float totalWeight = 0.0;
        //prefilteredColor = float3(0.0, 0.0, 0.0);
        //for (uint i = 0u; i < SAMPLE_COUNT; ++i)
        //{
        //    float2 Xi = Hammersley(i, SAMPLE_COUNT);
        //    float3 H = ImportanceSampleGGX(Xi, N, roughness);
        //    float3 L = normalize(2.0 * dot(V, H) * H - V);

        //    float NdotL = max(dot(N, L), 0.0);
        //    if (NdotL > 0.0)
        //    {
        //        prefilteredColor += cubeTexture.SampleLevel(textureSampler, L, 0.0).rgb * NdotL;
        //        totalWeight += NdotL;
        //    }
        //}
        //prefilteredColor = prefilteredColor / totalWeight;
    //}
    
    
    //float3 reflection = SSR(input.texcoord, prefilteredColor).rgb;  
    //if (exposure.y != 1.0)
    //{
    //    reflection = prefilteredColor;
    //}

    float2 envBRDF = brdfLUT.Sample(textureSampler, float2(max(dot(N, V), 0.0), roughness)).rg;
    float3 specular = prefilteredColor * (F * envBRDF.x + envBRDF.y);
    float3 ambient = (kD * diffuse + specular);
    float3 color = ambient + Lo;

    
    
    
    float dist = distance(cameraPosition.xyz, worldpos);
    
    if (worldpos.x == 0.0 && worldpos.y == 0.0 && worldpos.z == 0.0)
    {
        dist = 1000000000.0;
        color = DrawSunDisc(diffuse, raydir, L, dist);
    }
    
    //color = calculate_scattering(
    //    cameraPosition.xyz, // the position of the camera
    //    raydir, // the camera vector (ray direction of this pixel)
    //    dist, // max dist, essentially the scene depth
    //    color, // scene color, the color of the current pixel being rendered
    //    L, // light direction
    //    lightColor, // light intensity, 40 looks nice
    //    PLANET_POS, // position of the planet
    //    PLANET_RADIUS, // radius of the planet in meters
    //    ATMOS_RADIUS, // radius of the atmosphere in meters
    //    RAY_BETA, // Rayleigh scattering coefficient
    //    MIE_BETA, // Mie scattering coefficient
    //    AMBIENT_BETA, // ambient scattering, turned off for now
    //    MIE_DIR, // Mie preferred scattering direction
    //    HEIGHT_RAY, // Ra                           yleigh scale height
    //    HEIGHT_MIE, // Mie scale height
    //    PRIMARY_STEPS, // steps in the ray direction
    //    LIGHT_STEPS // steps in the light direction
    //);
    
    
    //SHCoefficients grace =
    //{
    //    float3(0.7953949, 0.4405923, 0.5459412),
    //    float3(0.3981450, 0.3526911, 0.6097158),
    //    float3(-0.3424573, -0.1838151, -0.2715583),
    //    float3(-0.2944621, -0.0560606, 0.0095193),
    //    float3(-0.1123051, -0.0513088, -0.1232869),
    //    float3(-0.2645007, -0.2257996, -0.4785847),
    //    float3(-0.1569444, -0.0954703, -0.1485053),
    //    float3(0.5646247, 0.2161586, 0.1402643),
    //    float3(0.2137442, -0.0547578, -0.3061700)
    //};
    

    //color = cubeTexture.SampleLevel(textureSampler, raydir, 5.0).rgb;

    
    
    
    color *= exp2(exposure.x);

    //HDR tonemapping
    color = color / (color + float3(1, 1, 1));
    // gamma correct
    color = pow(color, float3(1.0 / 2.2, 1.0 / 2.2, 1.0 / 2.2));

    return float4(color, 1.0f);
}