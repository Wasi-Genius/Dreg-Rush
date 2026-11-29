#version 330

// Fragment shader runs once per pixel and decides the final RGBA color (finalColor)

// Values arriving from dodge.vs for the current pixel
in vec2 fragTexCoord;
in vec4 fragColor;
in vec2 fragPosition;

// Raylib built-in texture sampler and DrawTexturePro tint color
uniform sampler2D texture0;
uniform vec4 colDiffuse;

// Custom gameplay values sent from Level1::render() through ShaderProgram
uniform vec2  lightPosition;  // Protagonist's current position
uniform vec2  dodgeOrigin;    // Position where the dodge started
uniform vec2  dodgeDirection; // Normalized direction vector of the dash
uniform float dodgeProgress;  // Goes from 0.0 at dash start to 1.0 at dash end
uniform int   isDodging;      // 1 while dashing (i-frames active), 0 otherwise
uniform int   isPlayer;       // 1 during player draw pass, 0 during arena draw pass

// Output color written to the screen for this pixel
out vec4 finalColor;

void main()
{
    // Sample the sprite/tile texture at this pixel and apply Raylib's vertex + diffuse tint
    vec4 texel = texture(texture0, fragTexCoord) * fragColor * colDiffuse;

    // When not dodging, leave all arena tiles and sprites completely normal
    if (isDodging == 0)
    {
        finalColor = texel;
        return;
    }

    // Starts at 1.0 when the dash begins and fades down to 0.0 as the dash ends
    float fadeOut = clamp(1.0 - dodgeProgress, 0.0, 1.0);

    // Pass 1: Protagonist draw pass — trailing streak + cyan phase shift
    if (isPlayer == 1)
    {
        // Each protagonist sheet has 8 frames side by side, so 1 frame = 1/8 = 0.125 in UV X
        // Compute the left/right UV bounds of the current frame so trailing samples never
        // accidentally read pixels from the neighboring animation frame
        float frameWidth = 0.125;
        float frameMinX  = floor(fragTexCoord.x / frameWidth) * frameWidth;
        float frameMaxX  = frameMinX + frameWidth - 0.001;

        // Step backward opposite to dodgeDirection in UV space to look up past body pixels
        // Y is scaled larger than X because the sheet is 8x wider than it is tall (768x80)
        vec2 ghostStep = vec2(
            -dodgeDirection.x * 0.010,
            -dodgeDirection.y * 0.080
        );

        // Compute 3 trailing UV positions behind the current pixel
        vec2 uv1 = fragTexCoord + ghostStep * 1.0;
        vec2 uv2 = fragTexCoord + ghostStep * 2.0;
        vec2 uv3 = fragTexCoord + ghostStep * 3.0;

        // Keep horizontal samples locked inside the current animation frame
        uv1.x = clamp(uv1.x, frameMinX, frameMaxX);
        uv2.x = clamp(uv2.x, frameMinX, frameMaxX);
        uv3.x = clamp(uv3.x, frameMinX, frameMaxX);

        // Accumulate alpha from the 3 trailing positions, fading further back
        float trailAlpha = 0.0;
        if (uv1.y >= 0.0 && uv1.y <= 1.0)
            trailAlpha += texture(texture0, uv1).a * 0.55;
        if (uv2.y >= 0.0 && uv2.y <= 1.0)
            trailAlpha += texture(texture0, uv2).a * 0.35;
        if (uv3.y >= 0.0 && uv3.y <= 1.0)
            trailAlpha += texture(texture0, uv3).a * 0.20;

        // If this pixel on the sprite sheet is empty/transparent, check if a trailing hit the character body behind this spot
        if (texel.a < 0.1)
        {
            if (trailAlpha > 0.05)
            {
                // Draw a translucent cyan streak behind the dashing player
                finalColor = vec4(0.42, 0.92, 1.0, clamp(trailAlpha * fadeOut * 0.9, 0.0, 0.85));
                return;
            }

            // Skip empty background pixels around the sprite so they don't overwrite the arena
            discard;
        }

        // For solid body pixels, alternate horizontal bands between cyan and bright white
        float scanline = mod(floor(fragPosition.y * 0.25), 2.0);
        vec3 phantomColor = vec3(0.55, 0.95, 1.0);
        if (scanline < 1.0)
            phantomColor = vec3(0.85, 1.0, 1.0);

        // Blend the original sprite colors into the cyan phase color to show i-frames are active
        vec3 shifted = mix(texel.rgb, phantomColor, 0.55 + 0.30 * fadeOut);
        finalColor = vec4(shifted, texel.a * (0.78 + 0.22 * (1.0 - fadeOut)));
        return;
    }

    // Pass 2: Arena world pass — monochrome focus drain + expanding wave ring
    float distToPlayer = distance(lightPosition, fragPosition);
    float distToOrigin = distance(dodgeOrigin, fragPosition);

    // Luminance formula
    float luminance = 0.2126 * texel.r + 0.7152 * texel.g + 0.0722 * texel.b;
    vec3 monochrome = vec3(luminance) * 0.78;

    vec3 worldColor = texel.rgb;

    // Outside a 110 px focus circle around the player, smoothly drain color to gray
    if (distToPlayer > 110.0)
    {
        float edgeBlend = clamp((distToPlayer - 110.0) / 90.0, 0.0, 1.0);
        worldColor = mix(texel.rgb, monochrome, 0.68 * edgeBlend * fadeOut);
    }

    // Grow an expanding cyan ring outward from dodgeOrigin as dodgeProgress goes 0 -> 1
    float ringRadius = 24.0 + dodgeProgress * 220.0;
    float ringDiff   = abs(distToOrigin - ringRadius);
    if (ringDiff < 16.0)
    {
        // Brightest right on the ring edge (ringDiff == 0), fading out over 16 px width
        float ringIntensity = (1.0 - ringDiff / 16.0) * 0.55 * fadeOut;
        worldColor = mix(worldColor, vec3(0.48, 0.94, 1.0), ringIntensity);
    }

    finalColor = vec4(worldColor, texel.a);
}
