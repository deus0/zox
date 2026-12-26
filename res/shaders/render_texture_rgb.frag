// zox_views_pass with multiview (eye_pass.frag): each eye's layer of 2 layer arrays, the view drawn its layer
#if defined(zox_views_pass) && defined(zox_multiview)
#define zox_sampler sampler2DArray
#define zox_at(p) vec3(p, float(zox_view_index))
#define zox_size(s, level) textureSize(s, level).xy
#define zox_fetch(s, p) texelFetch(s, ivec3(p, zox_view_index), 0)
precision highp sampler2DArray;  // gles: arrays have no default precision
#else
#define zox_sampler sampler2D
#define zox_at(p) (p)
#define zox_size(s, level) textureSize(s, level)
#define zox_fetch(s, p) texelFetch(s, p, 0)
#endif
in vec2 uv;
uniform float brightness;
uniform float alpha;
// written out, not by zox_sampler: vulkan gathers loose uniforms by their line's type (vulkan/fun/shaders.c)
#if defined(zox_views_pass) && defined(zox_multiview)
uniform sampler2DArray zexture;
#else
uniform sampler2D zexture;
#endif
uniform float blur;
uniform float vignette;
uniform float tint;     // under water, 0 to 1: deep blue
uniform float lids;     // the eyes closing, 0 open to 1 shut
uniform float noiseless;    // 1: no grain (a headset's eyes: a grain stuck on the lenses, src/xr/fun/eye_target.c)
uniform float noise;    // the grain over the whole picture, 0 to 1 (setting "Noise")
out vec4 frag_color;    // alpha 1: the ui draws it blended (a vec3 left alpha undefined, the view black)
// the camera's pixelation: how many big pixels its view is across and up, 0 as it is (view.glsl's zox_pixel_at)
uniform vec2 pixel_cells;
// past its derivatives, which jump from one big pixel to the next: the picture's own size, not a smaller mip of it
float pixel_bias = 0.0;
#ifdef zox_outlines
// outlines (doc/features/outlines.md): the render camera's depth, and its mask (outlined models' id and own depth)
#if defined(zox_views_pass) && defined(zox_multiview)
uniform sampler2DArray depth_texture;
precision highp usampler2DArray;
uniform usampler2DArray mask_texture;
#else
uniform sampler2D depth_texture;
precision highp usampler2D;
uniform usampler2D mask_texture;
#endif
uniform vec4 outline_data;      // on, the camera's near and far, a line's width in pixels times its depth (a block
                                //  texture's texel, as blocks' baked outlines)
const float OUTLINE_GAP_MIN = 0.0625;   // 4 model voxels: smaller steps in depth draw no line
const float OUTLINE_GAP_FULL = 0.375;   // 24: a full line, steps between are fainter and thinner
const vec2 OUTLINE_LIGHT_AWAY = vec2(0.7071, -0.7071);   // the light from the top left: thicker to the bottom right

float outline_linear(float depth) {
    float n = outline_data.y;
    float f = outline_data.z;
    float z = depth * 2.0 - 1.0;
    return 2.0 * n * f / (f + n - z * (f - n));
}

// a model's linear depth at a pixel, 0 where none drew: the nearer of the depth buffer's and the mask's (a see
//  through shell writes no depth, only its mask). Outlined models draw after terrain, nothing solid hides them after
float outline_model(vec2 at, float scene) {
    uvec2 mask = zox_fetch(mask_texture, ivec2(at * vec2(zox_size(mask_texture, 0)))).xy;
    if (mask.x == 0u) {
        return 0.0;
    }
    return outline_linear(min(scene, uintBitsToFloat(mask.y)));
}

// the line from any outlined model nearer than this pixel, in 8 directions: its width by its depth, the gap and
//  the light's side, near black (a dark shade of the model's colour), as the blocks' baked outlines
//  - pixelated, a line is a big pixel wide at least, or it'd fall between their middles. That far off a slope is much
//    nearer too: what counts is nearer than the surface here goes on to (view.glsl's zox_outline_slope)
float outline_depth(vec2 at) {
    float scene = texture(depth_texture, zox_at(at)).r;
    float model = outline_model(at, scene);
    return model > 0.0 ? model : outline_linear(scene);
}

