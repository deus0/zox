void zox_sdl_window_size( SDL_Window* sdl_window, int2 size) {
    SDL_SetWindowSize(sdl_window, size.x, size.y);
}

SDL_Window* create_sdl_window(
    int2 position,
    int2 size,
    const char *name,
    SDL_WindowFlags flags)
{
    SDL_Window *window = zox_sdl_create_window(
        name,
        position.x,
        position.y,
        size.x,
        size.y,
        flags);
    if (!window) {
        zox_loge(" CreateWindowError [%s] - flags [%i]]\n", SDL_GetError(), flags);
        return NULL;
    }
    zox_logv("Created SDL Window [%s]", name);
    // SDL_SetWindowResizable(window, window_resizeable);
#ifndef zox_vulkan
    SDL_GL_SwapWindow(window);
#endif
    return window;
}
