#version 330 core

uniform mat4 u_View;
uniform mat4 u_Proj;

in vec3 vs_Pos;
in vec3 vs_Nor;

out vec2 fs_UV;

void main()
{
    gl_Position = u_Proj * u_View * vec4(vs_Pos, 1.);

    vec3 nView = normalize(mat3(u_View) * vs_Nor);   // Rotate the input normal into camera space and normalize it
    fs_UV = nView.xy * 0.5 + vec2(0.5, 0.5);         // Convert normal XY from [-1, 1] to UV range [0, 1]
}
