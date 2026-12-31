uniform vec2 tile_size;
uniform float tile_span;     // tiles each way in a picture
uniform vec4 haze;           // its colour, and how much of it lies over the tiles
uniform sampler2D zexture;
in vec2 tile_position;
in vec2 atlas_origin;
out vec4 color;

void main() {
    vec2 texel = 1.0 / vec2(textureSize(zexture, 0));
    vec2 uv = atlas_origin + clamp(fract(tile_position / tile_span) * tile_size, texel * 0.5, tile_size - texel * 0.5);
    vec4 tile = texture(zexture, uv);
    if (tile.a < 0.5) {
        discard;    // a corner cut round
    }
    color = vec4(mix(tile.rgb, haze.rgb, haze.a), tile.a);
}
