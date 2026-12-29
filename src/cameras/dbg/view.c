// what the tools picturing something from all round share (--view-character, --view-structure; bsh/devops/pictures.sh): alone on the
//  screen, their panels laid out, their pictures written

// a clip's frames, whatever they took to draw
#define view_step (1.0 / 30)

// no menu over it, nor its scene
void view_alone(ecs* world) {
    nohud = 1;
    if (zox_valid(main_cameras[0])) {
        const entity menu = zox_get_link(world, main_cameras[0], RenderTextureLink);
        if (zox_valid(menu)) {
            zox_add(menu, Invisible);
        }
        zox_add(main_cameras[0], CameraIdle);
    }
}

// how high a panel of a window that many across is for one that fits its width too (wide: of what it shows, by its height)
static inline float view_room(int2 window, int count, int across, float wide) {
    return fminf(window.y / (float) (count / across), window.x / (float) across / wide);
}

// how many panels across make them biggest
int view_across(int2 window, int count, float wide) {
    int best = 1;
    for (int i = 2; i <= count; i++) {
        best = count % i == 0 && view_room(window, count, i, wide) >= view_room(window, count, best, wide) ? i : best;
    }
    return best;
}

// how far off a camera shows a height filling a part of its own
static inline float view_away(float height, float fill, float fov) {
    return height / fill * 0.5f / tanf(fov * 0.5f * degreesToRadians);
}

static inline void view_shoot(const char* out, const char* name) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/%s.bmp", out, name);
}

// a clip's next, with no window it only goes on
static inline void view_shoot_frame(const char* out, int* shots) {
    char name[32];
    snprintf(name, sizeof(name), "frame_%04i", (*shots)++);
    if (!headless) {
        view_shoot(out, name);
    }
}
