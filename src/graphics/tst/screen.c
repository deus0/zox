// The screen as it's drawn, for a test to read: its pixels straight from the buffer, no picture saved and loaded back
//  - NULL till a frame drawn since the first call is read, then its pixels: rgb, top row first (zox_tst_pixel), free them
//  - a failure's picture: zox_tst_look (saves/tst/files.c)
byte* zox_tst_screen(int2* size) {
    if (!zox_frames.count) {
        if (!zox_frames_recording()) {
            zox_frames_record(1);
        }
        return NULL;
    }
    byte* pixels = zox_frames.frames[0];
    *size = zox_frames.size;
    zox_frames.frames[0] = NULL;
    zox_frames_clear();
    return pixels;
}
