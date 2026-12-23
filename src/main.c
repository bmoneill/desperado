#include "xboard.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char* argv[]) {
    if (argc > 1) {
        if (strcmp(argv[1], "--version") == 0) {
            printf("desperado %s\n", DESPERADO_VERSION);
            return 0;
        }
        // GUIs may pass "xboard" or "-xboard"
        if (strcmp(argv[1], "xboard") != 0 && strcmp(argv[1], "-xboard") != 0) {
            fprintf(stderr, "usage: %s [--version | xboard]\n", argv[0]);
            return 1;
        }
    }

    xboard_run();
    return 0;
}