vec3 outline(vec2 uv, vec3 color) {
    vec2 texel = 1.0 / vec2(zox_size(depth_texture, 0));
    float wide = outline_data.w;
    if (pixel_cells.x > 0.0) {
        wide *= pixel_cells.y * texel.y;
        texel = 1.0 / pixel_cells;
    }
    float scene = texture(depth_texture, zox_at(uv)).r;
    float model = outline_model(uv, scene);
    float here = model > 0.0 ? model : outline_linear(scene);
    float best = 0.0;
    vec3 line = vec3(0.0);
    for (int i = 0; i < 8; i++) {
        float angle = float(i) * 0.7853982;
        vec2 direction = vec2(cos(angle), sin(angle));
        float side = 1.0 + 0.2 * dot(direction, OUTLINE_LIGHT_AWAY);
        float slope = 0.0;
        if (pixel_cells.x > 0.0) {
            direction = floor(direction + 0.5);     // whole big pixels
            slope = zox_outline_slope(here, outline_depth(uv + direction * texel), outline_depth(uv - direction * texel));
        }
        for (int r = 1; r <= 8; r++) {
            vec2 at = uv + direction * float(r) * texel;
            float there = outline_model(at, texture(depth_texture, zox_at(at)).r);
            float gap = (slope > 0.0 ? 1.0 / (1.0 / here + slope * float(r)) : here) - there;
            if (there <= 0.0 || gap < OUTLINE_GAP_MIN) {
                continue;
            }
            float g = smoothstep(OUTLINE_GAP_MIN, OUTLINE_GAP_FULL, gap);
            float width = clamp(wide / there, 1.0, 5.0) * (0.6 + 0.4 * g) * side;
            float coverage = (0.5 + 0.5 * g) * (1.0 - smoothstep(width - 0.5, width + 0.5, float(r)));
            if (coverage > best) {
                best = coverage;
                line = textureLod(zexture, zox_at(at), 0.0).rgb * 0.12;
            }
        }
    }
    return mix(color, line, best);
}
#endif

#ifdef zox_glsl300
uniform float bloom;    // 0 off, else its strength: what's past white in the view's mips, added (doc/plans/hdr.md)

// what's past white round here: its mips 2 to 7 (4 to 128 pixels), 4 taps a level a texel apart (the blocks of a
//  level's pixels don't show), each past 1 only: colours under white add nothing, no haze
vec3 bloom_light(vec2 at) {
    vec3 sum = vec3(0.0);
    for (int level = 2; level <= 7; level++) {
        vec2 texel = 1.0 / vec2(zox_size(zexture, level));
        float lod = float(level);
        sum += max(textureLod(zexture, zox_at(at + vec2(-texel.x, -texel.y)), lod).rgb - 1.0, 0.0);
        sum += max(textureLod(zexture, zox_at(at + vec2(texel.x, -texel.y)), lod).rgb - 1.0, 0.0);
        sum += max(textureLod(zexture, zox_at(at + vec2(-texel.x, texel.y)), lod).rgb - 1.0, 0.0);
        sum += max(textureLod(zexture, zox_at(at + vec2(texel.x, texel.y)), lod).rgb - 1.0, 0.0);
    }
    return sum / 24.0;
}
#endif

// the camera's colour grade (view.glsl's zox_grade)
uniform float grading;      // how much of it, 0 none to 1
uniform float exposure;     // stops
uniform float contrast;     // 1 as drawn
uniform float saturation;   // 1 as drawn
uniform float temperature;  // -1 cool to 1 warm

uniform float tonemap;  // colours past 1 (a camera's half float target) back to the screen's: 0 clamp, 1 soft shoulder
                        //  past 0.8, 2 filmic (doc/plans/hdr.md)
const float TONEMAP_KNEE = 0.8;

uniform float peak;     // the brightest it may be: 1, else hdr output's headroom over sdr white (fun/output.c)

