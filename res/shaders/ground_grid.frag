in highp vec2 point;
in highp vec2 off;
uniform highp vec4 zero;    // the world's middle, in metres from the lines' (xy)
uniform vec4 line_color;
uniform vec4 x_color;
uniform vec4 z_color;
out vec4 frag_color;

// how much of a pixel is on a line, wide pixels across, at whole numbers of at; gone where they're too close to tell apart
float lines(highp vec2 at, highp vec2 pixel, float wide) {
    highp vec2 away = abs(fract(at - 0.5) - 0.5) / pixel;
    vec2 on = clamp(0.5 + wide * 0.5 - away, 0.0, 1.0) * (1.0 - smoothstep(0.08, 0.3, pixel));
    return max(on.x, on.y);
}

void main() {
    highp vec2 pixel = max(fwidth(point), vec2(0.00001));
    float line = max(lines(point, pixel, 1.0) * 0.35, lines(point / 10.0, pixel / 10.0, 1.6) * 0.8);
    vec2 axis = clamp(1.5 - abs(point - zero.xy) / pixel, 0.0, 1.0);     // x's line is where z is 0
    vec4 color = mix(vec4(line_color.rgb, line_color.a * line), x_color, axis.y);
    color = mix(color, z_color, axis.x);
    color.a *= 1.0 - smoothstep(0.1, 1.0, length(off));
    frag_color = color;
}
