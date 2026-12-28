// Opening a viewer of an entity: a row each at the top of the inspector for what it has to show
#define viewer_kinds_count 4

typedef struct {
    const char* label;
    entity component;       // what it shows of an entity
    entity window;          // the tag of its windows, each's Target what it's of
    byte (*shows)(ecs* world, entity e);
    entity (*spawn)(ecs* world, entity canvas, entity e);
} viewer_kind;

static viewer_kind viewer_kind_at(byte i) {
    const viewer_kind kinds[viewer_kinds_count] = {
        { "open texture", zox_id(TextureData), zox_id(TextureUI), texture_view_shows, spawn_window_texture },
        { "open model", zox_id(Model), zox_id(ModelUI), model_view_shows_model, spawn_window_model },
        { "open mesh", zox_id(MeshVertices), zox_id(ModelUI), model_view_shows_mesh, spawn_window_model },
        { "open sound", zox_id(SoundData), zox_id(SoundUI), sound_view_shows, spawn_window_sound },
    };
    return kinds[i];
}

// 1 if component of e is one a viewer shows
byte open_viewer(ecs* world, entity canvas, entity e, entity component) {
    for (byte i = 0; zox_valid(canvas) && zox_valid(e) && i < viewer_kinds_count; i++) {
        const viewer_kind kind = viewer_kind_at(i);
        if (kind.component == component && kind.shows(world, e)) {
            const entity window = kind.spawn(world, canvas, e);
            zox_setv(window, Target, e);
            return 1;
        }
    }
    return 0;
}

static void button_event_open_viewer(ecs* world, ClickEventData event) {
    open_viewer(world, zox_get_parent_by_id(world, event.clicked, zox_id(Canvas)), zox_getv(event.clicked, Target),
        zox_getv(event.clicked, ComponentTarget));
}

// how many it added after the first index ones
int spawn_viewer_rows(ecs* world, entity list, byte font_size, entity e, int index) {
    int count = 0;
    for (byte i = 0; i < viewer_kinds_count; i++) {
        const viewer_kind kind = viewer_kind_at(i);
        if (!kind.shows(world, e)) {
            continue;
        }
        const entity row = spawn_editor_list_row(world, list, prefab_button, kind.label, font_size, color_yellow, index + count++, 0);
        zox_setv(row, Target, e);
        zox_setv(row, ComponentTarget, kind.component);
        zox_setv(row, ClickEvent, &button_event_open_viewer);
    }
    return count;
}
