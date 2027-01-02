// Vox Studio - vox_instance's instances, lit by their model's box (src/rendering/rendering3/mat/vox_studio.c)
layout(location=0) in vec3 vertex_position;
layout(location=1) in vec4 vertex_color;     // its colour, its alpha its glow
const float GLOW = 3.0;

uniform InstanceMatrices {
    mat4 matrices[zox_ubo_max];
};
uniform mat4 camera_matrix;
uniform vec4 volume_place;      // the box's first corner from the mesh's middle (xyz, added), a voxel's size
out highp vec3 place;           // in the box, voxels
out vec3 base;
out vec3 key;                   // the lights as the model is turned
out vec3 fill;
out vec3 above;
out float against;              // seen with the sun behind it
out vec3 eye;                   // the way to who sees it, as the model is turned
flat out float faded;
flat out float least;            // of the sky it sees at least
out float split_side;

void main() {
    mat4 model_matrix = matrices[gl_InstanceID];
    float sky = model_matrix[0][3], block = model_matrix[1][3];
    faded = model_matrix[2][3];
    least = 0.0;
    model_matrix[0][3] = 0.0;
    model_matrix[1][3] = 0.0;
    model_matrix[2][3] = 0.0;
    gl_Position = zox_eye(camera_matrix * (model_matrix * vec4(vertex_position, 1.0)));
    split_side = 0.0;
    place = (vertex_position + volume_place.xyz) / volume_place.w;
    base = vertex_color.rgb * (1.0 + vertex_color.a * GLOW) * zox_lit(sky, block, vertex_color.a);
    zox_studio(transpose(mat3(model_matrix)), key, fill, above);
    eye = transpose(mat3(model_matrix)) * (camera_position.xyz - (model_matrix * vec4(vertex_position, 1.0)).xyz);
    against = zox_against_sun((model_matrix * vec4(vertex_position, 1.0)).xyz);
}
