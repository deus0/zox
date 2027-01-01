// a flat shaded textured mesh lit by the sun as it's drawn, as colored3D_lit is: what turns with a texture on it
uniform sampler2D zexture;
uniform float brightness;
uniform vec3 lit_sun_direction; // normalized, towards the sun
uniform vec3 sun_light;
uniform vec3 ambient_light;
uniform mediump vec3 shine;   // metal and rough, 0 to 1, z over 0: lit by soft_normal (MeshShine). 0 1 0 none
in vec2 uv;
in vec4 vertex_color_frag;
in vec3 world_position;
in vec3 soft_normal;
const float GLOW = 3.0;   // a vertex's glow (its colour's alpha, doc/plans/hdr.md), not lit: up to this much past white
out vec4 frag_color;

in float split_side;     // behind the plane it's cut at (MeshSplit): under 0

// what's seen in it along a direction, a made up room: the ground under, lighter over, a band of light as a room's lamps are, walls lighter and darker
//  round it, which is what an upright thing shows. All blurred by how rough it is. The sun is apart: it's seen in paint too
vec3 reflected(vec3 along, float rough) {
    float soft = mix(0.08, 0.9, rough);
    float over = smoothstep(-soft, soft, along.y);
    float band = (along.y - 0.45) / mix(0.14, 0.7, rough);
    float round_it = (4.0 * along.x * along.x - 3.0 * (1.0 - along.y * along.y)) * along.x;    // three times round
    float walls = 1.0 + mix(0.5, 0.15, rough) * round_it;
    return ambient_light * mix(0.8, 1.2, over) * walls + sun_light * (mix(0.3, 0.6, over) * walls + mix(0.8, 0.2, rough) * exp(-band * band));
}

void main() {
    if (split_side < 0.0) {
        discard;
    }
    // one face a triangle: turned to the camera, so a flipped y (vulkan) can't flip it
    vec3 normal = normalize(cross(dFdx(world_position), dFdy(world_position)));
    if (dot(normal, camera_position.xyz - world_position) < 0.0) {
        normal = -normal;
    }
    if (shine.z > 0.0) {
        normal = normalize(soft_normal);
    }
    vec3 light = (ambient_light + sun_light * max(0.0, dot(normal, lit_sun_direction))) * sky_tint.xyz;
    vec3 skin = texture(zexture, uv).rgb;
    vec3 base = skin * vertex_color_frag.rgb * 2.0;
    vec3 shown = base * light;
    float shines = max(shine.x, 1.0 - shine.y);
    if (shines > 0.0) {
        vec3 view = normalize(camera_position.xyz - world_position);
        float rough = clamp(shine.y + (0.8 - dot(skin, vec3(0.333))) * 0.5, 0.03, 1.0);    // its grime is duller
        float edge = pow(1.0 - clamp(dot(normal, view), 0.0, 1.0), 5.0);
        vec3 along = reflect(-view, normal);
        vec3 takes = mix(vec3(0.06), base, shine.x);
        takes += (max(vec3(1.0 - rough), takes) - takes) * edge;
        vec3 sun = sun_light * mix(vec3(1.0), base, shine.x) * mix(0.9, 0.05, sqrt(rough)) * pow(max(dot(along, lit_sun_direction), 0.0), mix(90.0, 4.0, sqrt(rough)));
        float open = min(1.0, dot(vertex_color_frag.rgb, vec3(0.667)));     // dark corners reflect less
        shown = shown * (1.0 - shine.x * 0.8) + (reflected(along, rough) * takes + sun) * sky_tint.xyz * shines * open;
    }
    frag_color = vec4(zox_fog((shown + base * vertex_color_frag.a * GLOW) * brightness), 1.0);
}
