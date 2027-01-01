layout(location=0) in vec3 vertex_position;
layout(location=1) in vec2 vertex_uv;
layout(location=2) in vec4 vertex_color;     // half of what's left of its light and colour (dark corners, paint, brightness), its alpha its glow
uniform mat4 mvp_matrix;
uniform mat4 model_matrix;
uniform mediump vec3 shine;   // metal, rough, over 0 z: the colour's red and green are its normal, its blue what's left of its light
out vec2 uv;
out vec3 soft_normal;
out vec4 vertex_color_frag;
out vec3 world_position;

uniform vec4 split_plane;     // half through a portal (MeshSplit): what's behind it is cut, 0 0 0 0 none
out float split_side;

// a normal from two bytes, folded on an octahedron (src/builder/ins/section.c)
vec3 unfold(vec2 at) {
    vec3 n = vec3(at, 1.0 - abs(at.x) - abs(at.y));
    float under = max(-n.z, 0.0);
    n.x += n.x >= 0.0 ? -under : under;
    n.y += n.y >= 0.0 ? -under : under;
    return n;
}

void main() {
    gl_Position = zox_eye(mvp_matrix * vec4(vertex_position, 1));
    split_side = dot(split_plane, vec4(vertex_position, 1));
    world_position = (model_matrix * vec4(vertex_position, 1)).xyz;
    uv = vertex_uv;
    vertex_color_frag = vertex_color;
    soft_normal = vec3(0.0);
    if (shine.z > 0.0) {
        vec3 n = unfold((vertex_color.rg * 255.0 - 128.0) / 127.0);
        mat3 m = mat3(model_matrix);
        // each axis by the others, as one may be scaled more than another
        soft_normal = normalize(cross(m[1], m[2]) * n.x + cross(m[2], m[0]) * n.y + cross(m[0], m[1]) * n.z);
        vertex_color_frag = vec4(vertex_color.bbb, vertex_color.a);
    }
}
