layout(location=0) in vec3 vertex_position;
layout(location=1) in vec2 vertex_uv;
layout(location=2) in vec4 vertex_color;     // half of what's left of its light and colour (dark corners, paint, brightness), its alpha its glow
uniform mat4 mvp_matrix;
uniform mat4 model_matrix;
out vec2 uv;
out vec4 vertex_color_frag;
out vec3 world_position;

uniform vec4 split_plane;     // half through a portal (MeshSplit): what's behind it is cut, 0 0 0 0 none
out float split_side;

void main() {
    gl_Position = zox_eye(mvp_matrix * vec4(vertex_position, 1));
    split_side = dot(split_plane, vec4(vertex_position, 1));
    world_position = (model_matrix * vec4(vertex_position, 1)).xyz;
    uv = vertex_uv;
    vertex_color_frag = vertex_color;
}
