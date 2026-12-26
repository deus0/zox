// Another module's unit, as any that uses reload: library_inlines builds it as a library, with the program's own header
#include "defines.c"
#include "includes.c"
#include "_/_.h"
#include "reload/_.h"
const char zox_library_module[] = "reload_user";

int reload_user_step(void) {
    return probe_inline_step();
}
