#include "input.h"

#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <io.h>
#include <windows.h>
#else
#include <sys/select.h>
#include <unistd.h>
#endif

static char   buffer[4 * INPUT_LINE_SIZE];
static size_t length      = 0;
static bool   end_of_file = false;
static bool   overlong    = false; // The rest of the current line is to be discarded

// Whether reading would return at once
static bool is_input_waiting(void) {
#ifdef _WIN32
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    if (GetFileType(input) == FILE_TYPE_DISK) {
        return true; // Reading a file never blocks
    }

    // Only works for pipes, which is what GUIs use. A console is only read between searches.
    DWORD available = 0;
    if (!PeekNamedPipe(input, NULL, 0, NULL, &available, NULL)) {
        return GetLastError() == ERROR_BROKEN_PIPE; // Reading reports the end of the input
    }
    return available > 0;
#else
    fd_set set;
    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);
    struct timeval no_wait = { 0, 0 };
    return select(STDIN_FILENO + 1, &set, NULL, NULL, &no_wait) > 0;
#endif
}

// Appends more input to the buffer, blocking if there is none yet
static void fill_buffer(void) {
#ifdef _WIN32
    int count = _read(0, buffer + length, (unsigned) (sizeof(buffer) - length));
#else
    ssize_t count = read(STDIN_FILENO, buffer + length, sizeof(buffer) - length);
#endif
    if (count <= 0) {
        end_of_file = true;
        // Terminate an unfinished last line. There is room, as the buffer was not full.
        if (length > 0 && buffer[length - 1] != '\n') {
            buffer[length++] = '\n';
        }
        return;
    }
    length += (size_t) count;

    if (overlong) {
        char* newline = memchr(buffer, '\n', length);
        if (newline == NULL) {
            length = 0;
        } else {
            length -= (size_t) (newline + 1 - buffer);
            memmove(buffer, newline + 1, length);
            overlong = false;
        }
    }
}

// Finds the `index`th complete line. Returns its length with the newline, or 0 if there is none.
static size_t find_line(int index, size_t* start) {
    size_t line_start = 0;
    for (size_t i = 0; i < length; i++) {
        if (buffer[i] != '\n') {
            continue;
        }
        if (index-- == 0) {
            *start = line_start;
            return i + 1 - line_start;
        }
        line_start = i + 1;
    }
    return 0;
}

bool input_peek_line(int index, char line[INPUT_LINE_SIZE]) {
    size_t start;
    size_t size = find_line(index, &start);
    if (size == 0) {
        return false;
    }

    size_t copied = size - 1; // Without the newline
    if (copied > 0 && buffer[start + copied - 1] == '\r') {
        copied--;
    }
    if (copied >= INPUT_LINE_SIZE) {
        copied = 0;
    }
    memcpy(line, buffer + start, copied);
    line[copied] = '\0';
    return true;
}

void input_remove_line(int index) {
    size_t start;
    size_t size = find_line(index, &start);
    if (size != 0) {
        memmove(buffer + start, buffer + start + size, length - start - size);
        length -= size;
    }
}

bool input_wait_for_line(char line[INPUT_LINE_SIZE]) {
    while (!input_peek_line(0, line)) {
        if (end_of_file) {
            return false;
        }
        if (length == sizeof(buffer)) {
            length   = 0;
            overlong = true;
        }
        fill_buffer();
    }
    return true;
}

bool input_read_line(char line[INPUT_LINE_SIZE]) {
    if (!input_wait_for_line(line)) {
        return false;
    }
    input_remove_line(0);
    return true;
}

bool input_has_ended(void) { return end_of_file; }

void input_poll(void) {
    while (!end_of_file && length < sizeof(buffer) && is_input_waiting()) {
        fill_buffer();
    }
}
