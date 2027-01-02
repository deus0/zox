// the camera drawing now, added before every shader as it loads (src/rendering/shd/fun/view.c, doc/howto/shaders.md)
//  - src/rendering/dat/camera_renderer.c's RenderView, uploaded once a camera
//  - mediump: a block's members must have one precision in both stages (gles), the fragment's (shd/fun/precision.c);
//    highp ones mixed into a mediump fragment's maths drew nothing on vulkan (lavapipe, tst body_views)
//  - the fog and the sky's horizon are here, one place to tune them: every 3D shader ends with zox_fog
layout(std140) uniform RenderView {
    mediump vec4 fog_data;      // the fog's colour (xyz, the sky's at the horizon, darkened by its light) and density (w)
    mediump vec4 sky_tint;      // the sky's light on the world (xyz): its suns summed, at least the night's
    mediump vec4 sun_direction; // towards the brightest sun (xyz), normalized
    mediump vec4 sun_color;     // its colour (xyz): the realm's sunset low down, its own high up
    mediump vec4 camera_position;   // the camera's place (xyz)
    mediump vec4 frag_viewport; // gl_FragCoord back to the viewport: (frag - xy) / zw is 0 to 1 across it
    mediump mat4 clip_to_view;  // clip space back to a point's offset from the camera, world axes
    mediump vec4 face_view;     // the face view (x on, y its grid's unit in metres, z the sky's grain's phase, w how strong it is): zox_face_view
    highp vec4 depth_from_w;    // a point's clip z from its clip x, y and w (zox_depth), 0 for its matrix's own
};

// a clip position with its depth from its distance (w), not its matrix's z: the two round apart far out in the world, and
//  what lies on a wall flickered with it (doc/modules/maths.md)
#ifndef zox_fragment
vec4 zox_depth(vec4 p) {
    return depth_from_w.w == 0.0 ? p : vec4(p.xy, dot(depth_from_w, vec4(p.xyw, 1.0)), p.w);
}
#endif

// the eye: a 3D vertex shader's clip position is zox_eye(its mvp times its vertex) (doc/plans/multiview.md)
//  - multiview (both eyes in one pass): the mvp ends at the head (between the eyes), each view's eye projection
//    after it, and the fog's clip_to_view and camera_position are the view's own (macros, after the block above)
//  - else the mvp is the whole of it
//  - zox_view_index: the view drawn, gl_ViewID_OVR (GL_OVR_multiview2); Vulkan's header would define it as
//    gl_ViewIndex (GL_EXT_multiview), the rest the same
#ifdef zox_multiview
#ifndef zox_view_index
#define zox_view_index gl_ViewID_OVR
#endif
layout(std140) uniform RenderEyes {
    highp mat4 eye_projections[2];  // the head's view to each eye's clip space
    highp mat4 eye_clip_to_views[2];
    highp vec4 eye_positions[2];
};
#define zox_eye(p) zox_depth(eye_projections[zox_view_index] * (p))
#define clip_to_view eye_clip_to_views[zox_view_index]
#define camera_position eye_positions[zox_view_index]
#else
#define zox_eye(p) zox_depth(p)
#endif

const float FOG_BASE = 16.0;    // metres up: below it the fog is its thickest
const float FOG_HEIGHT = 20.0;  // above that it halves each this much higher: hill tops and clouds fade less (clouds
                                //  at 160m about 1/20th, as their own lighter fog was)
const float FOG_HAZE = 0.1;     // a little even close by


// a lit thing's light from its sky's and blocks' (0 to 1, src/lights: two trees): the brighter of the sky's, in its
//  light now (dark at night), and blocks' (glow stones, lamps: as bright at night). Both as
//  they are in their trees: how blocks' falls off is worked out as it spreads (lights3 light_step), not here
vec3 zox_light(float sky, float block) {
    return max(sky * sky_tint.xyz, vec3(block));
}

// a lit colour's light, glow its glow (0 to 1, its colour's alpha): a glowing colour keeps its own, at night too
vec3 zox_lit(float sky, float block, float glow) {
    return mix(zox_light(sky, block), vec3(1.0), clamp(glow, 0.0, 1.0));
}

// a thick fog (under water, the view fading to dark): it covers the sky, no sun glows through it
float zox_fog_thick() {
    return clamp((fog_data.w - 0.01) * 25.0, 0.0, 1.0);
}

