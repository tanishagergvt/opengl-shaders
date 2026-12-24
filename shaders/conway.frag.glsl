#version 330 core

uniform ivec2 u_Dimensions;
uniform float u_Time;

in vec2 fs_UV;
out vec3 color;

uniform sampler2D u_Texture;  // Current rendered scene
uniform sampler2D u_StateTex; // Previous Conway state
uniform int u_Reset;          // 1 when camera moved; reseed from scene
uniform int u_DoStep;         // 1 when it's time to advance Conway one generation

const float PIXELS_X = 700.0;
const float LUMA_THRESHOLD = 0.45;
const vec3 TRAIL_BLUE = vec3(0.5, 0.5, 1.0);

vec2 getPixelGrid(vec2 screenSize)
{
    float pixelsY = PIXELS_X * (screenSize.y / screenSize.x);
    return vec2(PIXELS_X, pixelsY);
}

vec2 pixelateUV(vec2 uv, vec2 grid)
{
    vec2 cellSize = 1.0 / grid;
    return (floor(uv / cellSize) + 0.5) * cellSize;
}

float luma(vec3 c)
{
    return dot(c, vec3(0.299, 0.587, 0.114));
}

float isAlive(vec3 c)
{
    // Conway state encoding: red channel marks alive/dead state
    return c.r < 0.5 ? 1.0 : 0.0;
}

void main()
{
    vec2 grid = getPixelGrid(vec2(float(u_Dimensions.x), float(u_Dimensions.y)));
    vec2 cellSize = 1.0 / grid;
    vec2 cellUV = pixelateUV(fs_UV, grid);

    // Reset mode: seed life grid from current scene brightness
    if(u_Reset == 1) {
        vec3 sceneCol = texture(u_Texture, cellUV).rgb;
        float alive = luma(sceneCol) < LUMA_THRESHOLD ? 1.0 : 0.0;
        color = alive > 0.5 ? vec3(0.0) : vec3(1.0);
        return;
    }

    // Not stepping this frame: keep previous state
    if(u_DoStep == 0) {
        color = texture(u_StateTex, cellUV).rgb;
        return;
    }

    vec3 currentState = texture(u_StateTex, cellUV).rgb;
    float current = isAlive(currentState);
    float isBlueTrail = (currentState.b > 0.9 && currentState.r < 0.9) ? 1.0 : 0.0;
    float currentEverAlive = (current > 0.5 || isBlueTrail > 0.5) ? 1.0 : 0.0;

    float neighbors = 0.0;
    for(int y = -1; y <= 1; ++y) {
        for(int x = -1; x <= 1; ++x) {
            if(x == 0 && y == 0) {
                continue;
            }
            vec2 nUV = clamp(cellUV + vec2(float(x), float(y)) * cellSize,
                             vec2(0.5) * cellSize,
                             vec2(1.0) - vec2(0.5) * cellSize);
            neighbors += isAlive(texture(u_StateTex, nUV).rgb);
        }
    }

    float next = 0.0;
    if(current > 0.5) {
        // Survival: 2 or 3 neighbors
        next = (neighbors == 2.0 || neighbors == 3.0) ? 1.0 : 0.0;
    } else {
        // Birth: exactly 3 neighbors
        next = (neighbors == 3.0) ? 1.0 : 0.0;
    }

    float nextEverAlive = (next > 0.5 || currentEverAlive > 0.5) ? 1.0 : 0.0;
    color = next > 0.5 ? vec3(0.0) : (nextEverAlive > 0.5 ? TRAIL_BLUE : vec3(1.0));
}
