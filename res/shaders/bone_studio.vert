// Bone Studio - bone.vert's bodies, lit by their voxels' box (src/rendering/rendering3/mat/vox_studio.c): where a voxel was at rest says
//  how it faces, and its bones turn the lights the other way
layout(location=0) in vec3 vertex_position;
layout(location=1) in vec4 vertex_color;     // its colour, its alpha its glow
layout(location=2) in vec4 bone_index;       // two bones, the second's weight, 0-1 bytes
const float GLOW = 3.0;
uniform mat4 mvp_matrix;
uniform mat4 model_matrix;
uniform vec4 bone_rows[192];
uniform float brightness;
uniform float block_brightness;
uniform vec4 split_plane;
uniform float fade;
uniform vec4 volume_place;
out highp vec3 place;
out vec3 base;
out vec3 key;
out vec3 fill;
out vec3 above;
out float against;              // seen with the sun behind it
flat out float faded;
out float split_side;

void main() {
    int a = int(bone_index.x * 255.0 + 0.5) * 3, b = int(bone_index.y * 255.0 + 0.5) * 3;
    vec4 x = mix(bone_rows[a], bone_rows[b], bone_index.z);
    vec4 y = mix(bone_rows[a + 1], bone_rows[b + 1], bone_index.z);
    vec4 z = mix(bone_rows[a + 2], bone_rows[b + 2], bone_index.z);
    vec4 p = vec4(vertex_position, 1.0);
    p = vec4(dot(x, p), dot(y, p), dot(z, p), 1.0);
    gl_Position = zox_eye(mvp_matrix * p);
    split_side = dot(split_plane, p);
    faded = fade;
    place = (vertex_position + volume_place.xyz) / volume_place.w;
    base = vertex_color.rgb * (1.0 + vertex_color.a * GLOW) * zox_lit(brightness, block_brightness, vertex_color.a);
    zox_studio(mat3(x.xyz, y.xyz, z.xyz) * transpose(mat3(model_matrix)), key, fill, above);
    against = zox_against_sun((model_matrix * p).xyz);
}