// how much the sun is up: gone under the ground
float zox_sun_up() {
    return smoothstep(-0.12, 0.02, sun_direction.y);
}

// the sky's glow round the sun, and along the horizon towards it when it's low (sunrise, sunset), seen along
//  direction: in the sky and the fog both, so the terrain in front of it fades into it
vec3 zox_sun_glow(vec3 direction) {
    vec3 sun = sun_direction.xyz;
    float facing = max(dot(direction, sun), 0.0);
    float low = 1.0 - smoothstep(0.0, 0.35, abs(sun.y));
    float horizon = 1.0 - smoothstep(0.0, 0.45, abs(direction.y));
    float glow = low * horizon * pow(facing, 3.0) * 0.5 + pow(facing, 48.0) * 0.35;
    return sun_color.xyz * glow * zox_sun_up() * (1.0 - zox_fog_thick());
}

// the sky at the horizon, seen along direction: what the fog fades into
vec3 zox_horizon(vec3 direction) {
    return fog_data.xyz + zox_sun_glow(direction);
}

#ifdef zox_fragment
// this pixel's point from the camera, world axes: its depth back through the view (highp: far depths)
highp vec3 zox_view_offset() {
    highp vec2 across = (gl_FragCoord.xy - frag_viewport.xy) / frag_viewport.zw * 2.0 - 1.0;
    highp vec4 point = clip_to_view * vec4(across, gl_FragCoord.z * 2.0 - 1.0, 1.0);
    return point.xyz / point.w;
}

// how much fog covers this pixel: by its distance, thinner the higher it is (not under water)
float zox_fog_amount() {
    highp vec3 offset = zox_view_offset();
    highp float distance2 = dot(offset, offset);
    float height = camera_position.y + offset.y * 0.5 - FOG_BASE;
    float thinning = mix(exp2(-max(height, 0.0) / FOG_HEIGHT), 1.0, zox_fog_thick());
    highp float density = fog_data.w * thinning;
    return min(1.0, 1.0 + FOG_HAZE - exp2(-density * distance2));
}

// this pixel's fog colour: the sky's horizon behind it
vec3 zox_fog_color() {
    return zox_horizon(normalize(zox_view_offset()));
}

// the face view (a dev tool, doc/howto/playtest.md): flat, its face's direction's colour (x red, y green, z blue, the
//  negative side dark) from the screen's derivatives, a grid of face_view.y squares on it, no light, texture or fog
vec3 zox_face_view() {
    highp vec3 offset = zox_view_offset();
    highp vec3 normal = cross(dFdx(offset), dFdy(offset));
    normal *= dot(normal, offset) > 0.0 ? -1.0 : 1.0;  // turned to the camera
    vec3 a = abs(normal);
    vec3 axis = a.x >= a.y && a.x >= a.z ? vec3(1.0, 0.0, 0.0) : (a.y >= a.z ? vec3(0.0, 1.0, 0.0) : vec3(0.0, 0.0, 1.0));
    vec3 color = (axis * 0.7 + 0.25) * (dot(normal, axis) < 0.0 ? 0.45 : 1.0);
    highp vec3 cell = (offset + camera_position.xyz) / max(face_view.y, 0.001);
    highp vec3 pixels = abs(fract(cell + 0.5) - 0.5) / max(fwidth(cell), vec3(0.00001));  // pixels to a grid line
    pixels += axis * 1000.0;    // its lines along the face, not across it
    return color * mix(0.3, 1.0, smoothstep(0.5, 1.5, min(min(pixels.x, pixels.y), pixels.z)));
}

// a colour fogged: the end of every 3D fragment shader (the face view in its place)
vec3 zox_fog(vec3 color) {
    if (face_view.x > 0.5) {
        return zox_face_view();
    }
    return mix(color, zox_fog_color(), zox_fog_amount());
}
// a mesh's fade (MeshFade, rendering/sys/mesh_fade.c) drops this pixel: a 4x4 ordered dither, a coming mesh's hidden
//  part (fade over 0) from the pattern's top, a leaving one's (under 0) from its bottom: the two never share a pixel
bool zox_faded(float fade) {
    ivec2 p = ivec2(gl_FragCoord.xy) & 3;
    int b = (((p.x ^ p.y) & 1) << 3) | ((p.y & 1) << 2) | ((p.x ^ p.y) & 2) | ((p.y >> 1) & 1);
    float d = (float(b) + 0.5) / 16.0;
    return fade > 0.0 ? d >= 1.0 - fade : d < -fade;
}

