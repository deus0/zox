uniform vec2 tile_size;
uniform float tile_span;     // tiles each way in a picture
uniform sampler2D zexture;
in vec2 tile_position;
in vec2 atlas_origin;
out vec4 color;

void main() {
    vec2 texel = 1.0 / vec2(textureSize(zexture, 0));
    vec2 uv = atlas_origin + clamp(fract(tile_position / tile_span) * tile_size, texel * 0.5, tile_size - texel * 0.5);
    color = texture(zexture, uv);
    if (color.a < 0.5) {
        discard;    // a corner cut round
    }
}
