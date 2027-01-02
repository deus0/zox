
int2 get_window_position(int2 window_size, int2 screen_size) {
    if (window_size.x == screen_size.x && window_size.y == screen_size.y) {
        return (int2) { (screen_size.x) / 2, (screen_size.y) / 2 };
    } else {
        return (int2) { (screen_size.x - window_size.x) / 2, (screen_size.y - window_size.y) / 2 };
    }
}