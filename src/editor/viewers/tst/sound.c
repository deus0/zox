// tst: sound_view, a sound opened in its player from the inspector (no realm, the ui fixture)
//  - 4 seconds, silent then loud: its wave flat in the first half, tall in the second
//  - its button plays all of it, a line on the wave where it is; again: held there; its other button: stopped, the line at the start
//  - run: bash bsh/tst.sh sound_view
#define sound_test_length (4 * sound_sample_rate)

typedef struct {
    int step;
    entity source, window, wave, line, symbol, sound;
    int2 at;
} sound_test;
static sound_test sound_t;

// how tall the wave is at a part of its width, of its height
static float sound_test_tall(ecs* world, float part) {
    const TextureData* pixels = zox_get(sound_t.wave, TextureData);
    const int2 size = zox_getv(sound_t.wave, TextureSize);
    int lit = 0;
    for (int y = 0; y < size.y; y++) {
        lit += color_equals(pixels->value[y * size.x + (int) (size.x * part)], nodegraph_socket_color);
    }
    return lit / (float) int_max(1, size.y);
}

// where its line is, of the wave's width
static float sound_test_line(ecs* world, entity canvas) {
    const int4 wave = zox_tst_viewer_bounds(world, canvas, sound_t.wave), line = zox_tst_viewer_bounds(world, canvas, sound_t.line);
    return ((line.x + line.y) / 2 - wave.x) / (float) int_max(1, wave.y - wave.x);
}

// the header's button with a symbol that isn't the play one
static entity sound_test_stop(ecs* world) {
    entity_array_d* buttons = zox_children_collect(world, zox_get_parent(world, zox_get_parent(world, sound_t.symbol)), zox_id(HeaderButton));
    entity found = 0;
    for (size_t i = 0; i < buttons->size; i++) {
        const entity symbol = zox_get_child_by_id(world, buttons->data[i], zox_id(NodegraphPlaySymbol));
        found = symbol && symbol != sound_t.symbol ? buttons->data[i] : found;
    }
    dispose_entity_array_d(buttons);
    return found;
}

static byte zox_tst_sound_view_ready(ecs* world) {
    sound_test* t = &sound_t;
    zox_tst_progress(t->step);
    const entity canvas = t->source ? get_editor_canvas(world) : zox_tst_ui_fixture_canvas(world);
    if (!canvas || zox_screenshot_request[0]) {
        return 0;
    }
    const entity playing = t->window ? zox_get_link(world, t->window, NodegraphSoundLink) : 0;
    switch (t->step) {
        case 0: {
            zox_tst_waiting = "the screen fader to fade out";
            if (zox_tst_screen_fading(world)) {
                return 0;
            }
            nosounds = 0;       // played as with an audio device: tests open none, so it stays where it is
            audio_enabled = 1;
            SoundData samples = { sound_test_length, soundpool_alloc(sound_test_length) };
            for (int i = 0; i < sound_test_length; i++) {
                samples.value[i] = i < sound_test_length / 2 ? 0 : 0.8f * sinf(i * 0.1f);
            }
            t->source = zox_ins(world, prefab_sound);
            zox_set_ptr(t->source, SoundData, samples);
            zox_setv(t->source, DestroyInTime, 0);
            zox_defer_begin();
            spawn_inspector(world, canvas, dbg_player, t->source);
            zox_defer_end();
            break;
        }
        case 1: {
            zox_tst_waiting = "the inspector's row to open it";
            const entity row = zox_tst_viewer_row(world, canvas, zox_id(SoundData), 0);
            if (!row || zox_getv(get_canvas_inspector(world, canvas), LocalScale1) != 1) {
                return 0;
            }
            zox_tst_click(world, dbg_player, row);
            break;
        }
        case 2: {
            zox_tst_waiting = "its wave drawn";
            t->window = zox_get_child_by_id(world, canvas, zox_id(SoundUI));
            t->wave = t->window ? zox_get_child_by_id_recursive(world, t->window, zox_id(SoundWave)) : 0;
            t->line = t->wave ? zox_get_child_by_id(world, t->wave, zox_id(SoundLine)) : 0;
            t->symbol = t->window ? zox_get_child_by_id_recursive(world, t->window, zox_id(SoundSymbol)) : 0;
            if (!t->line || !t->symbol || !zox_tst_viewer_open(world, t->window) || zox_has(t->wave, TextureDirty) ||
                zox_getv(t->wave, TextureSize).x < 2 || !int2_equals(zox_getv(t->wave, TextureSize), zox_getv(t->wave, LayoutSize))) {
                return 0;
            }
            const float quiet = sound_test_tall(world, 0.25f), loud = sound_test_tall(world, 0.75f);
            zox_tst_check(quiet < 0.05f && loud > 0.7f, "its wave is [%.2f] tall where it's silent, [%.2f] where it's loud", quiet, loud);
            zox_tst_click(world, dbg_player, zox_get_parent(world, t->symbol));
            break;
        }
        case 3: {
            zox_tst_waiting = "it playing";
            if (!playing || !zox_has(playing, SoundPlaying) || !zox_getv(t->symbol, ActiveState)) {
                return 0;
            }
            t->sound = playing;
            const int length = zox_get(playing, SoundData)->length;
            zox_tst_check(length == sound_test_length, "it plays [%i] samples of [%i]", length, sound_test_length);
            SoundRead* read = zox_getm(playing, SoundRead);
            read->now.position = read->next.position = sound_test_length * 3 / 4;
            break;
        }
        case 4: {
            zox_tst_waiting = "the line three quarters along";
            if (fabsf(sound_test_line(world, canvas) - 0.75f) > 0.02f) {
                return 0;
            }
            zox_tst_viewer_photo("sound_view.bmp");
            zox_tst_click(world, dbg_player, zox_get_parent(world, t->symbol));
            break;
        }
        case 5:
            zox_tst_waiting = "it paused";
            if (!playing || !zox_has(playing, SoundPaused) || zox_getv(t->symbol, ActiveState)) {
                return 0;
            }
            zox_tst_check(playing == t->sound, "it's another sound");
            zox_tst_check(fabsf(sound_test_line(world, canvas) - 0.75f) < 0.02f, "paused, its line is at [%.2f]", sound_test_line(world, canvas));
            zox_tst_click(world, dbg_player, sound_test_stop(world));
            break;
        default:
            zox_tst_waiting = "it stopped, its line at the start";
            if (playing || zox_valid(t->sound) || sound_test_line(world, canvas) > 0.02f) {
                return 0;
            }
            return 1;
    }
    t->step++;
    return 0;
}