// a camera's colour grade (rendering/cameras/post_processing/fun/grading.c), both render texture passes', before the
//  tonemap: it brings what's past 1 back to the screen
//  - amount: 0 as drawn to 1 all graded; exposure in stops; contrast and saturation 1 as drawn; temperature -1 to 1
const vec3 GRADE_LUMA = vec3(0.2126, 0.7152, 0.0722);
const float GRADE_MIDDLE = 0.5;     // the grey contrast leaves as it is
const float GRADE_WARMTH = 0.25;    // red's gain at temperature 1, blue's loss
vec3 zox_grade(vec3 color, float amount, float exposure, float contrast, float saturation, float temperature) {
    vec3 c = max(color, vec3(0.0)) * exp2(exposure);
    vec3 warmth = vec3(1.0 + GRADE_WARMTH * temperature, 1.0, 1.0 - GRADE_WARMTH * temperature);
    c *= warmth / dot(warmth, GRADE_LUMA);      // a grey keeps its brightness
    // a curve through black and the middle grey: darks never fall under 0, a flat line's would
    c = pow(max(c / GRADE_MIDDLE, vec3(0.0001)), vec3(contrast)) * GRADE_MIDDLE;
    c = max(mix(vec3(dot(c, GRADE_LUMA)), c, saturation), vec3(0.0));
    return mix(color, c, amount);
}

// a ui mask's pixel coloured (textures' TextureMask): red its fill, green its outline, each 180 (MASK_BASE) shaded by
//  the graph's gradient and bevel; its colours' alphas by which it is, premultiplied
const float MASK_BASE = 180.0 / 255.0;
vec4 zox_ui_mask(vec4 m, vec4 fill, vec4 outline) {
    float fill_part = m.r / max(m.r + m.g, 0.001);
    float a = m.a * mix(outline.a, fill.a, fill_part);
    return vec4((fill.rgb * m.r + outline.rgb * m.g) / MASK_BASE * a, a);
}

// a ui's mask coloured (mask 1), on its backdrop (mask over 1, the rest its alpha: a text's letters on their outline
//  colour) behind it
vec4 zox_ui_masked(vec4 m, float mask, vec4 fill, vec4 outline) {
    vec4 c = zox_ui_mask(m, fill, outline);
    float b = mask - 1.0;
    return c + vec4(outline.rgb * b, b) * (1.0 - c.a);
}

// pixelation (post_processing/fun/pixelation.c): the middle of the big pixel this is in, cells of them across and up the
//  view (0: as it is). Under 1: the last column or row may be cut, its middle past the edge
vec2 zox_pixel_at(vec2 at, vec2 cells) {
    return cells.x > 0.0 ? min((floor(at * cells) + 0.5) / cells, vec2(0.9999)) : at;
}

#ifdef zox_outlines
// outlines (doc/features/outlines.md) over a picture, from its camera's depth and its mask (outlined models' id and own
//  depth): render_texture_rgba.frag and portal.frag; render_texture_rgb.frag has its own, for both eyes' layers
//  - plane: what turns depth into metres ahead of the eye (float4x4_depth_plane)
const float ZOX_OUTLINE_GAP_MIN = 0.0625;   // 4 model voxels: smaller steps in depth draw no line
const float ZOX_OUTLINE_GAP_FULL = 0.375;   // 24: a full line, steps between are fainter and thinner
const vec2 ZOX_OUTLINE_LIGHT_AWAY = vec2(0.7071, -0.7071);  // the light from the top left: thicker to the bottom right

float zox_outline_linear(vec2 at, highp float depth, highp vec4 plane) {
    return plane.w / (depth * 2.0 - 1.0 - dot(vec3(at * 2.0 - 1.0, 1.0), plane.xyz));
}

// a model's linear depth at a pixel, 0 where none drew: the nearer of the depth buffer's and the mask's (a see
//  through shell writes no depth, only its mask). Outlined models draw after terrain, nothing solid hides them after
float zox_outline_model(highp usampler2D masks, vec2 at, highp float scene, highp vec4 plane) {
    highp uvec2 mask = texelFetch(masks, ivec2(at * vec2(textureSize(masks, 0))), 0).xy;
    if (mask.x == 0u) {
        return 0.0;
    }
    return zox_outline_linear(at, min(scene, uintBitsToFloat(mask.y)), plane);
}

