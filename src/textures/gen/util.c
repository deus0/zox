const color empty_color = { 0, 0, 0, 0 };

void generate_texture_fill(color* data, int2 size, color fill_color) {
    int2 position;
    for (position.x = 0; position.x < size.x; position.x++) {
        for (position.y = 0; position.y < size.y; position.y++) {
            data[int2_array_index(position, size)] = fill_color;
        }
    }
}
// c lit (amount over 0, warm) or shaded (under it, cool)
static color texture_tone(color c, float amount) {
    const float lit = 1 + amount, lean = amount * 14;
    return (color) { (byte) clampf(c.r * lit + lean, 0, 255), (byte) clampf(c.g * lit + lean * 0.4f, 0, 255),
        (byte) clampf(c.b * lit - lean, 0, 255), c.a };
}
