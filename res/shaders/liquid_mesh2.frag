uniform float tile_span;     // tiles each way in its picture
uniform float time;          // seconds, 0 to 2 pi
uniform sampler2D zexture;
in vec2 tile_position;
in float deep;
out vec4 color;

const float PIXELS = 16.0;      // a tile's
const float WAVE = 0.19634954;  // one wave a chunk (32 tiles): whole ones of it meet across chunks
const float DARK = 9.0;         // tiles down it's its darkest

void main() {
    float x = floor(tile_position.x * PIXELS) / PIXELS;
    float down = floor(deep * PIXELS);
    float top = floor(3.0 + 1.3 * sin(x * WAVE * 5.0 + time) + 1.0 * sin(x * WAVE * 11.0 - time * 2.0));
    if (down < top) {
        discard;
    }
    vec4 ripples = texture(zexture, fract(tile_position / tile_span));
    float dark = floor(clamp(deep / DARK, 0.0, 1.0) * 6.0) / 6.0;
    vec4 water = vec4(ripples.rgb * mix(1.1, 0.5, dark), mix(0.55, 0.85, dark));
    if (down < top + 1.0) {
        water = vec4(0.86, 0.96, 1.0, 0.9);
    } else if (down < top + 3.0) {
        water = vec4(mix(water.rgb, vec3(0.6, 0.86, 1.0), 0.45), 0.7);
    }
    color = water;
}
