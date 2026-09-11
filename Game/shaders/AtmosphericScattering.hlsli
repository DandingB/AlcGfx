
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