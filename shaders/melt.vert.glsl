#version 330 core

uniform mat4 u_View;
uniform mat4 u_Proj;

uniform float u_Time;

in vec3 vs_Pos;
in vec3 vs_Nor;
in vec2 vs_UV;

out vec3 fs_Pos;
out vec3 fs_Nor;
out vec2 fs_UV;

const float PI = 3.14159265359;
const float TWO_PI = 6.28318530718;
const float CYCLE_FRAMES = 900.0;  // One full melt + unmelt cycle in timer ticks
const float MELT_FLOOR_Y = -4.035; // Floor height for vertical collapse

// Converts a grid cell ID into a deterministic pseudo-random vec3 in [0, 1).
// Deterministic means same cell always gets same random feature-point offset.
vec3 randomVec3FromCell(vec3 p)
{
    p = vec3(dot(p, vec3(127.1, 311.7, 74.7)),     // Mix xyz with constants to scramble x component
             dot(p, vec3(269.5, 183.3, 246.1)),
             dot(p, vec3(113.5, 271.9, 124.6)));
    return fract(sin(p) * 43758.5453);             // Fold into [0,1) range
}

// 3D Worley noise (F1): returns distance to the nearest feature point.
// Feature points are one random point per integer grid cell.
float worley3D(vec3 p)
{
    vec3 baseCell = floor(p);                       // Integer ID of current grid cell
    vec3 localPos = fract(p);                       // Position inside current cell [0,1)

    float minDistSq = 1e9;
    for(int x = -1; x <= 1; ++x) {                  // Check current cell + 26 neighbors
        for(int y = -1; y <= 1; ++y) {
            for(int z = -1; z <= 1; ++z) {
                vec3 neighbor = vec3(float(x), float(y), float(z)); // Neighbor cell offset
                vec3 feature = neighbor + randomVec3FromCell(baseCell + neighbor); // Random point in neighbor cell space
                vec3 diff = feature - localPos;                     // Vector from sample point to feature point
                minDistSq = min(minDistSq, dot(diff, diff));       // Keep nearest feature-point distance
            }
        }
    }

    return sqrt(minDistSq);                           // Convert squared distance back to Euclidean distance
}

// Squash curve that pauses at the fully unmelted state (start/end of cycle).
// Active deformation occupies the middle 60% of the cycle.
float squashWithHold(float phase)
{
    float activePhase = smoothstep(0.20, 0.80, phase);   // Keeps 0 before phase=.2, ramps smoothly to 1 from .2 to .8, then stays 1
    return sin(PI * activePhase);                        // Converts 0->1 into a pulse: 0 at start, 1 in middle, back to 0 at end
}

void main()
{
    vec3 normalDir = normalize(vs_Nor);                     // Vertex normal direction
    float phase = fract(u_Time / CYCLE_FRAMES);             // Normalized cycle phase in [0, 1)
    float theta = phase * TWO_PI;                           // Convert phase to [0, 2pi)
    float melt = squashWithHold(phase);                     // Squash/melt amount with unmelted pause at cycle ends

    vec3 worleyOffset = 0.55 * vec3(                        // Closed-loop animation offset for Worley sampling
        cos(theta),
        sin(theta),
        cos(theta + 0.5 * PI)
    );
    float w = worley3D(vs_Pos * 3.2 + worleyOffset);       // Worley sample in model space
    float drip = (1.0 - clamp(w, 0.0, 1.0)) * (0.2 + melt);          // Keep subtle Worley when unmelted, stronger when melted
    vec3 deformedPos = vs_Pos;
    float squashAmount = 1.0 / (1.0 + 18.0 * melt);          // Vertical squash amount
    deformedPos.y = MELT_FLOOR_Y + (vs_Pos.y - MELT_FLOOR_Y) * squashAmount; // Pull height toward the floor
    deformedPos.x *= 1.0 + melt * 3.58;                      // Spread like a puddle
    deformedPos.z *= 1.0 + melt * 6.58;                      // Spread like a puddle
    deformedPos += normalDir * (0.65 * drip);                // Apply Worley after squash so melt remains readable

    // Pass the deformed position on; normals and UVs stay as they were
    fs_Nor = normalDir;
    fs_UV = vs_UV;
    fs_Pos = deformedPos;
    gl_Position = u_Proj * u_View * vec4(deformedPos, 1.0);
}
