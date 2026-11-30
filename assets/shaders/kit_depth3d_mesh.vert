// assets/shaders/kit_depth3d_mesh.vert: retained meshes in the lit pass (render3d/depth3d_mesh.h)
// Runs once per vertex of every INSTANCE of a mesh: the mesh's own vertex
// (slot 0, as kit_depth3d.vert reads a Depth3Vertex) is moved by this
// instance's transform (slot 1, stepped once per instance, not per vertex):
// world = pos + x * p.x + y * p.y + z * p.z. The normal is moved by the
// INVERSE TRANSPOSE of the basis [x y z], so it stays at right angles to
// the surface even when the instance is stretched: that matrix is the
// "cofactor" matrix (the columns y cross z, z cross x, x cross y) divided by
// the determinant; the division is only a length, which normalize takes
// away, but its SIGN matters (a mirrored instance would turn normals
// inwards), so it is kept. Then the same outputs as kit_depth3d.vert, so
// kit_depth3d.frag lights it as any face; depth3_instance_vertex
// (render3d/depth3d_mesh.c) is this arithmetic on the CPU.
#version 450

layout(location = 0) in vec3 in_position;   // Depth3Vertex.x/y/z, in the mesh's own space
layout(location = 1) in vec3 in_normal;     // Depth3Vertex.nx/ny/nz
layout(location = 2) in vec3 in_albedo;     // Depth3Vertex.r/g/b
layout(location = 3) in vec3 in_material;   // Depth3Vertex.emissive, pattern, see_through
layout(location = 4) in vec4 inst_pos;      // the instance: xyz its origin, w its glow (times the emissive)
layout(location = 5) in vec4 inst_x;        // xyz: where the mesh's x axis goes (its length: the scale), w: tint red
layout(location = 6) in vec4 inst_y;        // ... its y axis, w: tint green
layout(location = 7) in vec4 inst_z;        // ... its z axis, w: tint blue

layout(location = 0) out vec3 v_world;
layout(location = 1) out vec3 v_normal;
layout(location = 2) out vec3 v_albedo;
layout(location = 3) out vec3 v_material;
layout(location = 4) out vec3 v_shadow;
layout(location = 5) out vec3 v_shadow_far;

// SDL_GPU's rule for SPIR-V: vertex-shader uniforms live in set 1.
// Depth3VertexUniforms in render3d/depth3d_internal.h, member for member.
layout(set = 1, binding = 0) uniform Uniforms {
    mat4 view_projection;
    mat4 sun_matrix[2];
    vec4 shadow_bias;
};

void main()
{
    vec3 world = inst_pos.xyz + inst_x.xyz * in_position.x + inst_y.xyz * in_position.y + inst_z.xyz * in_position.z;
    mat3 cofactor = mat3(cross(inst_y.xyz, inst_z.xyz), cross(inst_z.xyz, inst_x.xyz), cross(inst_x.xyz, inst_y.xyz));
    float det = dot(inst_x.xyz, cofactor[0]);
    vec3 n = cofactor * in_normal * (det < 0.0 ? -1.0 : 1.0);
    float len = length(n);
    n = len > 1e-12 ? n / len : in_normal;   // a flattened instance: the normal as made
    v_world = world;
    v_normal = n;
    v_albedo = in_albedo * vec3(inst_x.w, inst_y.w, inst_z.w);
    v_material = vec3(in_material.x * inst_pos.w, in_material.y, in_material.z);
    v_shadow = (sun_matrix[0] * vec4(world + n * shadow_bias.x, 1.0)).xyz;
    v_shadow_far = (sun_matrix[1] * vec4(world + n * shadow_bias.y, 1.0)).xyz;
    gl_Position = view_projection * vec4(world, 1.0);
}