vec3 tone(vec3 c) {
    c = max(c, vec3(0.0));
    if (tonemap < 0.5) {
        return min(c, vec3(peak));
    }
    // hdr output: the soft shoulder up to its peak for filmic too (aces' curve squeezes into 1, stretched it'd darken
    //  what's under white)
    if (tonemap < 1.5 || peak > 1.0) {
        float knee = TONEMAP_KNEE * peak;
        // on the brightest channel, so a hue keeps its ratios as it nears white
        float m = max(c.r, max(c.g, c.b));
        if (m <= knee) {
            return c;
        }
        float t = knee + (peak - knee) * (1.0 - exp(-(m - knee) / (peak - knee)));
        return c * (t / m);
    }
    // the aces fit (Narkowicz 2015)
    return clamp((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0);
}

// a big pixel's colour, 4 taps of what's in it: one alone would flicker as the view moves
vec3 pixel_color(vec2 at) {
    vec2 off = 0.25 / pixel_cells;
    return (texture(zexture, zox_at(at + vec2(-off.x, -off.y)), pixel_bias).rgb +
        texture(zexture, zox_at(at + vec2(off.x, -off.y)), pixel_bias).rgb +
        texture(zexture, zox_at(at + vec2(-off.x, off.y)), pixel_bias).rgb +
        texture(zexture, zox_at(at + vec2(off.x, off.y)), pixel_bias).rgb) * 0.25;
}

// === constants ===
const float BLUR_RADIUS = 3.0;
const float BLUR_SCALE = 512.0;

const float GAUSS_KERNEL[9] = float[](
    1.0, 2.0, 1.0,
    2.0, 4.0, 2.0,
    1.0, 2.0, 1.0
);

float random(vec2 st) {
    return fract(sin(dot(st.xy, vec2(12.9898, 78.233))) * 43758.5453123);
}

vec3 gaussian_blur_rgb(zox_sampler image, vec2 uv, float radius) {
    float offset = radius / BLUR_SCALE; // tweak for resolution
    vec2 offsets[9] = vec2[](
        vec2(-offset,  offset), // top-left
        vec2( 0.0,     offset), // top-center
        vec2( offset,  offset), // top-right
        vec2(-offset,  0.0),    // center-left
        vec2( 0.0,     0.0),    // center
        vec2( offset,  0.0),    // center-right
        vec2(-offset, -offset), // bottom-left
        vec2( 0.0,    -offset), // bottom-center
        vec2( offset, -offset)  // bottom-right
    );
    vec3 sum = vec3(0.0);
    float weightSum = 0.0;
    for (int i = 0; i < 9; i++) {
        vec3 s = texture(image, zox_at(uv + offsets[i]), pixel_bias).rgb;
        sum += s * GAUSS_KERNEL[i];
        weightSum += GAUSS_KERNEL[i];
    }
    return sum / weightSum;
}

void main() {
    vec3 color;
    // pixelated: all of it from the middle of the big pixel it's in, the grain, the vignette and the lids too
    vec2 at = zox_pixel_at(uv, pixel_cells);
    if (pixel_cells.x > 0.0) {
        pixel_bias = -16.0;
    }
    vec3 base = pixel_cells.x > 0.0 ? pixel_color(at) : texture(zexture, zox_at(uv)).rgb;
    // Blur
    if (blur > 0.0) {
        // above 1 it widens: a second ring blur times wider (the pause's), 18 taps
        vec3 blurred = gaussian_blur_rgb(zexture, at, BLUR_RADIUS);
        if (blur > 1.0) {
            blurred = (blurred + gaussian_blur_rgb(zexture, at, BLUR_RADIUS * blur)) * 0.5;
        }
        color = mix(base, blurred, min(blur, 1.0));
    } else {
        color = base;
    }
    // outlines after the blur: sharp over a blurred view (a pause), the blur's taps had none
#ifdef zox_outlines
    if (outline_data.x > 0.0) {
        color = outline(at, color);
    }
#endif
#ifdef zox_glsl300
    if (bloom > 0.0) {
        color += bloom_light(at) * bloom;
    }
#endif
    // before the tonemap: what it pushes past 1 rolls off with the rest
    if (grading > 0.0) {
        color = zox_grade(color, grading, exposure, contrast, saturation, temperature);
    }
    color = tone(color);

    // Noise
    float grain = random(at);
    color = mix(
        color,
        vec3(grain),
        noise * (1.0 - noiseless));

    // Under water: reds and greens soaked up a little, the view blue (light: it multiplies the dark)
    color = mix(color, color * vec3(0.6, 0.82, 1.05) + vec3(0.0, 0.03, 0.07), tint);

    // Vignette
    float vignette_smoothness = 0.8;
    float vignette_mask = smoothstep(1.0 - vignette_smoothness, 1.0, length(at - vec2(0.5, 0.5)));
    color *= 1.0 - vignette_mask * (vignette);

    // Eyelids: dark from the top (0.6 of the way) and the bottom (0.4), the corners first, an eye's shape (as xr/fun/eye_render.c)
    if (lids > 0.0) {
        float u = at.x * 2.0 - 1.0;
        float bulge = 1.0 + 0.8 * u * u;  // the corners further in: an eye's almond opening
        float top = min(1.0, 0.6 * lids * bulge);
        float bottom = min(1.0, 0.4 * lids * bulge);
        float edge = 0.015;
        float lid = max(smoothstep(1.0 - top - edge, 1.0 - top, at.y), 1.0 - smoothstep(bottom, bottom + edge, at.y));
        color *= lids >= 1.0 ? 0.0 : 1.0 - lid;
    }

    // Apply Properties
    color *= brightness;
    frag_color = vec4(color, 1.0);
}
