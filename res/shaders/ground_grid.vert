layout(location=0) in vec2 vertex_position;
uniform mat4 mvp_matrix;
uniform highp vec4 eye;     // the camera on the plane, in metres from the lines' middle (xy), how far it's drawn (z)
out highp vec2 point;       // metres from the lines' middle
out highp vec2 off;         // from the camera, 1 where it ends

void main() {
    off = sign(vertex_position);
    point = eye.xy + off * eye.z;
    gl_Position = zox_eye(mvp_matrix * vec4(point.x, 0.0, point.y, 1.0));
}
