#ifdef zox_web
// #define debug_ui_scaling
// extern int2 screen_dimensions;  // from apps/settings

// emscripten app functions (void)
int get_canvas_width() { return 1280; }
int get_canvas_height() { return 720; }
// EM_JS(int, get_canvas_width, (), { return window.innerWidth; });
// EM_JS(int, get_canvas_height, (), { return window.innerHeight; });

int2 get_canvas_size() {
    return (int2) { get_canvas_width(), get_canvas_height() };
}

// Condensed
void resize_canvas() {
    zox_log("   > resizing canvas [%ix%i]", get_canvas_width(), get_canvas_height())
}

int2 get_webasm_screen_size() {
    int2 canvas_size = get_canvas_size();
    zox_log("   > canvas screen dimensions [%ix%i]\n", canvas_size.x, canvas_size.y)
    // screen_dimensions = canvas_size;
    return canvas_size;
}

#include <emscripten/html5.h>

// is the browser's pointer locked to the canvas: it drops the lock on alt tab or escape, and sdl asks again on the
//  next click, till then the mouse moves the cursor, not the camera (src/apps/sdl/inputs/sys/mouse.c)
byte web_pointer_locked() {
    EmscriptenPointerlockChangeEvent status;
    if (emscripten_get_pointerlock_status(&status) != EMSCRIPTEN_RESULT_SUCCESS) {
        return 0;
    }
    return status.isActive;
}

#endif
