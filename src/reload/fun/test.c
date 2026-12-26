// A test run on the world as it is, in a copy of the program (fork): it ends as any test does, the program goes on with
//  the world it had, so the next test isn't left what this one did
//  - its output to a file. Returns the copy's process, 0 in the copy itself, -1 if it can't
//  - only this thread is in the copy, so the program is one of --singlethread, and headless: a gpu's threads are lost too
#ifdef zox_tests
int test_in_copy(ecs* world, const char* name, const char* output) {
    if (zox_stage_count(world) > 1) {
        zox_loge("[reload] a test needs the program started with --singlethread");
        return -1;
    }
    while (waitpid(-1, NULL, WNOHANG) > 0) { }     // the ones done
    fflush(NULL);
    const int process = fork();
    if (process) {
        return process;
    }
    const int file = open(output, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    dup2(file, STDOUT_FILENO);
    dup2(file, STDERR_FILENO);
    close(file);
    setvbuf(stdout, NULL, _IOLBF, 0);
    // saves of its own: the test before's world was loaded
    set_no_saves(0);
    set_no_saves(1);
    char* arguments[] = { "", "--tst", strdup(name) };      // the test's as long as the copy
    process_arguments_tst(world, arguments, 3);
    if (zox_tst_selected) {
        // timeouts are from the program's start
        ((zox_tst*) zox_tst_selected)->timeout += zox_current_time / zox_tst_timescale;
    }
    zox_tst_setup_selected();
    return 0;
}
#endif
