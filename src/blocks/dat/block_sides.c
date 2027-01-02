byte byte3_on_edge_axis(const byte3 pos, const byte3 size, const byte axis) {
    return (axis == direction_left && pos.x == 0) ||
        (axis == direction_down && pos.y == 0) ||
        (axis == direction_back && pos.z == 0) ||
        (axis == direction_right && pos.x == size.x - 1) ||
        (axis == direction_up && pos.y == size.y - 1) ||
        (axis == direction_front && pos.z == size.z - 1);
}