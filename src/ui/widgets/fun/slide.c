// a slider's handle on its track: a drag, a pointer's press, a gamepad's step and the value told all go by these two
//  - a whole number slider's handle (SlideWhole) is only ever on a point, one a whole number

// the value at a place (LayoutPosition x) of a handle's track (LayoutConstraints), the closest whole one if whole
float slide_value(float2 bounds, int4 track, int x, byte whole) {
    const int width = track.y - track.x;
    const float value = width > 0 ? bounds.x + (bounds.y - bounds.x) * int_clamp(x - track.x, 0, width) / width : bounds.x;
    return whole ? roundf(value) : value;
}

// a value's place on the track
int slide_place(float2 bounds, int4 track, float value) {
    const float range = bounds.y - bounds.x;
    return track.x + (range > 0 ? (int) roundf(clampf((value - bounds.x) / range, 0, 1) * (track.y - track.x)) : 0);
}
