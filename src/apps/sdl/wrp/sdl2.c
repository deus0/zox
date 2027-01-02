byte sdl_init(uint flags) {
    return SDL_Init(flags) == 0;
}

byte sdl_init_subsystem(uint flags) {
    return SDL_InitSubSystem(flags) == 0;
}

byte sdl_gl_make_current(SDL_Window *window, SDL_GLContext context) {
    return SDL_GL_MakeCurrent(window, context) == 0;
}

void zox_sdl_video_quit(void) {
    SDL_VideoQuit();
}

SDL_Window *zox_sdl_create_window(
    const char *name,
    int x,
    int y,
    int w,
    int h,
    SDL_WindowFlags flags)
{
    return SDL_CreateWindow(name, x, y, w, h, flags);
}

void zox_sdl_gl_delete_context(SDL_GLContext context)
{
    SDL_GL_DeleteContext(context);
}

int zox_sdl_get_current_display_mode(int monitor, SDL_DisplayMode* mode) {
    return SDL_GetCurrentDisplayMode(monitor, mode);
}

// a monitor's bounds (its index, 0 the first), 1 if found (sdl2: 0 is success)
byte zox_sdl_get_display_bounds(byte monitor, SDL_Rect* bounds) {
    return SDL_GetDisplayBounds(monitor, bounds) == 0;
}

int zox_sdl_get_num_displays()
{
    return SDL_GetNumVideoDisplays();
}

int zox_sdl_get_window_display(SDL_Window *window)
{
    return SDL_GetWindowDisplayIndex(window);
}

void zox_sdl_show_cursor(byte visible) {
    SDL_ShowCursor(visible ? SDL_ENABLE : SDL_DISABLE);
}

int zox_sdl_set_window_display_mode(SDL_Window* window, SDL_DisplayMode* mode) {
    return SDL_SetWindowDisplayMode(window, mode);
}

const char* zox_sdl_get_render_driver(int index) {
    SDL_RendererInfo info;
    if (SDL_GetRenderDriverInfo(index, &info) != 0) {
        return NULL;
    }
    return info.name;
}

int zox_sdl_get_version(void) {
    SDL_version version;
    SDL_GetVersion(&version);
    return SDL_VERSIONNUM(version.major, version.minor, version.patch);
}

byte zox_sdl_opengl_es_supported() {
    byte is_supported = 0;
    int num_render_drivers = SDL_GetNumRenderDrivers();
    for (int i = 0; i < num_render_drivers; i++) {
        SDL_RendererInfo info;
        if (SDL_GetRenderDriverInfo(i, &info) != 0) {
            continue;
        }
        if (strstr(info.name, "opengles")) {
            is_supported = 1;
        }
    }
    return is_supported;
}

void zox_sdl_print_supported_renderers() {
    int num_render_drivers = SDL_GetNumRenderDrivers();
    zox_log(" > found [%i] render drivers\n", num_render_drivers)
    for (int i = 0; i < num_render_drivers; i++) {
        const char *name = zox_sdl_get_render_driver(i);
        if (name) {
            zox_log("     + render driver [%s]\n", name)
        }
    }
}

SDL_DisplayOrientation zox_sdl_get_display_orientation(int screen_index) {
    return SDL_GetDisplayOrientation(screen_index);
}

void zox_sdl_dispose_surface(SDL_Surface *surface) {
    SDL_FreeSurface(surface);
}

// ----------------------------------------

#ifdef zox_vulkan
void on_set_vsync(byte value) {
    vulkan_set_vsync(value);
}
#else
void on_set_vsync(byte value) {
    if (SDL_GL_SetSwapInterval(value)) {
        zox_logw("Unable to disable VSync: [%s] - Value [%i]", SDL_GetError(), value);
    } else {
        zox_logv("VSync [%s]", vsync ? "Enabled" : "Disabled");
    }
}
#endif

// Screen

void zox_app_set_fullscreen(
    SDL_Window* window,
    byte monitor,
    byte fullscreen)
{
    if (fullscreen) {
    }
    Uint32 flags = fullscreen
        ? SDL_WINDOW_FULLSCREEN_DESKTOP
        : 0;
    if (!SDL_SetWindowFullscreen(window, flags)) {
        zox_loge("SDL Fullscreen error: %s",
            SDL_GetError());
    }
    if (!fullscreen) {
        SDL_SetWindowBordered(window, 1);
    }
}

byte sdl_window_is_minimized(SDL_Window* window) {
    return (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) != 0;
}