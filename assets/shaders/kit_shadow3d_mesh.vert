// assets/shaders/kit_shadow3d_mesh.vert: retained meshes in the sun's shadow pass (render3d/depth3d_mesh.h)
// Runs once per vertex of every casting instance: the mesh's vertex moved
// by the instance's transform (as kit_depth3d_mesh.vert), then through the
// sun's orthographic matrix, depth only. As kit_shadow3d.vert, the sky,
// glowing things (the emissive times the instance's glow) and see-through
// faces cast nothing: their triangles are sent off the map.
#version 450

layout(location = 0) in vec3 in_position;   // Depth3Vertex.x/y/z
layout(location = 1) in vec3 in_material;   // Depth3Vertex.emissive, pattern, see_through
layout(location = 2) in vec4 inst_pos;      // the instance: xyz its origin, w its glow
layout(location = 3) in vec4 inst_x;        // its axes (w: the tint, unused here)
layout(location = 4) in vec4 inst_y;
layout(location = 5) in vec4 inst_z;

// SDL_GPU's rule for SPIR-V: vertex-shader uniforms live in set 1.
layout(set = 1, binding = 0) uniform Uniforms {
    mat4 sun_matrix;   // depth3_shadow_matrix
};

const float PATTERN_SKY = 5.0;   // Depth3Pattern in render3d/depth3d.h
const float NO_CAST_GLOW = 0.5;  // as kit_shadow3d.vert
const float NO_CAST_SEE = 0.5;

void main()
{
    float pattern = mod(floor(in_material.y + 0.5), 16.0);
    if (pattern == PATTERN_SKY || in_material.x * inst_pos.w > NO_CAST_GLOW || in_material.z > NO_CAST_SEE) {
        gl_Position = vec4(4.0, 4.0, 0.5, 1.0);   // far outside the map: the triangle is dropped
        return;
    }
    vec3 world = inst_pos.xyz + inst_x.xyz * in_position.x + inst_y.xyz * in_position.y + inst_z.xyz * in_position.z;
    gl_Position = sun_matrix * vec4(world, 1.0);
}