// the line from any outlined model nearer than this pixel, in 8 directions: its width by its depth (width: pixels at a
//  metre), the gap and the light's side, near black (a dark shade of the model's colour), as the blocks' baked outlines
//  - cells: pixelated, a line is a big pixel wide at least, or it'd fall between their middles; 0 not. That far off a slope
//    is much nearer too: what counts is nearer than the surface here goes on to (1 / depth is straight over a plane)
float zox_outline_slope(highp float here, highp float ahead, highp float behind) {
    float on = 1.0 / ahead - 1.0 / here, back = 1.0 / here - 1.0 / behind;
    return abs(on) < abs(back) ? on : back;    // the other's over an edge
}

float zox_outline_depth(sampler2D depths, highp usampler2D masks, vec2 at, highp vec4 plane) {
    highp float scene = texture(depths, at).r;
    float model = zox_outline_model(masks, at, scene, plane);
    return model > 0.0 ? model : zox_outline_linear(at, scene, plane);
}

vec3 zox_outline(sampler2D picture, sampler2D depths, highp usampler2D masks, vec2 uv, vec3 color, highp vec4 plane, float width, vec2 cells) {
    vec2 texel = 1.0 / vec2(textureSize(depths, 0));
    if (cells.x > 0.0) {
        width *= cells.y * texel.y;
        texel = 1.0 / cells;
    }
    highp float scene = texture(depths, uv).r;
    float model = zox_outline_model(masks, uv, scene, plane);
    float here = model > 0.0 ? model : zox_outline_linear(uv, scene, plane);
    float best = 0.0;
    vec3 line = vec3(0.0);
    for (int i = 0; i < 8; i++) {
        float angle = float(i) * 0.7853982;
        vec2 direction = vec2(cos(angle), sin(angle));
        float side = 1.0 + 0.2 * dot(direction, ZOX_OUTLINE_LIGHT_AWAY);
        float slope = 0.0;
        if (cells.x > 0.0) {
            direction = floor(direction + 0.5);     // whole big pixels
            slope = zox_outline_slope(here, zox_outline_depth(depths, masks, uv + direction * texel, plane),
                zox_outline_depth(depths, masks, uv - direction * texel, plane));
        }
        for (int r = 1; r <= 8; r++) {
            vec2 at = uv + direction * float(r) * texel;
            float there = zox_outline_model(masks, at, texture(depths, at).r, plane);
            float gap = (slope > 0.0 ? 1.0 / (1.0 / here + slope * float(r)) : here) - there;
            if (there <= 0.0 || gap < ZOX_OUTLINE_GAP_MIN) {
                continue;
            }
            float g = smoothstep(ZOX_OUTLINE_GAP_MIN, ZOX_OUTLINE_GAP_FULL, gap);
            float wide = clamp(width / there, 1.0, 5.0) * (0.6 + 0.4 * g) * side;
            float coverage = (0.5 + 0.5 * g) * (1.0 - smoothstep(wide - 0.5, wide + 0.5, float(r)));
            if (coverage > best) {
                best = coverage;
                line = textureLod(picture, at, 0.0).rgb * 0.12;
            }
        }
    }
    return mix(color, line, best);
}
#endif
#endif

// the way along the ground to the sun, or to the moon over it once it's down
vec2 zox_sun_from() {
    vec2 from = sun_direction.xz;
    return dot(from, from) > 0.0001 ? normalize(from) : vec2(0.0, 1.0);
}

// a studio's lights as a model is turned (back: the world to the model): the sun's, or the moon's as high as it is deep once it's down, never
//  right overhead (a face is in its hair's shade) or along the ground, a fill a quarter round from it, and the sky above (vox_studio.frag)
void zox_studio(mat3 back, out vec3 key, out vec3 fill, out vec3 above) {
    vec2 from = zox_sun_from();
    float up = mix(0.15, 0.65, clamp(abs(sun_direction.y), 0.0, 1.0));
    key = normalize(back * vec3(from * sqrt(1.0 - up * up), up).xzy);
    fill = normalize(back * vec3(-from.y * 0.98, 0.2, from.x * 0.98));
    above = normalize(back * vec3(0.0, 1.0, 0.0));
}

// how much a place is seen with the sun behind it, 0 to 1: the side seen is then the dark one (vox_studio.frag)
float zox_against_sun(highp vec3 at) {
    highp vec2 look = at.xz - camera_position.xz;
    return smoothstep(-0.3, 0.7, dot(look / max(length(look), 0.001), zox_sun_from()));
}
