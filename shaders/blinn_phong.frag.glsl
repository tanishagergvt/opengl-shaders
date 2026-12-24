#version 330 core

uniform sampler2D u_Texture; // An object that lets us access
                             // the texture file we project onto
                             // our model's surface
uniform vec3 u_CamLook; // The camera's forward vector
uniform vec3 u_CamPos; // The camera's position

in vec3 fs_Pos;
in vec3 fs_Nor;
in vec2 fs_UV;

out vec3 out_Color;

void main()
{
    vec3 albedo = texture(u_Texture, fs_UV).rgb; // sample base material color from texture

    vec3 N = normalize(fs_Nor);                  // surface normal direction at this fragment
    vec3 L = normalize(-u_CamLook);              // light direction (camera-forward "headlight")
    vec3 V = normalize(u_CamPos - fs_Pos);       // view direction from fragment to camera
    vec3 H = normalize(V + L);                   // Blinn half-vector between view and light

    float diff = max(dot(N, L), 0.0);            // Lambert diffuse term

    float exp = 32.0;                            // shininess exponent (higher = tighter highlight)
    float spec = 0.0;
    if(diff > 0.0) {
        spec = pow(max(dot(N, H), 0.0), exp);    // Blinn-Phong specular intensity
    }

    out_Color = albedo * diff + vec3(spec);      // combine diffuse and specular lighting
}
