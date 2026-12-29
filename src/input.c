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

// The longest line that is kept, without its newline
#define MAX_LINE_LENGTH (INPUT_LINE_SIZE - 1)

static char   buffer[4 * INPUT_LINE_SIZE];
static size_t length            = 0;
static size_t unfinished_length = 0; // Of the last line in the buffer, if it has no newline yet
static bool   end_of_file       = false;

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
        if (unfinished_length > 0) {
            buffer[length++] = '\n';
        }
        return;
    }

    // Leave out what does not fit in a line, so that a long one cannot fill the buffer
    size_t end = length + (size_t) count;
    for (size_t i = length; i < end; i++) {
        if (buffer[i] == '\n') {
            unfinished_length = 0;
        } else if (unfinished_length < MAX_LINE_LENGTH) {
            unfinished_length++;
        } else {
            continue;
        }
        buffer[length++] = buffer[i];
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
    if (copied > 0 && copied < MAX_LINE_LENGTH && buffer[start + copied - 1] == '\r') {
        copied--;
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
        fill_buffer(); // There is room, as the buffer only holds a part of one line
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

bool input_was_cut(const char* line) { return strlen(line) == MAX_LINE_LENGTH; }

bool input_has_ended(void) { return end_of_file; }

void input_poll(void) {
    while (!end_of_file && length < sizeof(buffer) && is_input_waiting()) {
        fill_buffer();
    }
}
