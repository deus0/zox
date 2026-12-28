#ifdef zox_windows
#include <io.h>
#else
#include <poll.h>
#endif

// a line is waited for this long a frame (TerminalWait), so the program sleeps till one comes and the world still moves
#define terminal_wait 50    // milliseconds

// what stdin has: the bytes read, 0 none in that time, -1 its end (ctrl d, a closed pipe)
//  - by poll: O_NONBLOCK would stay on the shell's own terminal after, and be on stdout with it
static int terminal_stdin_read(char* buffer, int room, int wait) {
#ifdef zox_windows
    // a pipe only: a console's read waits for its line, and the world with it
    Sleep(wait);
    DWORD ready = 0;
    if (!PeekNamedPipe(GetStdHandle(STD_INPUT_HANDLE), NULL, 0, NULL, &ready, NULL)) {
        return GetLastError() == ERROR_BROKEN_PIPE ? -1 : 0;
    }
    return ready ? _read(0, buffer, int_min(room, ready)) : 0;
#else
    struct pollfd input = { .fd = 0, .events = POLLIN };
    if (poll(&input, 1, wait) <= 0) {
        return 0;
    }
    const int got = (int) read(0, buffer, room);
    return got > 0 ? got : -1;
#endif
}

// a line a frame, each answered before the next is read; the end of its input ends the program
//  - Busy, the game doing what was picked, nothing waits: it runs on to its next choices
void terminal_stdio_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(TerminalLine);
    zox_sys_in(Busy);
    zox_sys_in(TerminalWait);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(TerminalLine, buffer);
        zox_sys_i(Busy, busy);
        zox_sys_i(TerminalWait, wait);
        if (busy->value) {
            continue;
        }
        char* text = buffer->value;
        size_t length = strlen(text);
        char* end = strchr(text, '\n');
        if (!end) {
            const int got = terminal_stdin_read(text + length, (int) (sizeof(buffer->value) - 1 - length), wait->value);
            if (got < 0 && !length) {
                engine_end();
                continue;
            }
            length += got > 0 ? got : 0;
            text[length] = 0;
            end = strchr(text, '\n');
            if (!end && got >= 0 && length < sizeof(buffer->value) - 1) {
                continue;
            }
        }
        // the last line may have no end of its own, one too long is cut
        const size_t used = end ? (size_t) (end - text) : length;
        char line[sizeof(buffer->value)];
        snprintf(line, sizeof(line), "%.*s", (int) used, text);
        memmove(text, text + used + (end != NULL), length - used - (end != NULL) + 1);
        terminal_line(world, e, line);
    }
    zox_sys_on_end();
} zoxd_system(terminal_stdio_system);
