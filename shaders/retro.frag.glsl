#version 330 core

uniform ivec2 u_Dimensions;
uniform float u_Time;

in vec2 fs_UV;

out vec3 color;

uniform sampler2D u_Texture;

const float PIXELS_X_MIN = 90.0;
const float PIXELS_X_MAX = 220.0;
const float SCANLINES_PER_PIXEL = 4.0;
const float SCAN_STRENGTH = 0.35;
const float PALETTE_LEVELS = 5.0;

vec2 getPixelGrid(vec2 screenSize)
{
    // Animate horizontal pixel count.
    float wave = 0.5 + 0.5 * sin(u_Time * 0.0003);
    float pixelsX = mix(PIXELS_X_MIN, PIXELS_X_MAX, wave);
    // Match vertical count to aspect ratio.
    float pixelsY = pixelsX * (screenSize.y / screenSize.x);
    return vec2(pixelsX, pixelsY);
}

vec2 pixelateUV(vec2 uv, vec2 grid)
{
    // Snap UV to large-pixel centers.
    vec2 cellSize = 1.0 / grid;
    return (floor(uv / cellSize) + 0.5) * cellSize;
}

vec3 quantizeColor(vec3 c, float levels)
{
    // Posterize each channel.
    return floor(c * levels + 0.5) / levels;
}

void main()
{
    // Pixelate the sampled image.
    vec2 grid = getPixelGrid(vec2(float(u_Dimensions.x), float(u_Dimensions.y)));
    vec2 uvPixel = pixelateUV(fs_UV, grid);
    vec3 base = texture(u_Texture, uvPixel).rgb;

    // Horizontal scanline brightness pattern.
    float scanPhase = 3.14159265359 * gl_FragCoord.y * 0.22;
    float scanline = 1.0 - SCAN_STRENGTH * (0.5 + 0.5 * sin(scanPhase));

    // Combine scanlines + palette quantization.
    vec3 post = base * scanline;
    color = quantizeColor(post, PALETTE_LEVELS);
}
