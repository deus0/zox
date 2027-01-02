#ifdef zox_outlines
layout(location=0) out vec4 frag_color;
layout(location=1) out uvec2 frag_mask;
uniform float outline;
#else
out vec4 frag_color;
#endif
precision highp float;
precision mediump sampler3D;
in highp vec3 place;       // in the box, voxels
in vec3 base;
in vec3 key;
in vec3 fill;
in vec3 above;
in float against;
in vec3 eye;
flat in float faded;
flat in float least;
in float split_side;        // behind the plane it is cut at (MeshSplit): under 0
uniform float shadows;      // 1: its own soft shadows too
uniform float is_smooth;     // 1: its surface runs between the voxels (meshing/marching3), its light too
uniform sampler3D volume;       // a voxel: how the surface faces there (rgb), how much sky it sees (a, 0 air)

const int SHADOW_RAYS = 6;
const float SHADOW_STEP = 0.8;  // voxels
const float SURFACE = 1.5 / 255.0;      // under it is within the model, or air

vec4 voxel(vec3 at) {       // none past the box
    ivec3 p = ivec3(floor(at));
    return any(lessThan(p, ivec3(0))) || any(greaterThanEqual(p, textureSize(volume, 0))) ? vec4(0.0) : texelFetch(volume, p, 0);
}

// how much of the sun gets to a voxel, past the model itself
float sun_seen(vec3 from, vec3 sun) {
    vec3 across = normalize(cross(sun, abs(sun.y) < 0.9 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0)));
    vec3 other = cross(sun, across);
    float seen = 0.0;
    for (int i = 0; i < SHADOW_RAYS; i++) {
        float y = 1.0 - (float(i) + 0.5) / float(SHADOW_RAYS) * 0.015, wide = sqrt(1.0 - y * y), a = float(i) * 2.3999632;
        vec3 way = across * (cos(a) * wide) + other * (sin(a) * wide) + sun * y;
        // as far as the box goes
        vec3 far = (step(vec3(0.0), way) * vec3(textureSize(volume, 0)) - from) / (way + vec3(equal(way, vec3(0.0))) * 1e-5);
        float reach = min(far.x, min(far.y, far.z)), clear = 1.0;
        for (float t = 0.0; t < reach; t += SHADOW_STEP) {
            if (voxel(from + way * t).a > 0.0) {
                clear = 0.0;
                break;
            }
        }
        seen += clear;
    }
    return seen / float(SHADOW_RAYS);
}

// the voxels round a place between them, the nearer the more: what of them the surface is of
vec4 voxels_round(vec3 at) {
    vec3 low = floor(at - 0.5) + 0.5, part = at - low;
    vec4 sum = vec4(0.0);
    float all = 0.0;
    for (int i = 0; i < 8; i++) {
        vec3 corner = vec3(i & 1, (i >> 1) & 1, i >> 2), near = mix(1.0 - part, part, corner);
        vec4 here = voxel(low + corner);
        float much = here.a < SURFACE ? 0.0 : near.x * near.y * near.z + 0.001;
        sum += here * much;
        all += much;
    }
    return all > 0.0 ? sum / all : vec4(0.0);
}

void main() {
    if (split_side < 0.0 || zox_faded(faded)) {
        discard;
    }
    // the face's own way: across its slopes on the screen, to the side it's seen from
    vec3 slant = cross(dFdx(place), dFdy(place));
    slant *= dot(slant, eye) < 0.0 ? -1.0 : 1.0;
    vec3 most = abs(slant);
    vec3 face = most.x > most.y && most.x > most.z ? vec3(sign(slant.x), 0.0, 0.0) : most.y > most.z ? vec3(0.0, sign(slant.y), 0.0) : vec3(0.0, 0.0, sign(slant.z));
    vec4 here = is_smooth > 0.5 ? voxels_round(place) : vec4(0.0);
    bool between = here.a >= SURFACE;
    // solid on both its sides where its body isn't bent: a bend opened it, so what was worked out there is another's
    bool opened = !between && voxel(place - face * 0.5).a > 0.0 && voxel(place + face * 0.5).a > 0.0;
    // the voxel it's the face of: a far mesh is coarser than the box, its is a few voxels in or out
    vec3 at = place - face * 0.5;
    for (int i = 0; i < 8 && here.a < SURFACE; i++) {
        at = place - face * ((i & 1) == 0 ? float(i / 2) + 0.5 : -float(i / 2) - 0.5);
        here = voxel(at);
    }
    if (here.a < SURFACE) {
        here = vec4(face * 0.5 + 0.5, 0.8);
    }
    vec3 slope = here.rgb * 2.0 - 1.0;
    float open = max(least, (here.a * 255.0 - 2.0) / 253.0);
    if (opened) {
        slope = dot(slope, face) < 0.0 ? face : slope;
    } else if (dot(normalize(slope), normalize(slant)) < -0.75) {
        slope = -slope;         // a sheet's other side, seen straight on
    }
    vec3 normal = normalize(between ? slope : slope * 0.92 + face * 0.08);
    vec3 sun = normalize(key);
    float toward = dot(normal, sun);
    float shadow = shadows < 0.5 ? 1.0 : dot(slope, sun) > -0.1 ? sun_seen((between ? place : floor(at) + 0.5) + slope * 2.2, sun) : 0.0;
    float k = max(0.0, toward) * (0.3 + 0.7 * shadow);
    float f = max(0.0, 0.25 + 0.75 * dot(normal, normalize(fill)));
    float s = (0.7 + 0.3 * dot(normal, normalize(above))) * (0.3 + 0.7 * open);
    vec3 light = vec3(0.62, 0.59, 0.54) * k + vec3(0.18, 0.19, 0.23) * f + vec3(0.44, 0.45, 0.49) * s;
    // seen with the sun behind it, light off the ground: a face can still be read, its hollows stay dark
    light += vec3(0.25, 0.24, 0.23) * against * open * (1.0 - min(1.0, k));
    frag_color = vec4(zox_fog(base * light), 1.0);
#ifdef zox_outlines
    frag_mask = uvec2(uint(outline * 255.0 + 0.5), floatBitsToUint(gl_FragCoord.z));
#endif
}
