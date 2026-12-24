#version 330 core

in vec2 fs_UV;
out vec3 color;

uniform sampler2D u_Texture;

void main() {
    // Sample the 3x3 neighborhood and accumulate the horizontal and
    // vertical color changes. This uses the Scharr-style 3/10/3 weights.
    ivec2 texSize = textureSize(u_Texture, 0); // Full texture dimensions at mip level 0
    ivec2 p = ivec2(gl_FragCoord.xy);          // Current pixel coordinate in screen space

    vec3 gx = vec3(0.0); // Accumulator for horizontal Sobel gradient (Gx)
    vec3 gy = vec3(0.0); // Accumulator for vertical Sobel gradient (Gy)

    // Top row samples (y + 1)
    vec3 c00 = texelFetch(u_Texture, clamp(p + ivec2(-1,  1), ivec2(0), texSize - 1), 0).rgb;
    vec3 c10 = texelFetch(u_Texture, clamp(p + ivec2( 0,  1), ivec2(0), texSize - 1), 0).rgb;
    vec3 c20 = texelFetch(u_Texture, clamp(p + ivec2( 1,  1), ivec2(0), texSize - 1), 0).rgb;
    // Apply top row of Gx and Gy kernels
    gx +=  3.0 * c00 +  0.0 * c10 + -3.0 * c20;
    gy +=  3.0 * c00 + 10.0 * c10 +  3.0 * c20;

    // Middle row samples (y + 0)
    vec3 c01 = texelFetch(u_Texture, clamp(p + ivec2(-1,  0), ivec2(0), texSize - 1), 0).rgb;
    vec3 c11 = texelFetch(u_Texture, clamp(p + ivec2( 0,  0), ivec2(0), texSize - 1), 0).rgb;
    vec3 c21 = texelFetch(u_Texture, clamp(p + ivec2( 1,  0), ivec2(0), texSize - 1), 0).rgb;
    // Apply middle row of Gx and Gy kernels
    gx += 10.0 * c01 +  0.0 * c11 + -10.0 * c21;
    gy +=  0.0 * c01 +  0.0 * c11 +   0.0 * c21;

    // Bottom row samples (y - 1)
    vec3 c02 = texelFetch(u_Texture, clamp(p + ivec2(-1, -1), ivec2(0), texSize - 1), 0).rgb;
    vec3 c12 = texelFetch(u_Texture, clamp(p + ivec2( 0, -1), ivec2(0), texSize - 1), 0).rgb;
    vec3 c22 = texelFetch(u_Texture, clamp(p + ivec2( 1, -1), ivec2(0), texSize - 1), 0).rgb;
    // Apply bottom row of Gx and Gy kernels
    gx +=  3.0 * c02 +  0.0 * c12 + -3.0 * c22;
    gy += -3.0 * c02 + -10.0 * c12 + -3.0 * c22;

    // Final Sobel magnitude per color channel: sqrt(Gx^2 + Gy^2)
    color = sqrt(gx * gx + gy * gy);
}
