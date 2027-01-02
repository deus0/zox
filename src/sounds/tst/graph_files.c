// The sound graphs that are files (res/graphs/sounds, io/lines.c)
//  - tst: sound_graph_files, each is there by its name, and written as lines and read back it makes the same sound
//  - a wrong line is refused, its number known: a name no line before has, a name twice, no sound where one's needed
//  - tst: sound_graph_played, one played (play_sound_graph) is made on a worker, then plays, and nothing its nodes passed along is left
//  - run: bash bsh/tst.sh sound_graph_files
static const char* const zox_tst_sound_files[] = { "organ", "synth_pad", "synth_glass", "synth_bass", "synth_lead", "synth_wind" };
#define zox_tst_sound_files_count ((int) (sizeof(zox_tst_sound_files) / sizeof(zox_tst_sound_files[0])))
static entity zox_tst_file_runs[zox_tst_sound_files_count], zox_tst_file_runs_again[zox_tst_sound_files_count], zox_tst_played_graph, zox_tst_played;

// read as a game's are at its start: a module's own tests have nothing that looks for files
void zox_tst_sound_files_load(ecs* world) {
    const char* up = strstr(zox_repo_dir(), "tst_module") ? "../../../" : "";
    for (int i = 0; i < zox_tst_sound_files_count; i++) {
        char path[1100];
        snprintf(path, sizeof(path), "%s/%sres/graphs/sounds/%s.graph", zox_repo_dir(), up, zox_tst_sound_files[i]);
        zox_tst_check(find_sound_graph(world, zox_tst_sound_files[i]) || load_nodegraph(world, 0, path), "[%s] isn't read", zox_tst_sound_files[i]);
    }
}

static byte zox_tst_sound_files_ready(ecs* world) {
    if (zox_tst_file_runs[0]) {
        return 1;
    }
    zox_tst_sound_files_load(world);
    for (int i = 0; i < zox_tst_sound_files_count; i++) {
        const entity graph = find_sound_graph(world, zox_tst_sound_files[i]);
        char path[1100];
        snprintf(path, sizeof(path), "%s", zox_tst_path(zox_tst_sound_files[i]));
        zox_tst_check(graph && save_nodegraph_lines(world, graph, zox_id(SoundGraph), "again", path), "[%s] isn't written", zox_tst_sound_files[i]);
        const entity again = load_nodegraph(world, 0, path);
        if (!graph || !again) {
            zox_tst_check(0, "[%s] isn't read back", zox_tst_sound_files[i]);
            return 1;
        }
        zox_tst_file_runs[i] = spawn_sound_run(world, graph, 220, sound_sample_rate, 0);
        zox_tst_file_runs_again[i] = spawn_sound_run(world, again, 220, sound_sample_rate, 0);
    }
    return 0;
}

static void zox_tst_sound_files_wrong(ecs* world) {
    const struct { const char* text; int wrong; } files[] = {
        { "sound a\nsaw low\noutput sound=high\n", 3 },                 // no line called that
        { "sound a\noutput sound=low\nsaw low\n", 2 },                  // it's after
        { "sound a\nsaw low\nsine low\n", 3 },                          // no such node
        { "sound a\nsaw low\npulse low\noutput sound=low\n", 3 },       // two of a name
        { "sound a\nsaw low\nlow pass soft cutoff=2\n", 3 },            // nothing to filter
        { "sound a\nsaw low harmonic=bright\n", 2 },                    // no value called that
    };
    for (size_t i = 0; i < sizeof(files) / sizeof(*files); i++) {
        FILE* file = fopen(zox_tst_path("wrong.graph"), "w+");
        int wrong = 0;
        if (!file) {
            zox_tst_check(0, "a file can't be written");
            return;
        }
        fputs(files[i].text, file);
        rewind(file);
        const entity graph = load_nodegraph_lines(world, file, "wrong.graph", &wrong);
        fclose(file);
        zox_tst_check(!graph && wrong == files[i].wrong, "file [%i] is wrong at line [%i], not [%i]%s", (int) i, files[i].wrong, wrong, graph ? " and loaded" : "");
    }
}

static void zox_tst_sound_files_check(ecs* world) {
    for (int i = 0; i < zox_tst_sound_files_count && zox_tst_file_runs_again[i]; i++) {
        const SoundData* made = zox_tst_sound_run(world, zox_tst_file_runs[i]);
        const SoundData* again = zox_tst_sound_run(world, zox_tst_file_runs_again[i]);
        zox_tst_check(made && again && zox_tst_rms(made->value, made->length) > 0.01, "[%s] makes no sound", zox_tst_sound_files[i]);
        zox_tst_check(made && again && !memcmp(made->value, again->value, made->length * sizeof(float)), "[%s] written and read back sounds another way", zox_tst_sound_files[i]);
    }
    zox_tst_sound_files_wrong(world);
}

static byte zox_tst_sound_played_ready(ecs* world) {
    if (!zox_tst_played) {
        nosounds = 0;
        audio_enabled = 1;
        zox_tst_sound_files_load(world);
        zox_tst_played_graph = find_sound_graph(world, "synth_bass");
        zox_tst_played = play_sound_graph(world, zox_tst_played_graph, 110, 2);
        return 0;
    }
    zox_tst_waiting = "the sound to play";
    return !zox_valid(zox_tst_played) || zox_has(zox_tst_played, SoundPlaying);
}

static void zox_tst_sound_played_check(ecs* world) {
    const entity e = zox_tst_played;
    if (!zox_valid(e)) {
        zox_tst_check(0, "it's gone before it played");
        return;
    }
    const SoundData* data = zox_get(e, SoundData);
    zox_tst_check(data->length == 2 * sound_sample_rate && zox_tst_rms(data->value, data->length) > 0.01, "it plays nothing");
    zox_tst_check(!zox_has(e, GenerateSoundGraph) && !zox_get_child_by_id(world, e, zox_id(NodePassed)), "it isn't done with its graph");
    zox_tst_check(zox_valid(zox_tst_played_graph), "its graph is gone");
}

static void zox_tsts_sound_graph_files() {
    zox_tst_add("sound_graph_files", zox_tst_sound_files_ready, zox_tst_sound_files_check, 30);
    zox_tst_set_setup("sound_graph_files", NULL, 1);
    zox_tst_add("sound_graph_played", zox_tst_sound_played_ready, zox_tst_sound_played_check, 30);
}
