// a flat shaded textured mesh lit by the sun as it's drawn, as colored3D_lit is: what turns with a texture on it
uniform sampler2D zexture;
uniform float brightness;
uniform vec3 lit_sun_direction; // normalized, towards the sun
uniform vec3 sun_light;
uniform vec3 ambient_light;
in vec2 uv;
in vec4 vertex_color_frag;
in vec3 world_position;
const float GLOW = 3.0;   // a vertex's glow (its colour's alpha, doc/plans/hdr.md), not lit: up to this much past white
out vec4 frag_color;

in float split_side;     // behind the plane it's cut at (MeshSplit): under 0

void main() {
    if (split_side < 0.0) {
        discard;
    }
    // one face a triangle: turned to the camera, so a flipped y (vulkan) can't flip it
    vec3 normal = normalize(cross(dFdx(world_position), dFdy(world_position)));
    if (dot(normal, camera_position.xyz - world_position) < 0.0) {
        normal = -normal;
    }
    vec3 light = (ambient_light + sun_light * max(0.0, dot(normal, lit_sun_direction))) * sky_tint.xyz;
    vec3 base = texture(zexture, uv).rgb * vertex_color_frag.rgb * 2.0;
    frag_color = vec4(zox_fog(base * (light + vertex_color_frag.a * GLOW) * brightness), 1.0);
}
