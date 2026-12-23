#include "input.h"
#include "terminal.h"
#include "uci.h"
#include "xboard.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

// GUIs announce the protocol they speak with the first line
static bool is_uci_gui(void) {
    char line[INPUT_LINE_SIZE];
    while (input_wait_for_line(line)) {
        const char* command = line + strspn(line, " \t");
        if (*command != '\0') {
            size_t size = strcspn(command, " \t");
            return size == 3 && strncmp(command, "uci", size) == 0;
        }
        input_remove_line(0);
    }
    return false;
}

int main(int argc, char* argv[]) {
    if (argc <= 1) {
        if (is_uci_gui()) {
            uci_run();
        } else {
            xboard_run();
        }
    } else if (strcmp(argv[1], "--version") == 0) {
        printf("desperado %s\n", DESPERADO_VERSION);
    } else if (strcmp(argv[1], "uci") == 0) {
        uci_run();
    } else if (strcmp(argv[1], "xboard") == 0 || strcmp(argv[1], "-xboard") == 0) {
        xboard_run();
    } else if (strcmp(argv[1], "play") == 0) {
        terminal_run();
    } else {
        fprintf(stderr, "usage: %s [--version | play | uci | xboard]\n", argv[0]);
        return 1;
    }
    return 0;
}
