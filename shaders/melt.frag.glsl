#version 330

uniform sampler2D u_Texture; // The texture to be read from by this shader
uniform float u_Time;

in vec3 fs_Pos;
in vec3 fs_Nor;
in vec2 fs_UV;

layout(location = 0) out vec3 out_Color;

const float PI = 3.14159265359;
const float CYCLE_FRAMES = 900.0; // Match vertex shader cycle speed

// Same hold curve as vertex shader so color timing stays aligned to deformation timing.
float squashWithHold(float phase)
{
    float activePhase = smoothstep(0.20, 0.80, phase);   // 60% active melt window; holds unmelted before and after
    return sin(PI * activePhase);                        // 0 at both ends (perfectly unmelted), 1 at midpoint
}

void main()
{
    vec3 albedo = texture(u_Texture, fs_UV).rgb;                     // Base texture color
    float phase = fract(u_Time / CYCLE_FRAMES);                      // Cycle phase in [0, 1)
    float squash = squashWithHold(phase);                            // Current squash amount (drives rainbow intensity)

    float hueDriver = 10.0 * fs_UV.y + 6.0 * fs_UV.x + u_Time * 0.02; // Spatial + temporal hue phase
    vec3 rainbow = 0.5 + 0.5 * vec3(sin(hueDriver),                  // R channel
                                    sin(hueDriver + 2.09439510239),  // G channel (120 deg phase shift)
                                    sin(hueDriver + 4.18879020479)); // B channel (240 deg phase shift)

    float rainbowStrength = 0.20 + 0.90 * squash;                    // Becomes very rainbowy as squash increases
    out_Color = mix(albedo, rainbow, rainbowStrength);               // Blend from normal texture to rainbow at squash peak
}
