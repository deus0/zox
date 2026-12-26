in vec2 uv;
uniform float brightness;
uniform float alpha;
uniform sampler2D zexture;
uniform float blur;
uniform float vignette;
uniform float tint;     // under water, 0 to 1: deep blue
uniform float lids;     // the eyes closing, 0 open to 1 shut
uniform float noise;    // the grain over the whole picture, 0 to 1 (setting "Noise")
out vec4 frag_color;
// the camera's pixelation: how many big pixels its view is across and up, 0 as it is (view.glsl's zox_pixel_at)
uniform vec2 pixel_cells;
// past its derivatives, which jump from one big pixel to the next: the picture's own size, not a smaller mip of it
float pixel_bias = 0.0;
#ifdef zox_outlines
// outlines (doc/features/outlines.md, view.glsl's zox_outline): the render camera's depth, and its mask (outlined
//  models' id and own depth)
uniform sampler2D depth_texture;
precision highp usampler2D;
uniform usampler2D mask_texture;
uniform vec4 outline_data;      // on, the camera's near and far, a line's width in pixels times its depth (a block
                                //  texture's texel, as blocks' baked outlines)
// near and far as a plane for zox_outline's depth
vec3 outline(vec2 uv, vec3 color) {
    float n = outline_data.y, f = outline_data.z;
    return zox_outline(zexture, depth_texture, mask_texture, uv, color, vec4(0.0, 0.0, f + n, -2.0 * f * n) / (f - n), outline_data.w, pixel_cells);
}
#endif

#ifdef zox_glsl300
uniform float bloom;    // 0 off, else its strength: what's past white in the view's mips, added (doc/plans/hdr.md)

// what's past white round here: its mips 2 to 7 (4 to 128 pixels), 4 taps a level a texel apart (the blocks of a
//  level's pixels don't show), each past 1 only: colours under white add nothing, no haze
vec3 bloom_light(vec2 at) {
    vec3 sum = vec3(0.0);
    for (int level = 2; level <= 7; level++) {
        vec2 texel = 1.0 / vec2(textureSize(zexture, level));
        float lod = float(level);
        sum += max(textureLod(zexture, at + vec2(-texel.x, -texel.y), lod).rgb - 1.0, 0.0);
        sum += max(textureLod(zexture, at + vec2(texel.x, -texel.y), lod).rgb - 1.0, 0.0);
        sum += max(textureLod(zexture, at + vec2(-texel.x, texel.y), lod).rgb - 1.0, 0.0);
        sum += max(textureLod(zexture, at + vec2(texel.x, texel.y), lod).rgb - 1.0, 0.0);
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
vec4 pixel_color(vec2 at) {
    vec2 off = 0.25 / pixel_cells;
    return (texture(zexture, at + vec2(-off.x, -off.y), pixel_bias) + texture(zexture, at + vec2(off.x, -off.y), pixel_bias) +
        texture(zexture, at + vec2(-off.x, off.y), pixel_bias) + texture(zexture, at + vec2(off.x, off.y), pixel_bias)) * 0.25;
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

// simple blur
vec4 box_blur(sampler2D image, vec2 uv, float radius) {
    vec4 sum = vec4(0.0);
    float offset = radius / 512.0; // tweak depending on resolution
    sum += texture(image, uv + vec2(-offset, -offset));
    sum += texture(image, uv + vec2( 0.0,    -offset));
    sum += texture(image, uv + vec2( offset, -offset));
    sum += texture(image, uv + vec2(-offset,  0.0));
    sum += texture(image, uv);
    sum += texture(image, uv + vec2( offset,  0.0));
    sum += texture(image, uv + vec2(-offset,  offset));
    sum += texture(image, uv + vec2( 0.0,     offset));
    sum += texture(image, uv + vec2( offset,  offset));
    return sum / 9.0;
}

// Gaussian blur (9-tap)
vec3 gaussian_blur(sampler2D image, vec2 uv, float radius) {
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
        vec3 s = texture(image, uv + offsets[i], pixel_bias).rgb;
        sum += s * GAUSS_KERNEL[i];
        weightSum += GAUSS_KERNEL[i];
    }
    return sum / weightSum;
}

void main() {
    // pixelated: all of it from the middle of the big pixel it's in, the grain, the vignette and the lids too
    vec2 at = zox_pixel_at(uv, pixel_cells);
    if (pixel_cells.x > 0.0) {
        pixel_bias = -16.0;
    }
    vec4 base = pixel_cells.x > 0.0 ? pixel_color(at) : texture(zexture, uv);
    // Blur
    if (blur > 0.0) {
        // above 1 it widens: a second ring blur times wider (the pause's), 18 taps
        vec3 blurred = gaussian_blur(zexture, at, BLUR_RADIUS);
        if (blur > 1.0) {
            blurred = (blurred + gaussian_blur(zexture, at, BLUR_RADIUS * blur)) * 0.5;
        }
        frag_color.rgb = mix(base.rgb, blurred, min(blur, 1.0));
    } else {
        frag_color = base;
    }
    // outlines after the blur: sharp over a blurred view (a pause), the blur's taps had none
#ifdef zox_outlines
    if (outline_data.x > 0.0) {
        frag_color.rgb = outline(at, frag_color.rgb);
    }
#endif
#ifdef zox_glsl300
    if (bloom > 0.0) {
        frag_color.rgb += bloom_light(at) * bloom;
    }
#endif
    // before the tonemap: what it pushes past 1 rolls off with the rest
    if (grading > 0.0) {
        frag_color.rgb = zox_grade(frag_color.rgb, grading, exposure, contrast, saturation, temperature);
    }
    frag_color.rgb = tone(frag_color.rgb);

    // Noise
    float grain = random(at);
    frag_color.rgb = mix(
        frag_color.rgb,
        vec3(grain),
        noise);

    // Under water: reds and greens soaked up a little, the view blue (light: it multiplies the dark)
    frag_color.rgb = mix(frag_color.rgb, frag_color.rgb * vec3(0.6, 0.82, 1.05) + vec3(0.0, 0.03, 0.07), tint);

    // Vignette
    float vignette_smoothness = 0.8;
    float vignette_mask = smoothstep(1.0 - vignette_smoothness, 1.0, length(at - vec2(0.5, 0.5)));
    frag_color.rgb *= 1.0 - vignette_mask * (vignette);

    // Eyelids: dark from the top (0.6 of the way) and the bottom (0.4), the corners first, an eye's shape (as xr/fun/eye_render.c)
    if (lids > 0.0) {
        float u = at.x * 2.0 - 1.0;
        float bulge = 1.0 + 0.8 * u * u;  // the corners further in: an eye's almond opening
        float top = min(1.0, 0.6 * lids * bulge);
        float bottom = min(1.0, 0.4 * lids * bulge);
        float edge = 0.015;
        float lid = max(smoothstep(1.0 - top - edge, 1.0 - top, at.y), 1.0 - smoothstep(bottom, bottom + edge, at.y));
        frag_color.rgb *= lids >= 1.0 ? 0.0 : 1.0 - lid;
    }

    // Apply Properties
    frag_color.rgb *= brightness;
    frag_color.a = base.a;
    frag_color.a *= alpha;
}
