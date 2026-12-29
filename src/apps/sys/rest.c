#ifndef zox_windows
#include <time.h>
#endif
// a program with no window, or a minimised one, has no screen to wait for: what's left of a sixtieth of a second is slept, or its frames would take
//  every core for nobody
//  - not in a test, nor a run made fast (timing's time_fast): those want every frame they can get. --fps asks for its own rate
#define headless_frame (1.0 / 60)      // seconds
void headless_rest_system(iter* it) {
    zox_sys_on_begin();
    const double left = headless_frame - (current_time_in_seconds() - time_begin - zox_current_time);
    if (left > 0 && !(zox_time_step > 0) && !zox_tst_testing && !target_fps) {
#ifdef zox_windows
        Sleep((DWORD) (left * 1000));
#else
        nanosleep(&(struct timespec) { .tv_nsec = (long) (left * 1e9) }, NULL);
#endif
    }
    zox_sys_on_end();
} zoxd_system(headless_rest_system);
