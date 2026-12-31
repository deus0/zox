uniform mat4 camera_matrix;
uniform vec3 position;
uniform float scale;
layout(location=0) in vec2 vertex_position;
layout(location=1) in vec2 vertex_uv;       // behind the ground (1), tiles under the surface
out vec2 tile_position;
out float deep;

// placed on the ground's own plane, so it meets the tiles at the view's sides too; only its depth is ahead of who's in it (0.1), or behind the ground
void main() {
    vec2 at = position.xy + vertex_position * scale;
    gl_Position = camera_matrix * vec4(at, 0.0, 1.0);
    vec4 layer = camera_matrix * vec4(at, vertex_uv.x > 0.5 ? -0.01 : 0.12, 1.0);
    gl_Position.z = layer.z / layer.w * gl_Position.w;
    tile_position = vertex_position;
    deep = vertex_uv.y;
}
