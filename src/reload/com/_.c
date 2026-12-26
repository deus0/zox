#include <dlfcn.h>
#include <elf.h>
#include <link.h>
#include <sys/mman.h>
#include <sys/wait.h>
zoxc_fixed_string(LibraryPath, 512);    // a module's library, opened when Dirty
zoxc(LibraryHandle, void*);             // once it is, and it stays open: its functions may still be pointed at
zoxc(LibraryReading, void*);             // in a copy of the program: what an import registers there

void zox_components_reload(ecs* world) {
    zoxd_fixed_string(LibraryPath);
    zoxd(LibraryHandle);
    zoxd(LibraryReading);
}
