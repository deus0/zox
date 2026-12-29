// --view-brain <file>: a brain made and run by the lines of a file as --brain does (doc/engine/tools.md#brain), in the node graph window
//  - --view-brain-out <folder>: pictures of it where the file says, then it quits (bsh/tools/view_brain.sh). Without it stays open
//  - the file's lines for it, each when what's before it is done:
//      show pick 5         a neuron picked, 0 none
//      show shot <name>    a picture, <name>.bmp
//      show clip 90        so many pictures in a row from here, frame_0001.bmp on, as the lines after it are done
#define brain_watch_settle 40       // frames for the menu, a redraw and its texts to be drawn

typedef struct {
    char out[200];
    entity script, window;
    int frames;         // since the last line or redraw
    int clip, clipped;  // pictures of one, and taken
} brain_watch;
zoxc(BrainWatch, brain_watch);

// 1 once it's done
static byte brain_watch_show(ecs* world, brain_watch* watch, const char* line) {
    char word[16] = "", name[64] = "";
    sscanf(line, "%15s %63s", word, name);
    if (!strcmp(word, "pick")) {
        const BrainNumbers* numbers = zox_get(zox_getv(watch->window, Target), BrainNumbers);
        const int number = atoi(name);
        zox_set_link(world, watch->window, NodegraphSelectedLink, number > 0 && number < numbers->length ? numbers->value[number] : 0);
        nodegraph_window_refresh(world, watch->window);
        return 1;
    }
    if (!watch->out[0] || watch->frames < brain_watch_settle || watch->clipped < watch->clip) {
        return !watch->out[0];
    }
    if (!strcmp(word, "shot")) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/%s.bmp", watch->out, name);
        return 1;
    }
    if (!strcmp(word, "clip")) {
        watch->clip += atoi(name);
        return 1;
    }
    zox_loge("show what [%s]", line);
    return 1;
}

static void brain_watch_step(ecs* world, brain_watch* watch) {
    const entity canvas = get_editor_canvas(world);
    if (!canvas || !zox_valid(main_app) || !zox_has(main_app, ShadersReady) || zox_screenshot_request[0] || !zox_valid(watch->script)) {
        return;
    }
    BrainScript* script = zox_getm(watch->script, BrainScript);
    if (watch->clipped < watch->clip) {
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s/frame_%04i.bmp", watch->out, ++watch->clipped);
    }
    watch->frames++;
    if (!watch->window) {
        if (watch->frames > brain_watch_settle) {
            watch->window = spawn_nodegraph_window_mode(world, canvas, script->brain, 0, 0, watch->out[0] != 0);
            watch->frames = 0;
        }
    } else if (zox_getv(watch->window, NodegraphRedraw)) {
        watch->frames = 0;
    } else if (watch->frames == brain_watch_settle / 4 && watch->out[0] && !watch->clip) {
        pan_view_set_zoom(world, get_editor_window_list(world, watch->window), 1);
    } else if (watch->frames == brain_watch_settle / 2 && watch->out[0] && !watch->clip) {
        nodegraph_window_fit_delayed(world, watch->window);     // what grew or was picked in view too, measured at zoom 1
    } else if (script->show[0]) {
        if (brain_watch_show(world, watch, script->show)) {
            script->show[0] = 0;
            watch->frames = 0;
        }
    } else if (!script->lines && watch->out[0] && watch->clipped == watch->clip) {
        engine_end();
    }
}

void brain_watch_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(BrainWatch);
    for (int i = 0; i < it->count; i++) {
        brain_watch_step(world, &BrainWatch_[i].value);
    }
    zox_sys_on_end();
} zoxd_system(brain_watch_system);

static void process_launch_view_brain(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (!launch_argument(world, it->entities[i], zox_lookup(world, "brains"), argv)) {
            continue;
        }
        brain_watch* watch = &zox_getm(zox_lookup(world, "brain_watch"), BrainWatch)->value;
        if (!strcmp(argv[1], "--view-brain")) {
            watch->script = spawn_brain_script(world, argv[2], 1);
            zox_enable(zox_id(brain_watch_system));
        } else {
            snprintf(watch->out, sizeof(watch->out), "%s", argv[2]);
        }
    }
}
