#define GAMMA 2.2f
#define PI 3.14159265359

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

    output.position = float4(pos[vertexID], 0.0, 1.0);
    output.texcoord = uv[vertexID];
    
    // Flip the x-coordinate of the texture coordinate to correct for the cubemap orientation. 
    // DirectX uses a left-handed coordinate system, while the cubemap is typically defined in a right-handed coordinate system.
    output.texcoord.x = 1.0 - output.texcoord.x;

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


float4 PSMain(VertexOutput input) : SV_TARGET
{
    float3 lightDir = lightDirection.xyz;
    
    float3 raydir = GetRayDir(input.texcoord * 2.0 - 1.0, invView, invProj);
    float3 L = normalize(-lightDir);
    
    float3 color = float3(0.0, 0.0, 0.0); // background color (black)
    
    //color = DrawSunDisc(color, raydir, L, 1000000000.0);

    //color = calculate_scattering(
    //    cameraPosition.xyz, // the position of the camera
    //    raydir, // the camera vector (ray direction of this pixel)
    //    1000000000.0, // max dist, essentially the scene depth
    //    color, // scene color, the color of the current pixel being rendered
    //    L, // light direction
    //    float3(40.0, 40.0, 40.0), // light intensity, 40 looks nice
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
    

    
    if (raydir.y < 0)
    {
        float3 groundNormal = float3(0, 1, 0);
        float NDotL = dot(groundNormal, L);
        color = float3(0.5, 0.5, 0.5) * NDotL;
    }
    

    return float4(color, 1.0f);
}